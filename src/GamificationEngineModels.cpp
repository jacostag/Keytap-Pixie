// SPDX-License-Identifier: GPL-3.0-or-later
#include "GamificationEngine.hpp"
#include "GamificationEngineInternal.hpp"
#include "ClockMath.hpp"
#include "CustomizationCatalog.hpp"
#include "SceneLayout.hpp"
#include "UpdateChecker.hpp"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QScreen>
#include <QStandardPaths>
#include <QTextStream>
#include <QVariantMap>
#include <QtMath>

using namespace keytap::detail;

QString GamificationEngine::exportStatsCsv() const {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
  QDir().mkpath(dir);
  const QString path = dir + QStringLiteral("/keytap-stats-%1.csv").arg(QDate::currentDate().toString(Qt::ISODate));
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
    return QString();
  }
  QTextStream out(&file);
  out << "period,bucket,keystrokes,xp\n";
  auto writeMap = [&out](const char* period, const QMap<QString, PeriodBucket>& map) {
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
      out << period << ',' << it.key() << ',' << it.value().keys << ',' << it.value().xp << '\n';
    }
  };
  writeMap("hourly", m_hourlyHistory);
  writeMap("daily", m_dailyHistory);
  writeMap("weekly", m_weeklyHistory);
  writeMap("monthly", m_monthlyHistory);
  writeMap("yearly", m_yearlyHistory);
  return path;
}

QString GamificationEngine::exportStatsJson() const {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
  QDir().mkpath(dir);
  const QString path = dir + QStringLiteral("/keytap-stats-%1.json").arg(QDate::currentDate().toString(Qt::ISODate));
  QJsonObject root;
  root.insert(QStringLiteral("totalKeystrokes"), static_cast<qint64>(m_totalKeystrokes));
  root.insert(QStringLiteral("xp"), static_cast<qint64>(m_xp));
  root.insert(QStringLiteral("level"), level());
  root.insert(QStringLiteral("peakKpm"), m_peakKpm);
  root.insert(QStringLiteral("bestCombo"), m_bestCombo);
  root.insert(QStringLiteral("hourly"), mapToJson(m_hourlyHistory));
  root.insert(QStringLiteral("daily"), mapToJson(m_dailyHistory));
  root.insert(QStringLiteral("weekly"), mapToJson(m_weeklyHistory));
  root.insert(QStringLiteral("monthly"), mapToJson(m_monthlyHistory));
  root.insert(QStringLiteral("yearly"), mapToJson(m_yearlyHistory));

  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return QString();
  }
  file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  return path;
}

quint64 GamificationEngine::thisHourKeystrokes() const { return m_hourlyHistory.value(currentHourKey(QDateTime::currentDateTime())).keys; }
quint64 GamificationEngine::thisHourXp() const { return m_hourlyHistory.value(currentHourKey(QDateTime::currentDateTime())).xp; }
quint64 GamificationEngine::thisWeekKeystrokes() const { return m_weeklyHistory.value(currentWeekKey(QDate::currentDate())).keys; }
quint64 GamificationEngine::thisWeekXp() const { return m_weeklyHistory.value(currentWeekKey(QDate::currentDate())).xp; }
quint64 GamificationEngine::thisMonthKeystrokes() const { return m_monthlyHistory.value(currentMonthKey(QDate::currentDate())).keys; }
quint64 GamificationEngine::thisMonthXp() const { return m_monthlyHistory.value(currentMonthKey(QDate::currentDate())).xp; }
quint64 GamificationEngine::thisYearKeystrokes() const { return m_yearlyHistory.value(currentYearKey(QDate::currentDate())).keys; }
quint64 GamificationEngine::thisYearXp() const { return m_yearlyHistory.value(currentYearKey(QDate::currentDate())).xp; }

QVariantList GamificationEngine::heatmapModel() const {
  QVariantList list;
  const QDate today = QDate::currentDate();
  const double goal = qMax(1.0, static_cast<double>(m_dailyGoal));
  // 20 weeks = 140 days ending today
  for (int i = 139; i >= 0; --i) {
    const QDate d = today.addDays(-i);
    const PeriodBucket b = m_dailyHistory.value(currentDayKey(d));
    int intensity = 0;
    if (b.keys > 0) {
      const double ratio = static_cast<double>(b.keys) / goal;
      if (ratio >= 1.0) intensity = 4;
      else if (ratio >= 0.65) intensity = 3;
      else if (ratio >= 0.30) intensity = 2;
      else intensity = 1;
    }
    QVariantMap m;
    m.insert(QStringLiteral("date"), d.toString(QStringLiteral("MMM dd, yyyy")));
    m.insert(QStringLiteral("keys"), b.keys);
    m.insert(QStringLiteral("level"), intensity);
    list.append(m);
  }
  return list;
}

