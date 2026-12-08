#include "GamificationEngine.hpp"
#include "CustomizationCatalog.hpp"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QVariantMap>
#include <QtMath>

namespace {
struct RankEntry {
  int level;
  quint64 minXp;
  const char* title;
};

constexpr RankEntry kRanks[] = {
  {1, 0, "Desk Intern"},
  {2, 250, "Junior Clerk"},
  {3, 900, "Keyboard Regular"},
  {4, 2400, "Flow Specialist"},
  {5, 5500, "Systems Crafter"},
  {6, 11000, "Senior Typist"},
  {7, 20000, "Principal Engineer"},
  {8, 35000, "Kernel Architect"},
};

QString formatUnlockRequirement(quint64 minKeys, const char* holidayLabel) {
  if (minKeys == 0) {
    return QStringLiteral("Starter");
  }
  const QString keysText = QStringLiteral("%1 keys").arg(minKeys);
  if (holidayLabel && holidayLabel[0] != '\0') {
    return QStringLiteral("%1 or %2").arg(QString::fromUtf8(holidayLabel), keysText);
  }
  return keysText;
}

QString currentHourKey(const QDateTime& dt) {
  return dt.toString(QStringLiteral("yyyy-MM-dd'T'HH"));
}

QString currentDayKey(const QDate& d) {
  return d.toString(Qt::ISODate);
}

QString currentWeekKey(const QDate& d) {
  int isoYear = d.year();
  const int week = d.weekNumber(&isoYear);
  return QStringLiteral("%1-W%2").arg(isoYear).arg(week, 2, 10, QLatin1Char('0'));
}

QString currentMonthKey(const QDate& d) {
  return d.toString(QStringLiteral("yyyy-MM"));
}

QString currentYearKey(const QDate& d) {
  return QString::number(d.year());
}

QString historyFilePath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/stats_history.json");
}

QJsonObject mapToJson(const QMap<QString, PeriodBucket>& map) {
  QJsonObject obj;
  for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
    QJsonObject entry;
    entry.insert(QStringLiteral("keys"), static_cast<qint64>(it.value().keys));
    entry.insert(QStringLiteral("xp"), static_cast<qint64>(it.value().xp));
    obj.insert(it.key(), entry);
  }
  return obj;
}

void jsonToMap(const QJsonObject& obj, QMap<QString, PeriodBucket>& map) {
  map.clear();
  for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
    const QJsonObject entry = it.value().toObject();
    PeriodBucket b;
    b.keys = static_cast<quint64>(qMax<qint64>(0, entry.value(QStringLiteral("keys")).toInteger()));
    b.xp = static_cast<quint64>(qMax<qint64>(0, entry.value(QStringLiteral("xp")).toInteger()));
    map.insert(it.key(), b);
  }
}

void pruneMap(QMap<QString, PeriodBucket>& map, int maxEntries) {
  while (map.size() > maxEntries) {
    map.erase(map.begin());
  }
}
} // namespace

GamificationEngine::GamificationEngine(QObject* parent) : QObject(parent) {
  loadFromKConfig();
  loadHistoryJson();
  checkDailyRollover();
  m_lastUnlockedCount = countUnlockedItems();
  m_lastKeystrokeMs = QDateTime::currentMSecsSinceEpoch();

  m_comboDecayTimer.setSingleShot(true);
  m_comboDecayTimer.setInterval(kComboDecayMs);
  connect(&m_comboDecayTimer, &QTimer::timeout, this, [this]() {
    if (m_comboCount != 0) {
      m_comboCount = 0;
      Q_EMIT activityChanged();
    }
  });

  m_inactivityTimer.setInterval(1000);
  m_inactivityTimer.setTimerType(Qt::CoarseTimer);
  connect(&m_inactivityTimer, &QTimer::timeout, this, [this]() {
    checkDailyRollover();
    updateInactivityState();
  });
  m_inactivityTimer.start();

  m_wakeTransitionTimer.setSingleShot(true);
  connect(&m_wakeTransitionTimer, &QTimer::timeout, this, [this]() {
    m_isWakingUp = false;
    m_wakingFromStage = IdleStage::None;
    Q_EMIT activityChanged();
  });

  m_historyFlushTimer.setInterval(2000);
  m_historyFlushTimer.setSingleShot(true);
  connect(&m_historyFlushTimer, &QTimer::timeout, this, [this]() {
    if (m_historyDirty) {
      saveHistoryJson();
    }
  });
}

GamificationEngine::~GamificationEngine() {
  if (m_historyDirty) {
    saveHistoryJson();
  }
}

