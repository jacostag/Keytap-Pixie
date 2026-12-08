#include "GamificationEngine.hpp"
#include "CustomizationCatalog.hpp"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDateTime>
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
} // namespace

GamificationEngine::GamificationEngine(QObject* parent) : QObject(parent) {
  loadFromKConfig();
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
  connect(&m_inactivityTimer, &QTimer::timeout, this, &GamificationEngine::updateInactivityState);
  m_inactivityTimer.start();

  m_wakeTransitionTimer.setSingleShot(true);
  connect(&m_wakeTransitionTimer, &QTimer::timeout, this, [this]() {
    m_isWakingUp = false;
    m_wakingFromStage = IdleStage::None;
    Q_EMIT activityChanged();
  });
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
  m_rollingKpm = rollingKpm;

  if (deltaCount > 0) {
    m_lastKeystrokeMs = QDateTime::currentMSecsSinceEpoch();

    // If waking from an inactivity state, play the tailored back-to-work transition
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
    m_comboDecayTimer.start();

    const double gain = static_cast<double>(deltaCount) * comboMultiplier();
    m_xp += static_cast<quint64>(qMax(1.0, qRound64(gain) * 1.0));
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
  m_xp = statsGroup.readEntry("Xp", 0ULL);
  m_currentStreakDays = statsGroup.readEntry("CurrentStreakDays", 0);
  m_dailyGoal = statsGroup.readEntry("DailyGoal", kDefaultDailyGoal);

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
  statsGroup.writeEntry("Xp", m_xp);
  statsGroup.writeEntry("CurrentStreakDays", m_currentStreakDays);
  statsGroup.writeEntry("DailyGoal", m_dailyGoal);
  cfg->sync();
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