QVariantList GamificationEngine::hourlyStatsModel() const {
  QVariantList list;
  const QDateTime now = QDateTime::currentDateTime();
  quint64 maxKeys = 1;
  struct Row { QString label; PeriodBucket b; };
  std::vector<Row> rows;
  rows.reserve(24);
  for (int i = 23; i >= 0; --i) {
    const QDateTime dt = now.addSecs(-static_cast<qint64>(i) * 3600);
    const PeriodBucket b = m_hourlyHistory.value(currentHourKey(dt));
    maxKeys = qMax(maxKeys, b.keys);
    rows.push_back({dt.toString(QStringLiteral("HH:00")), b});
  }
  for (const auto& r : rows) {
    QVariantMap m;
    m.insert(QStringLiteral("label"), r.label);
    m.insert(QStringLiteral("keys"), r.b.keys);
    m.insert(QStringLiteral("xp"), r.b.xp);
    m.insert(QStringLiteral("ratio"), static_cast<double>(r.b.keys) / static_cast<double>(maxKeys));
    list.append(m);
  }
  return list;
}

QVariantList GamificationEngine::dailyStatsModel() const {
  QVariantList list;
  const QDate today = QDate::currentDate();
  quint64 maxKeys = 1;
  struct Row { QString label; PeriodBucket b; };
  std::vector<Row> rows;
  rows.reserve(14);
  for (int i = 13; i >= 0; --i) {
    const QDate d = today.addDays(-i);
    const PeriodBucket b = m_dailyHistory.value(currentDayKey(d));
    maxKeys = qMax(maxKeys, b.keys);
    rows.push_back({i == 0 ? QStringLiteral("Today") : d.toString(QStringLiteral("MMM dd")), b});
  }
  for (const auto& r : rows) {
    QVariantMap m;
    m.insert(QStringLiteral("label"), r.label);
    m.insert(QStringLiteral("keys"), r.b.keys);
    m.insert(QStringLiteral("xp"), r.b.xp);
    m.insert(QStringLiteral("ratio"), static_cast<double>(r.b.keys) / static_cast<double>(maxKeys));
    list.append(m);
  }
  return list;
}

QVariantList GamificationEngine::weeklyStatsModel() const {
  QVariantList list;
  const QDate today = QDate::currentDate();
  quint64 maxKeys = 1;
  struct Row { QString label; PeriodBucket b; };
  std::vector<Row> rows;
  rows.reserve(12);
  for (int i = 11; i >= 0; --i) {
    const QDate d = today.addDays(-i * 7);
    const QString key = currentWeekKey(d);
    const PeriodBucket b = m_weeklyHistory.value(key);
    maxKeys = qMax(maxKeys, b.keys);
    rows.push_back({i == 0 ? QStringLiteral("This Week") : key, b});
  }
  for (const auto& r : rows) {
    QVariantMap m;
    m.insert(QStringLiteral("label"), r.label);
    m.insert(QStringLiteral("keys"), r.b.keys);
    m.insert(QStringLiteral("xp"), r.b.xp);
    m.insert(QStringLiteral("ratio"), static_cast<double>(r.b.keys) / static_cast<double>(maxKeys));
    list.append(m);
  }
  return list;
}

QVariantList GamificationEngine::monthlyStatsModel() const {
  QVariantList list;
  const QDate today = QDate::currentDate();
  quint64 maxKeys = 1;
  struct Row { QString label; PeriodBucket b; };
  std::vector<Row> rows;
  rows.reserve(12);
  for (int i = 11; i >= 0; --i) {
    const QDate d = today.addMonths(-i);
    const PeriodBucket b = m_monthlyHistory.value(currentMonthKey(d));
    maxKeys = qMax(maxKeys, b.keys);
    rows.push_back({d.toString(QStringLiteral("MMM yyyy")), b});
  }
  for (const auto& r : rows) {
    QVariantMap m;
    m.insert(QStringLiteral("label"), r.label);
    m.insert(QStringLiteral("keys"), r.b.keys);
    m.insert(QStringLiteral("xp"), r.b.xp);
    m.insert(QStringLiteral("ratio"), static_cast<double>(r.b.keys) / static_cast<double>(maxKeys));
    list.append(m);
  }
  return list;
}