void GamificationEngine::checkDailyRollover() {
  const QDate today = QDate::currentDate();
  if (!m_lastActiveDate.isValid()) {
    m_lastActiveDate = today;
    persistStats();
    return;
  }
  if (m_lastActiveDate == today) {
    return;
  }

  // Update streak based on previous day's progress before resetting today's counter
  if (m_lastActiveDate.daysTo(today) == 1 && m_todayKeystrokes >= static_cast<quint64>(m_dailyGoal)) {
    ++m_currentStreakDays;
  } else if (m_lastActiveDate.daysTo(today) > 1) {
    m_currentStreakDays = 0;
  }

  m_todayKeystrokes = 0;
  m_todayXp = 0;
  m_lastActiveDate = today;
  persistStats();
  saveHistoryJson();
  Q_EMIT statsChanged();
}

void GamificationEngine::recordPeriodActivity(quint64 deltaKeys, quint64 deltaXp) {
  const QDateTime now = QDateTime::currentDateTime();
  const QDate today = now.date();

  auto add = [deltaKeys, deltaXp](QMap<QString, PeriodBucket>& map, const QString& key, int maxKeep) {
    auto& bucket = map[key];
    bucket.keys += deltaKeys;
    bucket.xp += deltaXp;
    if (maxKeep > 0) {
      pruneMap(map, maxKeep);
    }
  };

  add(m_hourlyHistory, currentHourKey(now), 72);
  add(m_dailyHistory, currentDayKey(today), 120);
  add(m_weeklyHistory, currentWeekKey(today), 52);
  add(m_monthlyHistory, currentMonthKey(today), 36);
  add(m_yearlyHistory, currentYearKey(today), 0);

  m_historyDirty = true;
  if (!m_historyFlushTimer.isActive()) {
    m_historyFlushTimer.start();
  }
}

void GamificationEngine::updateInactivityState() {
  if (m_isWakingUp || m_rollingKpm >= kSteadyKpm) {
    return;
  }
  const qint64 elapsedSecs = (QDateTime::currentMSecsSinceEpoch() - m_lastKeystrokeMs) / 1000;
  IdleStage nextStage = IdleStage::None;
  if (elapsedSecs >= kSnoozeSecs) {
    nextStage = IdleStage::Snoozing;
  } else if (elapsedSecs >= kStretchSecs) {
    nextStage = IdleStage::Stretching;
  } else if (elapsedSecs >= kLookAroundSecs) {
    nextStage = IdleStage::LookingAround;
  }

  if (nextStage != m_idleStage) {
    m_idleStage = nextStage;
    Q_EMIT activityChanged();
  }
}

void GamificationEngine::onKeyPulseBatch(quint32 deltaCount, double rollingKpm) {
  checkDailyRollover();
  m_rollingKpm = rollingKpm;
  if (rollingKpm > m_peakKpm) {
    m_peakKpm = rollingKpm;
  }

  if (deltaCount > 0) {
    m_lastKeystrokeMs = QDateTime::currentMSecsSinceEpoch();

    if (m_idleStage != IdleStage::None) {
      m_wakingFromStage = m_idleStage;
      m_idleStage = IdleStage::None;
      m_isWakingUp = true;
      const int wakeMs = (m_wakingFromStage == IdleStage::Snoozing)
        ? 1200
        : (m_wakingFromStage == IdleStage::Stretching ? 950 : 600);
      m_wakeTransitionTimer.start(wakeMs);
    }

    m_totalKeystrokes += deltaCount;
    m_todayKeystrokes += deltaCount;
    m_comboCount += static_cast<int>(deltaCount);
    if (m_comboCount > m_bestCombo) {
      m_bestCombo = m_comboCount;
    }
    m_comboDecayTimer.start();

    const double gain = static_cast<double>(deltaCount) * comboMultiplier();
    const quint64 deltaXp = static_cast<quint64>(qMax(1.0, qRound64(gain) * 1.0));
    m_xp += deltaXp;
    m_todayXp += deltaXp;

    recordPeriodActivity(deltaCount, deltaXp);
    persistStats();
    Q_EMIT statsChanged();

    const int unlockedNow = countUnlockedItems();
    if (unlockedNow != m_lastUnlockedCount) {
      m_lastUnlockedCount = unlockedNow;
      Q_EMIT customizationChanged();
    }
  }

  Q_EMIT activityChanged();
}