QVariantList GamificationEngine::yearlyStatsModel() const {
  QVariantList list;
  const int curYear = QDate::currentDate().year();
  quint64 maxKeys = 1;
  struct Row { QString label; PeriodBucket b; };
  std::vector<Row> rows;
  for (int y = curYear - 4; y <= curYear; ++y) {
    const QString key = QString::number(y);
    const PeriodBucket b = m_yearlyHistory.value(key);
    maxKeys = qMax(maxKeys, b.keys);
    rows.push_back({key, b});
  }
  for (const auto& r : rows) {
    QVariantMap m;
    m.insert(QStringLiteral("label"), r.label);
    m.insert(QStringLiteral("keys"), r.b.keys);
    m.insert(QStringLiteral("xp"), r.b.xp);
    m.insert(QStringLiteral("ratio"), static_cast<double>(r.b.keys) / static_cast<double>(maxKeys));
    list.append(m);
  }
  return list;
}


bool GamificationEngine::isItemUnlocked(quint64 minKeys, int holidayMonth1, int holidayMonth2) const {
  if (minKeys == 0 || m_previewAllUnlocks || m_totalKeystrokes >= minKeys) {
    return true;
  }
  return keytap::isHolidayMonthActive(holidayMonth1, holidayMonth2);
}

int GamificationEngine::countUnlockedItems() const {
  int count = 0;
  for (const auto& c : keytap::allCharacters()) if (isItemUnlocked(c.minTotalKeys)) ++count;
  for (const auto& o : keytap::allOutfits()) if (isItemUnlocked(o.minTotalKeys, o.holidayMonth)) ++count;
  for (const auto& d : keytap::allDesktops()) if (isItemUnlocked(d.minTotalKeys, d.holidayMonth)) ++count;
  for (const auto& mon : keytap::allMonitors()) if (isItemUnlocked(mon.minTotalKeys)) ++count;
  for (const auto& sa : keytap::allScreenAnims()) if (isItemUnlocked(sa.minTotalKeys)) ++count;
  for (const auto& m : keytap::allMascots()) if (isItemUnlocked(m.minTotalKeys)) ++count;
  for (const auto& b : keytap::allBackgrounds()) if (isItemUnlocked(b.minTotalKeys)) ++count;
  for (const auto& wc : keytap::allWallClocks()) if (isItemUnlocked(wc.minTotalKeys)) ++count;
  for (const auto& w : keytap::allWalls()) if (isItemUnlocked(w.minTotalKeys)) ++count;
  for (const auto& fl : keytap::allFloors()) if (isItemUnlocked(fl.minTotalKeys)) ++count;
  for (const auto& a : keytap::allAccessories()) if (isItemUnlocked(a.minTotalKeys, a.holidayMonth1, a.holidayMonth2)) ++count;
  return count;
}

void GamificationEngine::bumpSpriteRevision() {
  ++m_spriteRevision;
  Q_EMIT spriteRevisionChanged();
}

void GamificationEngine::refreshClockIfNeeded(const QTime& now) {
  const int key = keytap::clockKey(keytap::approxClockHands(now));
  if (key == m_lastClockKey) return;
  m_lastClockKey = key;
  if (keytap::isAnalogWallClock(m_equippedWallClockId)) {
    bumpSpriteRevision();
  }
}

void GamificationEngine::setShowCoffeeSteam(bool enabled) {
  if (m_showCoffeeSteam == enabled) return;
  m_showCoffeeSteam = enabled;
  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
}

void GamificationEngine::setPreviewAllUnlocks(bool enabled) {
  if (m_previewAllUnlocks == enabled) return;
  m_previewAllUnlocks = enabled;
  m_lastUnlockedCount = countUnlockedItems();
  persistCustomization();
  Q_EMIT customizationChanged();
}

void GamificationEngine::setDailyRandomize(bool enabled) {
  if (m_dailyRandomize == enabled) return;
  m_dailyRandomize = enabled;
  persistCustomization();
  Q_EMIT customizationChanged();
}

void GamificationEngine::randomizeSelection() {
  auto* rng = QRandomGenerator::global();
  auto pickOne = [rng](const QStringList& pool, const QString& fallback) {
    if (pool.isEmpty()) return fallback;
    return pool.at(rng->bounded(pool.size()));
  };

  QStringList chars, outfits, desktops, monitors, anims, mascots, bgs, clocks, walls, floors, accs, colors;
  for (const auto& c : keytap::allCharacters()) {
    if (isItemUnlocked(c.minTotalKeys)) chars.append(QString::fromLatin1(c.id));
  }
  for (const auto& o : keytap::allOutfits()) {
    if (isItemUnlocked(o.minTotalKeys, o.holidayMonth)) outfits.append(QString::fromLatin1(o.id));
  }
  for (const auto& d : keytap::allDesktops()) {
    if (isItemUnlocked(d.minTotalKeys, d.holidayMonth)) desktops.append(QString::fromLatin1(d.id));
  }
  for (const auto& m : keytap::allMonitors()) {
    if (isItemUnlocked(m.minTotalKeys)) monitors.append(QString::fromLatin1(m.id));
  }
  for (const auto& s : keytap::allScreenAnims()) {
    if (isItemUnlocked(s.minTotalKeys)) anims.append(QString::fromLatin1(s.id));
  }
  for (const auto& m : keytap::allMascots()) {
    if (isItemUnlocked(m.minTotalKeys)) mascots.append(QString::fromLatin1(m.id));
  }
  for (const auto& b : keytap::allBackgrounds()) {
    if (isItemUnlocked(b.minTotalKeys)) bgs.append(QString::fromLatin1(b.id));
  }
  for (const auto& wc : keytap::allWallClocks()) {
    if (isItemUnlocked(wc.minTotalKeys)) clocks.append(QString::fromLatin1(wc.id));
  }
  for (const auto& w : keytap::allWalls()) {
    const QString wid = QString::fromLatin1(w.id);
    if (wid != QLatin1String("none") && isItemUnlocked(w.minTotalKeys)) walls.append(wid);
  }
  for (const auto& fl : keytap::allFloors()) {
    const QString fid = QString::fromLatin1(fl.id);
    if (fid != QLatin1String("none") && isItemUnlocked(fl.minTotalKeys)) floors.append(fid);
  }
  for (const auto& a : keytap::allAccessories()) {
    if (isItemUnlocked(a.minTotalKeys, a.holidayMonth1, a.holidayMonth2)) accs.append(QString::fromLatin1(a.id));
  }
  for (const auto& sw : keytap::allColorSwatches()) {
    colors.append(QString::fromLatin1(sw.hex));
  }

  m_equippedCharacterId = pickOne(chars, m_equippedCharacterId);
  m_equippedOutfitId = pickOne(outfits, m_equippedOutfitId);
  m_equippedDesktopId = pickOne(desktops, m_equippedDesktopId);
  const QStringList sizes{QStringLiteral("short"), QStringLiteral("normal"), QStringLiteral("long")};
  m_deskSize = pickOne(sizes, m_deskSize);
  m_equippedMonitorId = pickOne(monitors, m_equippedMonitorId);
  m_equippedScreenAnimId = pickOne(anims, m_equippedScreenAnimId);
  m_equippedMascotId = pickOne(mascots, m_equippedMascotId);
  m_equippedBackgroundId = pickOne(bgs, m_equippedBackgroundId);
  m_equippedWallClockId = pickOne(clocks, m_equippedWallClockId);
  m_equippedWallId = pickOne(walls, m_equippedWallId);
  m_equippedFloorId = pickOne(floors, m_equippedFloorId);
  m_customColorHex = pickOne(colors, QString());

  // Pick 2 to 4 random unlocked accessories
  m_equippedAccessories.clear();
  if (!accs.isEmpty()) {
    const int targetCount = qMin(accs.size(), 2 + rng->bounded(3));
    for (int i = 0; i < targetCount; ++i) {
      const int idx = rng->bounded(accs.size());
      m_equippedAccessories.append(accs.takeAt(idx));
    }
  }

  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
}