quint64 GamificationEngine::thisHourKeystrokes() const {
  return m_hourlyHistory.value(currentHourKey(QDateTime::currentDateTime())).keys;
}
quint64 GamificationEngine::thisHourXp() const {
  return m_hourlyHistory.value(currentHourKey(QDateTime::currentDateTime())).xp;
}
quint64 GamificationEngine::thisWeekKeystrokes() const {
  return m_weeklyHistory.value(currentWeekKey(QDate::currentDate())).keys;
}
quint64 GamificationEngine::thisWeekXp() const {
  return m_weeklyHistory.value(currentWeekKey(QDate::currentDate())).xp;
}
quint64 GamificationEngine::thisMonthKeystrokes() const {
  return m_monthlyHistory.value(currentMonthKey(QDate::currentDate())).keys;
}
quint64 GamificationEngine::thisMonthXp() const {
  return m_monthlyHistory.value(currentMonthKey(QDate::currentDate())).xp;
}
quint64 GamificationEngine::thisYearKeystrokes() const {
  return m_yearlyHistory.value(currentYearKey(QDate::currentDate())).keys;
}
quint64 GamificationEngine::thisYearXp() const {
  return m_yearlyHistory.value(currentYearKey(QDate::currentDate())).xp;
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

int GamificationEngine::speedTierRow() const noexcept {
  if (m_isWakingUp) return 7;
  if (m_rollingKpm >= kOverdriveKpm) return 3;
  if (m_rollingKpm >= kFlowKpm) return 2;
  if (m_rollingKpm >= kSteadyKpm) return 1;

  switch (m_idleStage) {
  case IdleStage::LookingAround: return 4;
  case IdleStage::Stretching: return 5;
  case IdleStage::Snoozing: return 6;
  case IdleStage::None:
  default: return 0;
  }
}

QString GamificationEngine::speedTier() const {
  switch (speedTierRow()) {
  case 7: return QStringLiteral("waking");
  case 6: return QStringLiteral("snoozing");
  case 5: return QStringLiteral("stretching");
  case 4: return QStringLiteral("looking");
  case 3: return QStringLiteral("overdrive");
  case 2: return QStringLiteral("flow");
  case 1: return QStringLiteral("steady");
  default: return QStringLiteral("idle");
  }
}

QString GamificationEngine::speedTierLabel() const {
  if (m_isWakingUp) {
    switch (m_wakingFromStage) {
    case IdleStage::Snoozing: return QStringLiteral("Waking Up!");
    case IdleStage::Stretching: return QStringLiteral("Sitting Down...");
    case IdleStage::LookingAround: return QStringLiteral("Back to Work!");
    case IdleStage::None:
    default: return QStringLiteral("Back to Work!");
    }
  }
  switch (speedTierRow()) {
  case 6: return QStringLiteral("Snoozing");
  case 5: return QStringLiteral("Stretching");
  case 4: return QStringLiteral("Looking Around");
  case 3: return QStringLiteral("Overdrive");
  case 2: return QStringLiteral("Flow");
  case 1: return QStringLiteral("Steady");
  default: return QStringLiteral("Idle");
  }
}

double GamificationEngine::animationFps() const noexcept {
  switch (speedTierRow()) {
  case 7: return 6.0;
  case 6: return 1.5;
  case 5: return 2.5;
  case 4: return 2.5;
  case 3: return 14.0;
  case 2: return 9.0;
  case 1: return 5.0;
  default: return 2.0;
  }
}

double GamificationEngine::comboMultiplier() const noexcept {
  if (m_comboCount >= 120) return 3.0;
  if (m_comboCount >= 60) return 2.0;
  if (m_comboCount >= 20) return 1.5;
  return 1.0;
}

int GamificationEngine::level() const noexcept {
  int lv = 1;
  for (const auto& entry : kRanks) {
    if (m_xp >= entry.minXp) lv = entry.level;
  }
  return lv;
}

QString GamificationEngine::rankTitle() const {
  const char* title = kRanks[0].title;
  for (const auto& entry : kRanks) {
    if (m_xp >= entry.minXp) title = entry.title;
  }
  return QString::fromLatin1(title);
}

void GamificationEngine::setDailyGoal(int goal) {
  const int clamped = qBound(500, goal, 50000);
  if (m_dailyGoal == clamped) return;
  m_dailyGoal = clamped;
  persistStats();
  Q_EMIT configChanged();
}

void GamificationEngine::setOverlayVisible(bool visible) {
  if (m_overlayVisible == visible) return;
  m_overlayVisible = visible;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setWidgetScale(int scale) {
  const int clamped = (scale >= 2) ? 2 : 1;
  if (m_widgetScale == clamped) return;
  m_widgetScale = clamped;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setWidgetMargins(int rightPx, int bottomPx) {
  m_marginRight = rightPx;
  m_marginBottom = bottomPx;
  Q_EMIT overlayChanged();
}

bool GamificationEngine::isItemUnlocked(quint64 minKeys, int holidayMonth1, int holidayMonth2) const {
  if (minKeys == 0 || m_previewAllUnlocks || m_totalKeystrokes >= minKeys) {
    return true;
  }
  return keytap::isHolidayMonthActive(holidayMonth1, holidayMonth2);
}

int GamificationEngine::countUnlockedItems() const {
  int count = 0;
  for (const auto& c : keytap::allCharacters()) {
    if (isItemUnlocked(c.minTotalKeys)) ++count;
  }
  for (const auto& o : keytap::allOutfits()) {
    if (isItemUnlocked(o.minTotalKeys, o.holidayMonth)) ++count;
  }
  for (const auto& d : keytap::allDesktops()) {
    if (isItemUnlocked(d.minTotalKeys, d.holidayMonth)) ++count;
  }
  for (const auto& m : keytap::allMascots()) {
    if (isItemUnlocked(m.minTotalKeys)) ++count;
  }
  for (const auto& b : keytap::allBackgrounds()) {
    if (isItemUnlocked(b.minTotalKeys)) ++count;
  }
  for (const auto& a : keytap::allAccessories()) {
    if (isItemUnlocked(a.minTotalKeys, a.holidayMonth1, a.holidayMonth2)) ++count;
  }
  return count;
}

void GamificationEngine::bumpSpriteRevision() {
  ++m_spriteRevision;
  Q_EMIT spriteRevisionChanged();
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

void GamificationEngine::selectCharacter(const QString& id) {
  for (const auto& c : keytap::allCharacters()) {
    if (id == QLatin1String(c.id)) {
      if (!isItemUnlocked(c.minTotalKeys)) return;
      if (m_equippedCharacterId == id) return;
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
      if (!isItemUnlocked(o.minTotalKeys, o.holidayMonth)) return;
      if (m_equippedOutfitId == id) return;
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
      if (!isItemUnlocked(d.minTotalKeys, d.holidayMonth)) return;
      if (m_equippedDesktopId == id) return;
      m_equippedDesktopId = id;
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
      if (!isItemUnlocked(m.minTotalKeys)) return;
      if (m_equippedMascotId == id) return;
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
      if (!isItemUnlocked(b.minTotalKeys)) return;
      if (m_equippedBackgroundId == id) return;
      m_equippedBackgroundId = id;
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

void GamificationEngine::loadFromKConfig() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  KConfigGroup statsGroup = cfg->group(QStringLiteral("Stats"));
  m_totalKeystrokes = statsGroup.readEntry("TotalKeystrokes", 0ULL);
  m_todayKeystrokes = statsGroup.readEntry("TodayKeystrokes", 0ULL);
  m_todayXp = statsGroup.readEntry("TodayXp", 0ULL);
  m_xp = statsGroup.readEntry("Xp", 0ULL);
  m_peakKpm = statsGroup.readEntry("PeakKpm", 0.0);
  m_bestCombo = statsGroup.readEntry("BestCombo", 0);
  m_currentStreakDays = statsGroup.readEntry("CurrentStreakDays", 0);
  m_dailyGoal = statsGroup.readEntry("DailyGoal", kDefaultDailyGoal);
  const QString lastDateStr = statsGroup.readEntry("LastActiveDate", QString());
  m_lastActiveDate = QDate::fromString(lastDateStr, Qt::ISODate);

  KConfigGroup uiGroup = cfg->group(QStringLiteral("Overlay"));
  m_overlayVisible = uiGroup.readEntry("Visible", true);
  m_marginRight = uiGroup.readEntry("MarginRight", 28);
  m_marginBottom = uiGroup.readEntry("MarginBottom", 56);
  m_widgetScale = qBound(1, uiGroup.readEntry("WidgetScale", 1), 2);

  KConfigGroup customGroup = cfg->group(QStringLiteral("Customization"));
  m_equippedCharacterId = customGroup.readEntry("Character", QStringLiteral("office_worker"));
  m_equippedOutfitId = customGroup.readEntry("Outfit", QStringLiteral("slate"));
  m_equippedDesktopId = customGroup.readEntry("Desktop", QStringLiteral("warm_oak"));
  m_equippedMascotId = customGroup.readEntry("Mascot", QStringLiteral("none"));
  m_equippedBackgroundId = customGroup.readEntry("Background", QStringLiteral("none"));
  m_equippedAccessories = customGroup.readEntry(
    "Accessories",
    QStringList{QStringLiteral("coffee_mug"), QStringLiteral("succulent"), QStringLiteral("mech_keyboard")}
  );
  m_customColorHex = customGroup.readEntry("CustomColorHex", QString());
  m_showCoffeeSteam = customGroup.readEntry("ShowCoffeeSteam", true);
  m_previewAllUnlocks = customGroup.readEntry("PreviewAllUnlocks", false);
}

void GamificationEngine::persistStats() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  KConfigGroup statsGroup = cfg->group(QStringLiteral("Stats"));
  statsGroup.writeEntry("TotalKeystrokes", m_totalKeystrokes);
  statsGroup.writeEntry("TodayKeystrokes", m_todayKeystrokes);
  statsGroup.writeEntry("TodayXp", m_todayXp);
  statsGroup.writeEntry("Xp", m_xp);
  statsGroup.writeEntry("PeakKpm", m_peakKpm);
  statsGroup.writeEntry("BestCombo", m_bestCombo);
  statsGroup.writeEntry("CurrentStreakDays", m_currentStreakDays);
  statsGroup.writeEntry("DailyGoal", m_dailyGoal);
  if (m_lastActiveDate.isValid()) {
    statsGroup.writeEntry("LastActiveDate", m_lastActiveDate.toString(Qt::ISODate));
  }
  cfg->sync();
}

void GamificationEngine::loadHistoryJson() {
  QFile file(historyFilePath());
  if (!file.open(QIODevice::ReadOnly)) {
    // Seed current buckets from existing todayKeystrokes if upgrading from older config
    if (m_todayKeystrokes > 0) {
      recordPeriodActivity(m_todayKeystrokes, m_todayXp > 0 ? m_todayXp : m_xp);
      saveHistoryJson();
    }
    return;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isObject()) {
    return;
  }
  const QJsonObject root = doc.object();
  jsonToMap(root.value(QStringLiteral("hourly")).toObject(), m_hourlyHistory);
  jsonToMap(root.value(QStringLiteral("daily")).toObject(), m_dailyHistory);
  jsonToMap(root.value(QStringLiteral("weekly")).toObject(), m_weeklyHistory);
  jsonToMap(root.value(QStringLiteral("monthly")).toObject(), m_monthlyHistory);
  jsonToMap(root.value(QStringLiteral("yearly")).toObject(), m_yearlyHistory);
}

void GamificationEngine::saveHistoryJson() {
  QJsonObject root;
  root.insert(QStringLiteral("hourly"), mapToJson(m_hourlyHistory));
  root.insert(QStringLiteral("daily"), mapToJson(m_dailyHistory));
  root.insert(QStringLiteral("weekly"), mapToJson(m_weeklyHistory));
  root.insert(QStringLiteral("monthly"), mapToJson(m_monthlyHistory));
  root.insert(QStringLiteral("yearly"), mapToJson(m_yearlyHistory));

  QFile file(historyFilePath());
  if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    m_historyDirty = false;
  }
}

void GamificationEngine::saveWidgetPosition() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  KConfigGroup uiGroup = cfg->group(QStringLiteral("Overlay"));
  uiGroup.writeEntry("Visible", m_overlayVisible);
  uiGroup.writeEntry("MarginRight", m_marginRight);
  uiGroup.writeEntry("MarginBottom", m_marginBottom);
  uiGroup.writeEntry("WidgetScale", m_widgetScale);
  cfg->sync();
}

void GamificationEngine::persistCustomization() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  KConfigGroup customGroup = cfg->group(QStringLiteral("Customization"));
  customGroup.writeEntry("Character", m_equippedCharacterId);
  customGroup.writeEntry("Outfit", m_equippedOutfitId);
  customGroup.writeEntry("Desktop", m_equippedDesktopId);
  customGroup.writeEntry("Mascot", m_equippedMascotId);
  customGroup.writeEntry("Background", m_equippedBackgroundId);
  customGroup.writeEntry("Accessories", m_equippedAccessories);
  customGroup.writeEntry("CustomColorHex", m_customColorHex);
  customGroup.writeEntry("ShowCoffeeSteam", m_showCoffeeSteam);
  customGroup.writeEntry("PreviewAllUnlocks", m_previewAllUnlocks);
  cfg->sync();
}