void GamificationEngine::selectCharacter(const QString& id) {
  for (const auto& c : keytap::allCharacters()) {
    if (id == QLatin1String(c.id)) {
      if (!isItemUnlocked(c.minTotalKeys) || m_equippedCharacterId == id) return;
      m_equippedCharacterId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectOutfit(const QString& id) {
  for (const auto& o : keytap::allOutfits()) {
    if (id == QLatin1String(o.id)) {
      if (!isItemUnlocked(o.minTotalKeys, o.holidayMonth) || m_equippedOutfitId == id) return;
      m_equippedOutfitId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectDesktop(const QString& id) {
  for (const auto& d : keytap::allDesktops()) {
    if (id == QLatin1String(d.id)) {
      if (!isItemUnlocked(d.minTotalKeys, d.holidayMonth) || m_equippedDesktopId == id) return;
      m_equippedDesktopId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::setDeskSize(const QString& size) {
  if (size != QLatin1String("short") && size != QLatin1String("normal") && size != QLatin1String("long")) {
    return;
  }
  if (m_deskSize == size) return;
  m_deskSize = size;
  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
}

void GamificationEngine::selectMonitor(const QString& id) {
  for (const auto& m : keytap::allMonitors()) {
    if (id == QLatin1String(m.id)) {
      if (!isItemUnlocked(m.minTotalKeys) || m_equippedMonitorId == id) return;
      m_equippedMonitorId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectScreenAnim(const QString& id) {
  for (const auto& s : keytap::allScreenAnims()) {
    if (id == QLatin1String(s.id)) {
      if (!isItemUnlocked(s.minTotalKeys) || m_equippedScreenAnimId == id) return;
      m_equippedScreenAnimId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectMascot(const QString& id) {
  for (const auto& m : keytap::allMascots()) {
    if (id == QLatin1String(m.id)) {
      if (!isItemUnlocked(m.minTotalKeys) || m_equippedMascotId == id) return;
      m_equippedMascotId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectBackground(const QString& id) {
  for (const auto& b : keytap::allBackgrounds()) {
    if (id == QLatin1String(b.id)) {
      if (!isItemUnlocked(b.minTotalKeys) || m_equippedBackgroundId == id) return;
      m_equippedBackgroundId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectWallClock(const QString& id) {
  for (const auto& wc : keytap::allWallClocks()) {
    if (id == QLatin1String(wc.id)) {
      if (!isItemUnlocked(wc.minTotalKeys) || m_equippedWallClockId == id) return;
      m_equippedWallClockId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectWall(const QString& id) {
  for (const auto& w : keytap::allWalls()) {
    if (id == QLatin1String(w.id)) {
      if (!isItemUnlocked(w.minTotalKeys) || m_equippedWallId == id) return;
      m_equippedWallId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectFloor(const QString& id) {
  for (const auto& fl : keytap::allFloors()) {
    if (id == QLatin1String(fl.id)) {
      if (!isItemUnlocked(fl.minTotalKeys) || m_equippedFloorId == id) return;
      m_equippedFloorId = id;
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::toggleAccessory(const QString& id) {
  for (const auto& a : keytap::allAccessories()) {
    if (id == QLatin1String(a.id)) {
      if (!isItemUnlocked(a.minTotalKeys, a.holidayMonth1, a.holidayMonth2)) return;
      if (m_equippedAccessories.contains(id)) {
        m_equippedAccessories.removeAll(id);
      } else {
        m_equippedAccessories.removeIf([&id](const QString& existing) {
          return keytap::accessoriesConflict(id, existing);
        });
        m_equippedAccessories.append(id);
      }
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

void GamificationEngine::selectColor(const QString& hex) {
  if (m_customColorHex == hex) return;
  m_customColorHex = hex;
  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
}

void GamificationEngine::equipPack(const QString& packId) {
  for (const auto& pack : keytap::allThemePacks()) {
    if (packId == QLatin1String(pack.id)) {
      if (!isItemUnlocked(pack.minTotalKeys, pack.holidayMonth)) return;
      m_equippedCharacterId = QString::fromLatin1(pack.characterId);
      m_equippedOutfitId = QString::fromLatin1(pack.outfitId);
      m_equippedDesktopId = QString::fromLatin1(pack.desktopId);
      m_equippedMascotId = QString::fromLatin1(pack.mascotId);
      m_equippedBackgroundId = QString::fromLatin1(pack.backgroundId);
      m_equippedMonitorId = QString::fromLatin1(pack.monitorId);
      m_equippedScreenAnimId = QString::fromLatin1(pack.screenAnimId);
      m_equippedWallClockId = QString::fromLatin1(pack.wallClockId);
      m_equippedWallId = QString::fromLatin1(pack.wallId);
      m_equippedFloorId = QString::fromLatin1(pack.floorId);
      m_customColorHex.clear();

      const QString packAcc = QString::fromLatin1(pack.accessoryId);
      m_equippedAccessories = {QStringLiteral("coffee_mug"), QStringLiteral("mech_keyboard"), packAcc};
      persistCustomization();
      Q_EMIT customizationChanged();
      bumpSpriteRevision();
      return;
    }
  }
}

QVariantList GamificationEngine::savedPresetsModel() const {
  return m_savedPresets;
}

void GamificationEngine::saveCurrentPreset(const QString& rawName) {
  QString name = rawName.trimmed();
  if (name.isEmpty()) {
    name = QStringLiteral("My Setup #%1").arg(m_savedPresets.size() + 1);
  }

  QVariantMap preset;
  preset.insert(QStringLiteral("id"), QStringLiteral("preset_%1").arg(QDateTime::currentMSecsSinceEpoch()));
  preset.insert(QStringLiteral("name"), name);
  preset.insert(QStringLiteral("character"), m_equippedCharacterId);
  preset.insert(QStringLiteral("outfit"), m_equippedOutfitId);
  preset.insert(QStringLiteral("customColorHex"), m_customColorHex);
  preset.insert(QStringLiteral("desktop"), m_equippedDesktopId);
  preset.insert(QStringLiteral("deskSize"), m_deskSize);
  preset.insert(QStringLiteral("monitor"), m_equippedMonitorId);
  preset.insert(QStringLiteral("screenAnim"), m_equippedScreenAnimId);
  preset.insert(QStringLiteral("mascot"), m_equippedMascotId);
  preset.insert(QStringLiteral("background"), m_equippedBackgroundId);
  preset.insert(QStringLiteral("wallClock"), m_equippedWallClockId);
  preset.insert(QStringLiteral("wall"), m_equippedWallId);
  preset.insert(QStringLiteral("floor"), m_equippedFloorId);
  preset.insert(QStringLiteral("windowWeather"), m_windowWeather);
  preset.insert(QStringLiteral("showCoffeeSteam"), m_showCoffeeSteam);
  preset.insert(QStringLiteral("accessories"), m_equippedAccessories);
  preset.insert(QStringLiteral("summary"),
    QStringLiteral("%1 · %2 · %3 · %4")
      .arg(m_equippedCharacterId, m_equippedOutfitId, m_equippedDesktopId, m_equippedScreenAnimId));

  bool replaced = false;
  for (int i = 0; i < m_savedPresets.size(); ++i) {
    if (m_savedPresets.at(i).toMap().value(QStringLiteral("name")).toString().compare(name, Qt::CaseInsensitive) == 0) {
      m_savedPresets[i] = preset;
      replaced = true;
      break;
    }
  }
  if (!replaced) {
    m_savedPresets.prepend(preset);
  }

  savePresetsJson();
  Q_EMIT presetsChanged();
}

void GamificationEngine::loadPreset(const QString& id) {
  for (const QVariant& v : m_savedPresets) {
    const QVariantMap p = v.toMap();
    if (p.value(QStringLiteral("id")).toString() != id) continue;

    m_equippedCharacterId = p.value(QStringLiteral("character"), m_equippedCharacterId).toString();
    m_equippedOutfitId = p.value(QStringLiteral("outfit"), m_equippedOutfitId).toString();
    m_customColorHex = p.value(QStringLiteral("customColorHex")).toString();
    m_equippedDesktopId = p.value(QStringLiteral("desktop"), m_equippedDesktopId).toString();
    m_deskSize = p.value(QStringLiteral("deskSize"), QStringLiteral("normal")).toString();
    m_equippedMonitorId = p.value(QStringLiteral("monitor"), QStringLiteral("black")).toString();
    m_equippedScreenAnimId = p.value(QStringLiteral("screenAnim"), QStringLiteral("code")).toString();
    m_equippedMascotId = p.value(QStringLiteral("mascot"), QStringLiteral("none")).toString();
    m_equippedBackgroundId = p.value(QStringLiteral("background"), QStringLiteral("live_window")).toString();
    m_equippedWallClockId = p.value(QStringLiteral("wallClock"), QStringLiteral("none")).toString();
    m_equippedWallId = p.value(QStringLiteral("wall"), QStringLiteral("none")).toString();
    m_equippedFloorId = p.value(QStringLiteral("floor"), QStringLiteral("none")).toString();
    m_windowWeather = p.value(QStringLiteral("windowWeather"), QStringLiteral("auto")).toString();
    m_showCoffeeSteam = p.value(QStringLiteral("showCoffeeSteam"), true).toBool();
    m_equippedAccessories = p.value(QStringLiteral("accessories")).toStringList();

    persistCustomization();
    Q_EMIT customizationChanged();
    bumpSpriteRevision();
    return;
  }
}

void GamificationEngine::deletePreset(const QString& id) {
  for (int i = 0; i < m_savedPresets.size(); ++i) {
    if (m_savedPresets.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
      m_savedPresets.removeAt(i);
      savePresetsJson();
      Q_EMIT presetsChanged();
      return;
    }
  }
}

QVariantList GamificationEngine::achievementsModel() const {
  QVariantList list;
  for (const auto& a : keytap::allAchievements()) {
    const QString id = QString::fromLatin1(a.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("title"), QString::fromUtf8(a.title));
    item.insert(QStringLiteral("description"), QString::fromUtf8(a.description));
    item.insert(QStringLiteral("requirement"), QString::fromUtf8(a.requirementLabel));
    item.insert(QStringLiteral("unlocked"), m_unlockedAchievements.contains(id));
    item.insert(QStringLiteral("badgeColor"), QString::fromLatin1(a.badgeColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::charactersModel() const {
  QVariantList list;
  for (const auto& c : keytap::allCharacters()) {
    const QString id = QString::fromLatin1(c.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(c.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(c.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(c.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(c.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedCharacterId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(c.badgeColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::outfitsModel() const {
  QVariantList list;
  for (const auto& o : keytap::allOutfits()) {
    if (o.holidayMonth != 0) continue;
    const QString id = QString::fromLatin1(o.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(o.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(o.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(o.minTotalKeys, o.holidayLabel));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(o.minTotalKeys, o.holidayMonth));
    item.insert(QStringLiteral("equipped"), m_equippedOutfitId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(o.palette.shirt));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(o.palette.collar));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::holidayOutfitsModel() const {
  QVariantList list;
  for (const auto& o : keytap::allOutfits()) {
    if (o.holidayMonth == 0) continue;
    const QString id = QString::fromLatin1(o.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(o.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(o.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(o.minTotalKeys, o.holidayLabel));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(o.minTotalKeys, o.holidayMonth));
    item.insert(QStringLiteral("holidayActive"), keytap::isHolidayMonthActive(o.holidayMonth));
    item.insert(QStringLiteral("equipped"), m_equippedOutfitId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(o.palette.shirt));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(o.palette.collar));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::desktopsModel() const {
  QVariantList list;
  for (const auto& d : keytap::allDesktops()) {
    const QString id = QString::fromLatin1(d.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(d.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(d.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(d.minTotalKeys, d.holidayLabel));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(d.minTotalKeys, d.holidayMonth));
    item.insert(QStringLiteral("holidayActive"), keytap::isHolidayMonthActive(d.holidayMonth));
    item.insert(QStringLiteral("equipped"), m_equippedDesktopId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(d.topColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(d.accentColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::monitorsModel() const {
  QVariantList list;
  for (const auto& m : keytap::allMonitors()) {
    const QString id = QString::fromLatin1(m.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(m.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(m.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(m.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(m.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedMonitorId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(m.bezelColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(m.standColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::screenAnimsModel() const {
  QVariantList list;
  for (const auto& s : keytap::allScreenAnims()) {
    const QString id = QString::fromLatin1(s.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(s.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(s.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(s.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(s.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedScreenAnimId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(s.previewColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::mascotsModel() const {
  QVariantList list;
  for (const auto& m : keytap::allMascots()) {
    const QString id = QString::fromLatin1(m.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(m.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(m.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(m.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(m.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedMascotId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(m.previewColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::backgroundsModel() const {
  QVariantList list;
  for (const auto& b : keytap::allBackgrounds()) {
    const QString id = QString::fromLatin1(b.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(b.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(b.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(b.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(b.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedBackgroundId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(b.previewColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(b.accentColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::wallClocksModel() const {
  QVariantList list;
  for (const auto& wc : keytap::allWallClocks()) {
    const QString id = QString::fromLatin1(wc.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(wc.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(wc.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(wc.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(wc.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedWallClockId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(wc.previewColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(wc.accentColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::wallsModel() const {
  QVariantList list;
  for (const auto& w : keytap::allWalls()) {
    const QString id = QString::fromLatin1(w.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(w.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(w.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(w.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(w.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedWallId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(w.primaryColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(w.secondaryColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::floorsModel() const {
  QVariantList list;
  for (const auto& fl : keytap::allFloors()) {
    const QString id = QString::fromLatin1(fl.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(fl.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(fl.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(fl.minTotalKeys, ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(fl.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedFloorId == id);
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(fl.primaryColor));
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(fl.secondaryColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::everydayAccessoriesModel() const {
  QVariantList list;
  for (const auto& a : keytap::allAccessories()) {
    if (a.holidayMonth1 != 0) continue;
    const QString id = QString::fromLatin1(a.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(a.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(a.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(a.minTotalKeys, a.holidayLabel));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(a.minTotalKeys));
    item.insert(QStringLiteral("equipped"), m_equippedAccessories.contains(id));
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(a.previewColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::holidayAccessoriesModel() const {
  QVariantList list;
  for (const auto& a : keytap::allAccessories()) {
    if (a.holidayMonth1 == 0) continue;
    const QString id = QString::fromLatin1(a.id);
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(a.name));
    item.insert(QStringLiteral("description"), QString::fromUtf8(a.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(a.minTotalKeys, a.holidayLabel));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(a.minTotalKeys, a.holidayMonth1, a.holidayMonth2));
    item.insert(QStringLiteral("holidayActive"), keytap::isHolidayMonthActive(a.holidayMonth1, a.holidayMonth2));
    item.insert(QStringLiteral("equipped"), m_equippedAccessories.contains(id));
    item.insert(QStringLiteral("previewColor"), QString::fromLatin1(a.previewColor));
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::colorSwatchesModel() const {
  QVariantList list;
  for (const auto& s : keytap::allColorSwatches()) {
    const QString hex = QString::fromLatin1(s.hex);
    QVariantMap item;
    item.insert(QStringLiteral("id"), QString::fromLatin1(s.id));
    item.insert(QStringLiteral("name"), QString::fromUtf8(s.name));
    item.insert(QStringLiteral("hex"), hex);
    item.insert(QStringLiteral("equipped"), m_customColorHex == hex);
    list.append(item);
  }
  return list;
}

QVariantList GamificationEngine::packsModel() const {
  QVariantList list;
  for (const auto& pack : keytap::allThemePacks()) {
    const QString id = QString::fromLatin1(pack.id);
    const bool equipped = (m_equippedCharacterId == QLatin1String(pack.characterId)
      && m_equippedOutfitId == QLatin1String(pack.outfitId)
      && m_equippedDesktopId == QLatin1String(pack.desktopId)
      && m_equippedBackgroundId == QLatin1String(pack.backgroundId)
      && m_equippedWallClockId == QLatin1String(pack.wallClockId)
      && m_equippedWallId == QLatin1String(pack.wallId)
      && m_equippedFloorId == QLatin1String(pack.floorId));
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("name"), QString::fromUtf8(pack.name));
    item.insert(QStringLiteral("themeBadge"), QString::fromUtf8(pack.themeBadge));
    item.insert(QStringLiteral("description"), QString::fromUtf8(pack.description));
    item.insert(QStringLiteral("unlockLabel"), formatUnlockRequirement(pack.minTotalKeys, pack.holidayMonth == 10 ? "Halloween (Oct)" : ""));
    item.insert(QStringLiteral("unlocked"), isItemUnlocked(pack.minTotalKeys, pack.holidayMonth));
    item.insert(QStringLiteral("equipped"), equipped);
    item.insert(QStringLiteral("accentColor"), QString::fromLatin1(pack.accentColor));
    list.append(item);
  }
  return list;
}

