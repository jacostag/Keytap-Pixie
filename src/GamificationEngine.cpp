#include "GamificationEngine.hpp"
#include "ClockMath.hpp"
#include "CustomizationCatalog.hpp"
#include "SceneLayout.hpp"
#include "UpdateChecker.hpp"

#include <KConfigGroup>
#include <KSharedConfig>
#include <kconfig_version.h>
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

namespace {
inline void syncConfig(const KSharedConfig::Ptr& cfg) {
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
  cfg->syncNow();
#else
  cfg->sync();
#endif
}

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

QString currentHourKey(const QDateTime& dt) { return dt.toString(QStringLiteral("yyyy-MM-dd'T'HH")); }
QString currentDayKey(const QDate& d) { return d.toString(Qt::ISODate); }
QString currentWeekKey(const QDate& d) {
  int isoYear = d.year();
  const int week = d.weekNumber(&isoYear);
  return QStringLiteral("%1-W%2").arg(isoYear).arg(week, 2, 10, QLatin1Char('0'));
}
QString currentMonthKey(const QDate& d) { return d.toString(QStringLiteral("yyyy-MM")); }
QString currentYearKey(const QDate& d) { return QString::number(d.year()); }

QString historyFilePath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/stats_history.json");
}

QString presetsFilePath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/saved_presets.json");
}

QString autostartFilePath() {
  const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
  return cfgDir + QStringLiteral("/autostart/org.kde.keytap.desktop");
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
  loadPresetsJson();
  checkDailyRollover();
  m_lastLevel = level();
  m_goalCelebratedToday = (m_todayKeystrokes >= static_cast<quint64>(m_dailyGoal));
  m_lastUnlockedCount = countUnlockedItems();
  m_lastKeystrokeMs = QDateTime::currentMSecsSinceEpoch();
  m_lastRenderedHour = QTime::currentTime().hour();
  m_lastClockKey = keytap::clockKey(keytap::approxClockHands(QTime::currentTime()));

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
    tickPomodoro();
    refreshClockIfNeeded(QTime::currentTime());
    const int curHour = QTime::currentTime().hour();
    if (curHour != m_lastRenderedHour) {
      m_lastRenderedHour = curHour;
      if (m_equippedBackgroundId == QLatin1String("live_window")) {
        bumpSpriteRevision();
      }
    }
  });
  m_inactivityTimer.start();

  m_wakeTransitionTimer.setSingleShot(true);
  connect(&m_wakeTransitionTimer, &QTimer::timeout, this, [this]() {
    m_isWakingUp = false;
    m_wakingFromStage = IdleStage::None;
    Q_EMIT activityChanged();
  });

  m_mascotReactionTimer.setSingleShot(true);
  m_mascotReactionTimer.setInterval(2200);
  connect(&m_mascotReactionTimer, &QTimer::timeout, this, [this]() {
    m_mascotHappy = false;
    Q_EMIT reactionChanged();
  });

  m_propReactionTimer.setSingleShot(true);
  m_propReactionTimer.setInterval(1800);
  connect(&m_propReactionTimer, &QTimer::timeout, this, [this]() {
    m_propSparkleActive = false;
    m_steamBoostActive = false;
    Q_EMIT reactionChanged();
  });

  m_fullscreenPollTimer.setInterval(3000);
  m_fullscreenPollTimer.setTimerType(Qt::CoarseTimer);
  connect(&m_fullscreenPollTimer, &QTimer::timeout, this, &GamificationEngine::pollFullscreenInhibit);
  m_fullscreenPollTimer.start();

  m_celebrationTimer.setSingleShot(true);
  m_celebrationTimer.setInterval(3600);
  connect(&m_celebrationTimer, &QTimer::timeout, this, [this]() {
    m_celebrating = false;
    m_celebrationMessage.clear();
    Q_EMIT reactionChanged();
  });

  m_updateMessageTimer.setSingleShot(true);
  m_updateMessageTimer.setInterval(5000);
  connect(&m_updateMessageTimer, &QTimer::timeout, this, &GamificationEngine::dismissUpdateMessage);

  m_historyFlushTimer.setInterval(2000);
  m_historyFlushTimer.setSingleShot(true);
  connect(&m_historyFlushTimer, &QTimer::timeout, this, [this]() {
    if (m_historyDirty) {
      saveHistoryJson();
    }
  });
}

GamificationEngine::~GamificationEngine() {
  if (!m_companionMode && m_historyDirty) {
    saveHistoryJson();
  }
}

void GamificationEngine::setCompanionMode(bool enabled) {
  m_companionMode = enabled;
  if (m_companionMode) {
    m_inactivityTimer.stop();
    m_fullscreenPollTimer.stop();
    m_historyFlushTimer.stop();
  }
}

void GamificationEngine::reloadConfigFromDisk() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  cfg->reparseConfiguration();

  const KConfigGroup statsGroup = cfg->group(QStringLiteral("Stats"));
  m_dailyGoal = statsGroup.readEntry("DailyGoal", kDefaultDailyGoal);

  const KConfigGroup uiGroup = cfg->group(QStringLiteral("Overlay"));
  m_overlayVisible = uiGroup.readEntry("Visible", true);
  m_marginRight = uiGroup.readEntry("MarginRight", 28);
  m_marginBottom = uiGroup.readEntry("MarginBottom", 56);
  m_widgetScale = qBound(1, uiGroup.readEntry("WidgetScale", 1), 2);
  m_widgetLocked = uiGroup.readEntry("Locked", false);
  m_widgetOpacity = qBound(0.15, uiGroup.readEntry("Opacity", 0.90), 1.0);
  m_hideCardBackground = uiGroup.readEntry("HideCardBackground", false);
  m_showKeystrokes = uiGroup.readEntry("ShowKeystrokes", true);
  m_showStatus = uiGroup.readEntry("ShowStatus", true);
  m_mascotRoaming = uiGroup.readEntry("MascotRoaming", false);
  m_counterColorHex = uiGroup.readEntry("CounterColorHex", QString());
  m_statusColorHex = uiGroup.readEntry("StatusColorHex", QString());
  m_targetScreenName = uiGroup.readEntry("TargetScreen", QString());
  m_autoHideFullscreen = uiGroup.readEntry("AutoHideFullscreen", true);
  m_onboardingDismissed = uiGroup.readEntry("OnboardingDismissed", false);

  const KConfigGroup scGroup = cfg->group(QStringLiteral("Shortcuts"));
  m_toggleWidgetShortcut = QKeySequence::fromString(scGroup.readEntry("ToggleWidget", QString()), QKeySequence::PortableText);
  m_pomodoroShortcut = QKeySequence::fromString(scGroup.readEntry("TogglePomodoro", QString()), QKeySequence::PortableText);

  const KConfigGroup customGroup = cfg->group(QStringLiteral("Customization"));
  m_equippedCharacterId = customGroup.readEntry("Character", QStringLiteral("office_worker"));
  m_equippedOutfitId = customGroup.readEntry("Outfit", QStringLiteral("slate"));
  m_equippedDesktopId = customGroup.readEntry("Desktop", QStringLiteral("warm_oak"));
  m_deskSize = customGroup.readEntry("DeskSize", QStringLiteral("normal"));
  m_equippedMonitorId = customGroup.readEntry("Monitor", QStringLiteral("black"));
  m_equippedScreenAnimId = customGroup.readEntry("ScreenAnim", QStringLiteral("code"));
  m_equippedMascotId = customGroup.readEntry("Mascot", QStringLiteral("none"));
  m_equippedBackgroundId = customGroup.readEntry("Background", QStringLiteral("live_window"));
  m_equippedWallClockId = customGroup.readEntry("WallClock", QStringLiteral("classic_round"));
  m_equippedWallId = customGroup.readEntry("Wall", QStringLiteral("none"));
  m_equippedFloorId = customGroup.readEntry("Floor", QStringLiteral("none"));
  m_windowWeather = customGroup.readEntry("WindowWeather", QStringLiteral("auto"));
  m_equippedAccessories = customGroup.readEntry(
    "Accessories",
    QStringList{QStringLiteral("coffee_mug"), QStringLiteral("succulent"), QStringLiteral("mech_keyboard")}
  );
  m_customColorHex = customGroup.readEntry("CustomColorHex", QString());
  m_showCoffeeSteam = customGroup.readEntry("ShowCoffeeSteam", true);
  m_deskLampOn = customGroup.readEntry("DeskLampOn", true);
  m_previewAllUnlocks = customGroup.readEntry("PreviewAllUnlocks", false);
  m_dailyRandomize = customGroup.readEntry("DailyRandomize", false);
  m_notificationsEnabled = customGroup.readEntry("NotificationsEnabled", true);

  loadPresetsJson();
  bumpSpriteRevision();
  Q_EMIT configChanged();
  Q_EMIT overlayChanged();
  Q_EMIT shortcutsChanged();
  Q_EMIT customizationChanged();
  Q_EMIT presetsChanged();
}

QVariantMap GamificationEngine::liveStateSnapshot() const {
  QVariantMap m;
  m.insert(QStringLiteral("totalKeystrokes"), m_totalKeystrokes);
  m.insert(QStringLiteral("todayKeystrokes"), m_todayKeystrokes);
  m.insert(QStringLiteral("todayXp"), m_todayXp);
  m.insert(QStringLiteral("xp"), m_xp);
  m.insert(QStringLiteral("peakKpm"), m_peakKpm);
  m.insert(QStringLiteral("bestCombo"), m_bestCombo);
  m.insert(QStringLiteral("currentStreakDays"), m_currentStreakDays);
  m.insert(QStringLiteral("dailyGoal"), m_dailyGoal);
  m.insert(QStringLiteral("rollingKpm"), m_rollingKpm);
  m.insert(QStringLiteral("comboCount"), m_comboCount);
  m.insert(QStringLiteral("pomodoroRunning"), m_pomodoroRunning);
  m.insert(QStringLiteral("pomodoroOnBreak"), m_pomodoroOnBreak);
  m.insert(QStringLiteral("pomodoroRemainingSecs"), m_pomodoroRemainingSecs);
  m.insert(QStringLiteral("pomodoroCompleted"), m_pomodoroCompleted);
  m.insert(QStringLiteral("monitoredKeyboards"), m_monitoredKeyboards);
  m.insert(QStringLiteral("inputPermissionDenied"), m_inputPermissionDenied);
  m.insert(QStringLiteral("overlayVisible"), m_overlayVisible);
  m.insert(QStringLiteral("marginRight"), m_marginRight);
  m.insert(QStringLiteral("marginBottom"), m_marginBottom);
  m.insert(QStringLiteral("unlockedAchievements"), QStringList(m_unlockedAchievements.begin(), m_unlockedAchievements.end()));
  m.insert(QStringLiteral("historyRevision"), m_historyRevision);
  return m;
}

void GamificationEngine::applyRemoteLiveState(const QVariantMap& state) {
  if (state.isEmpty()) return;

  bool statsDirty = false;
  bool activityDirty = false;
  bool pomoDirty = false;
  bool overlayDirty = false;

  const quint64 newTotal = state.value(QStringLiteral("totalKeystrokes"), m_totalKeystrokes).toULongLong();
  const quint64 newToday = state.value(QStringLiteral("todayKeystrokes"), m_todayKeystrokes).toULongLong();
  const quint64 newTodayXp = state.value(QStringLiteral("todayXp"), m_todayXp).toULongLong();
  const quint64 newXp = state.value(QStringLiteral("xp"), m_xp).toULongLong();
  const double newPeak = state.value(QStringLiteral("peakKpm"), m_peakKpm).toDouble();
  const int newBestCombo = state.value(QStringLiteral("bestCombo"), m_bestCombo).toInt();
  const int newStreak = state.value(QStringLiteral("currentStreakDays"), m_currentStreakDays).toInt();
  const QStringList achList = state.value(QStringLiteral("unlockedAchievements")).toStringList();
  const QSet<QString> newAch(achList.begin(), achList.end());
  const int newHistRev = state.value(QStringLiteral("historyRevision"), m_historyRevision).toInt();

  if (newTotal != m_totalKeystrokes || newToday != m_todayKeystrokes || newTodayXp != m_todayXp
      || newXp != m_xp || !qFuzzyCompare(newPeak + 1.0, m_peakKpm + 1.0)
      || newBestCombo != m_bestCombo || newStreak != m_currentStreakDays
      || newAch != m_unlockedAchievements || newHistRev != m_historyRevision) {
    m_totalKeystrokes = newTotal;
    m_todayKeystrokes = newToday;
    m_todayXp = newTodayXp;
    m_xp = newXp;
    m_peakKpm = newPeak;
    m_bestCombo = newBestCombo;
    m_currentStreakDays = newStreak;
    m_unlockedAchievements = newAch;
    if (newHistRev != m_historyRevision) {
      m_historyRevision = newHistRev;
      loadHistoryJson();
    }
    statsDirty = true;
  }

  const double newKpm = state.value(QStringLiteral("rollingKpm"), m_rollingKpm).toDouble();
  const int newCombo = state.value(QStringLiteral("comboCount"), m_comboCount).toInt();
  if (!qFuzzyCompare(newKpm + 1.0, m_rollingKpm + 1.0) || newCombo != m_comboCount) {
    m_rollingKpm = newKpm;
    m_comboCount = newCombo;
    activityDirty = true;
  }

  const bool newPomoRun = state.value(QStringLiteral("pomodoroRunning"), m_pomodoroRunning).toBool();
  const bool newPomoBreak = state.value(QStringLiteral("pomodoroOnBreak"), m_pomodoroOnBreak).toBool();
  const int newPomoRem = state.value(QStringLiteral("pomodoroRemainingSecs"), m_pomodoroRemainingSecs).toInt();
  const int newPomoDone = state.value(QStringLiteral("pomodoroCompleted"), m_pomodoroCompleted).toInt();
  if (newPomoRun != m_pomodoroRunning || newPomoBreak != m_pomodoroOnBreak
      || newPomoRem != m_pomodoroRemainingSecs || newPomoDone != m_pomodoroCompleted) {
    m_pomodoroRunning = newPomoRun;
    m_pomodoroOnBreak = newPomoBreak;
    m_pomodoroRemainingSecs = newPomoRem;
    m_pomodoroCompleted = newPomoDone;
    pomoDirty = true;
  }

  const bool newOverlay = state.value(QStringLiteral("overlayVisible"), m_overlayVisible).toBool();
  const int newMR = state.value(QStringLiteral("marginRight"), m_marginRight).toInt();
  const int newMB = state.value(QStringLiteral("marginBottom"), m_marginBottom).toInt();
  if (newOverlay != m_overlayVisible || newMR != m_marginRight || newMB != m_marginBottom) {
    m_overlayVisible = newOverlay;
    m_marginRight = newMR;
    m_marginBottom = newMB;
    overlayDirty = true;
  }

  setInputStatus(
    state.value(QStringLiteral("monitoredKeyboards"), m_monitoredKeyboards).toInt(),
    state.value(QStringLiteral("inputPermissionDenied"), m_inputPermissionDenied).toBool()
  );

  if (statsDirty) Q_EMIT statsChanged();
  if (activityDirty) Q_EMIT activityChanged();
  if (pomoDirty) Q_EMIT pomodoroChanged();
  if (overlayDirty) Q_EMIT overlayChanged();
}

void GamificationEngine::sendDesktopNotification(const QString& summary, const QString& body) {
  if (!m_notificationsEnabled) return;
  QDBusInterface notify(
    QStringLiteral("org.freedesktop.Notifications"),
    QStringLiteral("/org/freedesktop/Notifications"),
    QStringLiteral("org.freedesktop.Notifications"),
    QDBusConnection::sessionBus()
  );
  if (!notify.isValid()) return;
  notify.asyncCall(
    QStringLiteral("Notify"),
    QStringLiteral("Keytap"),
    static_cast<quint32>(0),
    QStringLiteral("org.kde.keytap"),
    summary,
    body,
    QStringList(),
    QVariantMap(),
    4000
  );
}

void GamificationEngine::triggerCelebration(const QString& message, const QString& notifyBody) {
  m_celebrating = true;
  m_celebrationMessage = message;
  m_celebrationTimer.start();
  Q_EMIT reactionChanged();
  if (!notifyBody.isEmpty()) {
    sendDesktopNotification(message, notifyBody);
  }
}

void GamificationEngine::petMascot() {
  if (m_equippedMascotId == QLatin1String("none") || m_equippedMascotId.isEmpty()) {
    return;
  }
  ++m_mascotPets;
  m_mascotHappy = true;
  m_mascotReactionTimer.start();
  persistStats();
  evaluateAchievements();
  Q_EMIT reactionChanged();
}

void GamificationEngine::togglePomodoro() {
  m_pomodoroRunning = !m_pomodoroRunning;
  Q_EMIT pomodoroChanged();
  Q_EMIT activityChanged();
  if (m_companionMode) {
    Q_EMIT pomodoroActionRequested(QStringLiteral("toggle"));
  }
}

void GamificationEngine::resetPomodoro() {
  m_pomodoroRunning = false;
  m_pomodoroOnBreak = false;
  m_pomodoroRemainingSecs = kPomodoroWorkSecs;
  Q_EMIT pomodoroChanged();
  Q_EMIT activityChanged();
  if (m_companionMode) {
    Q_EMIT pomodoroActionRequested(QStringLiteral("reset"));
  }
}

void GamificationEngine::tickPomodoro() {
  if (!m_pomodoroRunning) return;
  if (m_pomodoroRemainingSecs > 0) {
    --m_pomodoroRemainingSecs;
    Q_EMIT pomodoroChanged();
    return;
  }
  if (!m_pomodoroOnBreak) {
    ++m_pomodoroCompleted;
    m_pomodoroOnBreak = true;
    m_pomodoroRemainingSecs = kPomodoroBreakSecs;
    persistStats();
    evaluateAchievements();
    triggerCelebration(
      QStringLiteral("Coffee Break!"),
      QStringLiteral("Focus sprint complete! Take a 5-minute break.")
    );
  } else {
    m_pomodoroOnBreak = false;
    m_pomodoroRunning = false;
    m_pomodoroRemainingSecs = kPomodoroWorkSecs;
    triggerCelebration(
      QStringLiteral("Break Finished!"),
      QStringLiteral("Ready for your next 25-minute focus sprint.")
    );
  }
  Q_EMIT pomodoroChanged();
  Q_EMIT activityChanged();
}

QString GamificationEngine::pomodoroTimeText() const {
  const int mins = m_pomodoroRemainingSecs / 60;
  const int secs = m_pomodoroRemainingSecs % 60;
  return QStringLiteral("%1:%2")
    .arg(mins, 2, 10, QLatin1Char('0'))
    .arg(secs, 2, 10, QLatin1Char('0'));
}

void GamificationEngine::evaluateAchievements() {
  auto tryUnlock = [this](const char* id, const QString& title, bool condition) {
    const QString key = QString::fromLatin1(id);
    if (!condition || m_unlockedAchievements.contains(key)) return;
    m_unlockedAchievements.insert(key);
    persistStats();
    triggerCelebration(QStringLiteral("Unlocked: %1").arg(title), title);
    Q_EMIT statsChanged();
  };

  const int curHour = QTime::currentTime().hour();
  tryUnlock("first_steps", QStringLiteral("First Morning Brew"), m_totalKeystrokes >= 25);
  tryUnlock("thousand_club", QStringLiteral("1,000 Club"), m_totalKeystrokes >= 1000);
  tryUnlock("ten_thousand", QStringLiteral("10,000 Legend"), m_totalKeystrokes >= 10000);
  tryUnlock("steady_rhythm", QStringLiteral("Steady Rhythm"), m_bestCombo >= 25);
  tryUnlock("flow_state", QStringLiteral("Into the Flow"), m_peakKpm >= 160.0);
  tryUnlock("overdrive_burst", QStringLiteral("Overdrive Sprinter"), m_peakKpm >= 280.0);
  tryUnlock("night_owl", QStringLiteral("Night Owl"), m_todayKeystrokes > 0 && curHour >= 0 && curHour < 5);
  tryUnlock("goal_crusher", QStringLiteral("Goal Crusher"), m_todayKeystrokes >= static_cast<quint64>(m_dailyGoal));
  tryUnlock("pet_lover", QStringLiteral("Best Friend"), m_mascotPets >= 5);
  tryUnlock("pomodoro_pro", QStringLiteral("Deep Focus"), m_pomodoroCompleted >= 1);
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

  if (m_lastActiveDate.daysTo(today) == 1 && m_todayKeystrokes >= static_cast<quint64>(m_dailyGoal)) {
    ++m_currentStreakDays;
  } else if (m_lastActiveDate.daysTo(today) > 1) {
    m_currentStreakDays = 0;
  }

  m_todayKeystrokes = 0;
  m_todayXp = 0;
  m_goalCelebratedToday = false;
  m_lastActiveDate = today;
  if (m_dailyRandomize) {
    randomizeSelection();
  }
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
  add(m_dailyHistory, currentDayKey(today), 366);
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

    // Level-up & Daily Goal celebrations
    const int newLevel = level();
    if (newLevel > m_lastLevel) {
      m_lastLevel = newLevel;
      triggerCelebration(
        QStringLiteral("Level %1: %2!").arg(newLevel).arg(rankTitle()),
        QStringLiteral("You reached Level %1 (%2)!").arg(newLevel).arg(rankTitle())
      );
    } else if (!m_goalCelebratedToday && m_todayKeystrokes >= static_cast<quint64>(m_dailyGoal)) {
      m_goalCelebratedToday = true;
      triggerCelebration(
        QStringLiteral("Daily Goal Met!"),
        QStringLiteral("You hit your daily target of %1 keystrokes!").arg(m_dailyGoal)
      );
    }

    evaluateAchievements();

    const int unlockedNow = countUnlockedItems();
    if (unlockedNow != m_lastUnlockedCount) {
      m_lastUnlockedCount = unlockedNow;
      Q_EMIT customizationChanged();
    }
  }

  Q_EMIT activityChanged();
}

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

int GamificationEngine::speedTierRow() const noexcept {
  if (m_isWakingUp) return 7;
  if (m_pomodoroRunning && m_pomodoroOnBreak) return 0; // Coffee break!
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
  if (m_pomodoroRunning && m_pomodoroOnBreak) {
    return QStringLiteral("Coffee Break");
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
  if (m_companionMode) {
    auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
    cfg->reparseConfiguration();
    cfg->group(QStringLiteral("Stats")).writeEntry("DailyGoal", m_dailyGoal);
    syncConfig(cfg);
    Q_EMIT externalConfigSaved();
  } else {
    persistStats();
  }
  Q_EMIT configChanged();
}

void GamificationEngine::setOverlayVisible(bool visible) {
  if (m_overlayVisible == visible) return;
  m_overlayVisible = visible;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::toggleOverlay() {
  if (effectiveOverlayVisible()) {
    setOverlayVisible(false);
    return;
  }
  const bool changed = !m_overlayVisible || m_dndPaused;
  m_dndPaused = false;
  m_overlayVisible = true;
  if (changed) {
    saveWidgetPosition();
    Q_EMIT overlayChanged();
  }
}

void GamificationEngine::setToggleWidgetShortcut(const QKeySequence& seq) {
  if (m_toggleWidgetShortcut == seq) return;
  m_toggleWidgetShortcut = seq;
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  if (m_companionMode) cfg->reparseConfiguration();
  KConfigGroup scGroup = cfg->group(QStringLiteral("Shortcuts"));
  scGroup.writeEntry("ToggleWidget", m_toggleWidgetShortcut.toString(QKeySequence::PortableText));
  syncConfig(cfg);
  Q_EMIT shortcutsChanged();
  if (m_companionMode) Q_EMIT externalConfigSaved();
}

void GamificationEngine::setPomodoroShortcut(const QKeySequence& seq) {
  if (m_pomodoroShortcut == seq) return;
  m_pomodoroShortcut = seq;
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  if (m_companionMode) cfg->reparseConfiguration();
  KConfigGroup scGroup = cfg->group(QStringLiteral("Shortcuts"));
  scGroup.writeEntry("TogglePomodoro", m_pomodoroShortcut.toString(QKeySequence::PortableText));
  syncConfig(cfg);
  Q_EMIT shortcutsChanged();
  if (m_companionMode) Q_EMIT externalConfigSaved();
}

void GamificationEngine::setWidgetScale(int scale) {
  const int clamped = (scale >= 2) ? 2 : 1;
  if (m_widgetScale == clamped) return;
  m_widgetScale = clamped;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setWidgetLocked(bool locked) {
  if (m_widgetLocked == locked) return;
  m_widgetLocked = locked;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setWidgetOpacity(double opacity) {
  const double clamped = qBound(0.15, opacity, 1.0);
  if (qFuzzyCompare(m_widgetOpacity, clamped)) return;
  m_widgetOpacity = clamped;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setHideCardBackground(bool hide) {
  if (m_hideCardBackground == hide) return;
  m_hideCardBackground = hide;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setShowKeystrokes(bool show) {
  if (m_showKeystrokes == show) return;
  m_showKeystrokes = show;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setShowStatus(bool show) {
  if (m_showStatus == show) return;
  m_showStatus = show;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setMascotRoaming(bool roaming) {
  if (m_mascotRoaming == roaming) return;
  m_mascotRoaming = roaming;
  saveWidgetPosition();
  bumpSpriteRevision();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setCounterColorHex(const QString& hex) {
  const QString trimmed = hex.trimmed();
  if (m_counterColorHex == trimmed) return;
  m_counterColorHex = trimmed;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setStatusColorHex(const QString& hex) {
  const QString trimmed = hex.trimmed();
  if (m_statusColorHex == trimmed) return;
  m_statusColorHex = trimmed;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setTargetScreenName(const QString& screenName) {
  const QString trimmed = screenName.trimmed();
  if (m_targetScreenName == trimmed) return;
  m_targetScreenName = trimmed;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

QStringList GamificationEngine::availableScreens() const {
  QStringList list;
  list.append(QString()); // empty = Active / Primary Screen
  for (QScreen* s : QGuiApplication::screens()) {
    if (s && !s->name().isEmpty()) {
      list.append(s->name());
    }
  }
  return list;
}

void GamificationEngine::setAutoHideFullscreen(bool enabled) {
  if (m_autoHideFullscreen == enabled) return;
  m_autoHideFullscreen = enabled;
  if (!m_autoHideFullscreen) {
    m_fullscreenSuppressed = false;
  } else {
    pollFullscreenInhibit();
  }
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::setDndPaused(bool paused) {
  if (m_dndPaused == paused) return;
  m_dndPaused = paused;
  Q_EMIT overlayChanged();
}

void GamificationEngine::snapToCorner(const QString& corner, int screenW, int screenH, int winW, int winH) {
  const int safeW = qMax(320, screenW);
  const int safeH = qMax(240, screenH);
  const int maxR = qMax(16, safeW - winW - 20);
  const int maxB = qMax(16, safeH - winH - 20);
  int nextR = 28;
  int nextB = 56;
  if (corner == QLatin1String("top-left")) {
    nextR = maxR;
    nextB = maxB;
  } else if (corner == QLatin1String("top-right")) {
    nextR = 20;
    nextB = maxB;
  } else if (corner == QLatin1String("bottom-left")) {
    nextR = maxR;
    nextB = 56;
  } else if (corner == QLatin1String("center")) {
    nextR = qMax(16, (safeW - winW) / 2);
    nextB = qMax(16, (safeH - winH) / 2);
  } else {
    // bottom-right default
    nextR = 28;
    nextB = 56;
  }
  m_marginRight = nextR;
  m_marginBottom = nextB;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::resetWidgetPosition() {
  m_marginRight = 28;
  m_marginBottom = 56;
  m_targetScreenName.clear();
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::dismissOnboarding() {
  if (m_onboardingDismissed) return;
  m_onboardingDismissed = true;
  saveWidgetPosition();
  Q_EMIT overlayChanged();
}

void GamificationEngine::pollFullscreenInhibit() {
  if (!m_autoHideFullscreen) return;
  QDBusConnection bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) return;
  QDBusInterface iface(
    QStringLiteral("org.freedesktop.PowerManagement.Inhibit"),
    QStringLiteral("/org/freedesktop/PowerManagement/Inhibit"),
    QStringLiteral("org.freedesktop.PowerManagement.Inhibit"),
    bus
  );
  if (!iface.isValid()) return;
  QDBusReply<bool> reply = iface.call(QStringLiteral("HasInhibit"));
  const bool inhibited = reply.isValid() && reply.value();
  if (inhibited != m_fullscreenSuppressed) {
    m_fullscreenSuppressed = inhibited;
    Q_EMIT overlayChanged();
  }
}

void GamificationEngine::interactDeskProp(const QString& zone) {
  if (zone.isEmpty()) return;

  if (zone == QLatin1String("monitor")) {
    // Randomly pick a different unlocked screen animation with no sparkle overlay
    QStringList candidates;
    for (const auto& anim : keytap::allScreenAnims()) {
      const QString id = QString::fromLatin1(anim.id);
      if (isItemUnlocked(anim.minTotalKeys) && id != m_equippedScreenAnimId) {
        candidates.append(id);
      }
    }
    if (!candidates.isEmpty()) {
      const int idx = QRandomGenerator::global()->bounded(candidates.size());
      selectScreenAnim(candidates.at(idx));
    }
    return;
  }

  if (zone == QLatin1String("mug")) {
    m_steamBoostActive = true;
    m_propReactionTimer.start();
    Q_EMIT reactionChanged();
    return;
  }

  if (zone == QLatin1String("background") && keytap::isWeatherWindowBackground(m_equippedBackgroundId)) {
    static const QStringList kWeatherCycle = {
      QStringLiteral("auto"),
      QStringLiteral("clear"),
      QStringLiteral("rain"),
      QStringLiteral("snow"),
    };
    const int curIdx = kWeatherCycle.indexOf(m_windowWeather);
    const QString nextWeather = kWeatherCycle.at((curIdx + 1) % kWeatherCycle.size());
    setWindowWeather(nextWeather);
  } else if (zone == QLatin1String("desk_lamp")) {
    setDeskLampOn(!m_deskLampOn);
  }

  const bool hasSideBg = !m_equippedBackgroundId.isEmpty() && m_equippedBackgroundId != QLatin1String("none");
  const bool hasMug = m_equippedAccessories.contains(QStringLiteral("coffee_mug"))
                   || m_equippedAccessories.contains(QStringLiteral("valentine_set"));
  const bool hasMascot = !m_equippedMascotId.isEmpty() && m_equippedMascotId != QLatin1String("none");
  const keytap::SceneHitInput hitInput{
    hasSideBg,
    hasMug,
    m_equippedMonitorId,
    m_equippedAccessories,
    m_equippedWallClockId,
    m_equippedBackgroundId,
    hasMascot,
    m_equippedMascotId,
    m_mascotRoaming,
  };
  const QRect targetRect = keytap::scenePropRect(zone, hitInput);
  m_propSparkleRect = targetRect.isValid() ? QRectF(targetRect) : QRectF();
  m_propSparkleActive = true;
  m_propReactionTimer.start();
  Q_EMIT reactionChanged();
}

QRectF GamificationEngine::mugRect() const {
  const bool hasSideBg = !m_equippedBackgroundId.isEmpty() && m_equippedBackgroundId != QLatin1String("none");
  return QRectF(keytap::mugHitRect(hasSideBg));
}

bool GamificationEngine::mascotOnDesktop() const {
  return keytap::isDesktopMascot(m_equippedMascotId);
}

bool GamificationEngine::mascotCanRoam() const {
  return keytap::mascotCanRoam(m_equippedMascotId);
}

QRectF GamificationEngine::mascotRect() const {
  const bool hasSideBg = !m_equippedBackgroundId.isEmpty() && m_equippedBackgroundId != QLatin1String("none");
  const QRect deskRect = keytap::desktopMascotHitRect(hasSideBg, m_equippedMascotId);
  return deskRect.isValid() ? QRectF(deskRect) : QRectF();
}

QString GamificationEngine::hitTestScene(double gx, double gy) const {
  const bool hasSideBg = !m_equippedBackgroundId.isEmpty() && m_equippedBackgroundId != QLatin1String("none");
  const bool hasMug = m_equippedAccessories.contains(QStringLiteral("coffee_mug"))
                   || m_equippedAccessories.contains(QStringLiteral("valentine_set"));
  const bool hasMascot = !m_equippedMascotId.isEmpty() && m_equippedMascotId != QLatin1String("none");
  return keytap::hitTestScene(gx, gy, {
    hasSideBg,
    hasMug,
    m_equippedMonitorId,
    m_equippedAccessories,
    m_equippedWallClockId,
    m_equippedBackgroundId,
    hasMascot,
    m_equippedMascotId,
    m_mascotRoaming,
  });
}

bool GamificationEngine::autostartEnabled() const {
  return QFile::exists(autostartFilePath());
}

void GamificationEngine::setAutostartEnabled(bool enabled) {
  const QString path = autostartFilePath();
  if (enabled) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
      QTextStream out(&f);
      out << "[Desktop Entry]\n"
          << "Type=Application\n"
          << "Name=Keytap\n"
          << "Comment=Privacy-first gamified keystroke companion for KDE Plasma 6\n"
          << "Exec=keytap-ui\n"
          << "Icon=org.kde.keytap\n"
          << "X-KDE-autostart-phase=2\n";
    }
  } else {
    QFile::remove(path);
  }
  Q_EMIT configChanged();
}

void GamificationEngine::setNotificationsEnabled(bool enabled) {
  if (m_notificationsEnabled == enabled) return;
  m_notificationsEnabled = enabled;
  persistCustomization();
  Q_EMIT configChanged();
}

QString GamificationEngine::appVersion() const {
#ifdef KEYTAP_VERSION
  return QStringLiteral(KEYTAP_VERSION);
#else
  return QStringLiteral("0.0.0");
#endif
}

void GamificationEngine::dismissUpdateMessage() {
  m_updateMessageTimer.stop();
  if (!m_updateMessageVisible) {
    return;
  }
  m_updateMessageVisible = false;
  Q_EMIT updateStatusChanged();
}

void GamificationEngine::applyUpdateCheckPayload(const QByteArray& payload, const QString& errorMessage) {
  m_updateChecking = false;

  if (!errorMessage.isEmpty()) {
    m_updateMessage = QStringLiteral("Could not check for updates: %1").arg(errorMessage);
    m_updateMessageType = QStringLiteral("error");
    m_updateMessageVisible = true;
    m_updateMessageTimer.start();
    Q_EMIT updateStatusChanged();
    return;
  }

  const keytap::LatestReleaseInfo info = keytap::parseLatestReleaseJson(payload);
  if (!info.valid) {
    m_updateMessage = QStringLiteral("Could not read latest release information.");
    m_updateMessageType = QStringLiteral("error");
    m_updateMessageVisible = true;
    m_updateMessageTimer.start();
    Q_EMIT updateStatusChanged();
    return;
  }

  if (keytap::compareVersions(info.version, appVersion()) > 0) {
    m_updateAvailable = true;
    m_latestReleaseVersion = info.version;
    m_latestReleaseUrl = info.releaseUrl;
    m_updateMessage = QStringLiteral("New version v%1 is available (current: v%2).").arg(info.version, appVersion());
    m_updateMessageType = QStringLiteral("positive");
  } else {
    m_updateAvailable = false;
    m_latestReleaseVersion = info.version;
    m_latestReleaseUrl = info.releaseUrl;
    m_updateMessage = QStringLiteral("You're up to date (v%1).").arg(appVersion());
    m_updateMessageType = QStringLiteral("info");
  }

  m_updateMessageVisible = true;
  m_updateMessageTimer.start();
  Q_EMIT updateStatusChanged();
}

void GamificationEngine::checkForUpdates() {
  if (m_updateChecking) {
    return;
  }

  m_updateChecking = true;
  m_updateMessageTimer.stop();
  m_updateMessageVisible = false;
  Q_EMIT updateStatusChanged();

  if (!m_networkManager) {
    m_networkManager = new QNetworkAccessManager(this);
  }

  QNetworkRequest request{QUrl(keytap::latestReleaseApiUrl())};
  request.setTransferTimeout(10000);
  request.setRawHeader("Accept", "application/vnd.github+json");
  request.setRawHeader("User-Agent", QStringLiteral("Keytap/%1").arg(appVersion()).toUtf8());

  QNetworkReply* reply = m_networkManager->get(request);
  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    const QByteArray body = reply->readAll();
    const auto err = reply->error();
    const QString errStr = (err == QNetworkReply::NoError) ? QString() : reply->errorString();
    reply->deleteLater();
    applyUpdateCheckPayload(body, errStr);
  });
}

void GamificationEngine::setInputStatus(int keyboardCount, bool permissionDenied) {
  if (m_monitoredKeyboards == keyboardCount && m_inputPermissionDenied == permissionDenied) {
    return;
  }
  m_monitoredKeyboards = keyboardCount;
  m_inputPermissionDenied = permissionDenied;
  Q_EMIT inputStatusChanged();
}

void GamificationEngine::setWindowWeather(const QString& weather) {
  if (m_windowWeather == weather) return;
  m_windowWeather = weather;
  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
}

void GamificationEngine::setDeskLampOn(bool on) {
  if (m_deskLampOn == on) return;
  m_deskLampOn = on;
  persistCustomization();
  Q_EMIT customizationChanged();
  bumpSpriteRevision();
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

void GamificationEngine::loadFromKConfig() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  KConfigGroup statsGroup = cfg->group(QStringLiteral("Stats"));
  m_totalKeystrokes = statsGroup.readEntry("TotalKeystrokes", 0ULL);
  m_todayKeystrokes = statsGroup.readEntry("TodayKeystrokes", 0ULL);
  m_todayXp = statsGroup.readEntry("TodayXp", 0ULL);
  m_xp = statsGroup.readEntry("Xp", 0ULL);
  m_peakKpm = statsGroup.readEntry("PeakKpm", 0.0);
  m_bestCombo = statsGroup.readEntry("BestCombo", 0);
  m_mascotPets = statsGroup.readEntry("MascotPets", 0);
  m_pomodoroCompleted = statsGroup.readEntry("PomodoroCompleted", 0);
  m_currentStreakDays = statsGroup.readEntry("CurrentStreakDays", 0);
  m_dailyGoal = statsGroup.readEntry("DailyGoal", kDefaultDailyGoal);
  m_lastActiveDate = QDate::fromString(statsGroup.readEntry("LastActiveDate", QString()), Qt::ISODate);
  const QStringList achList = statsGroup.readEntry("UnlockedAchievements", QStringList());
  m_unlockedAchievements = QSet<QString>(achList.begin(), achList.end());

  KConfigGroup uiGroup = cfg->group(QStringLiteral("Overlay"));
  m_overlayVisible = uiGroup.readEntry("Visible", true);
  m_marginRight = uiGroup.readEntry("MarginRight", 28);
  m_marginBottom = uiGroup.readEntry("MarginBottom", 56);
  m_widgetScale = qBound(1, uiGroup.readEntry("WidgetScale", 1), 2);
  m_widgetLocked = uiGroup.readEntry("Locked", false);
  m_widgetOpacity = qBound(0.15, uiGroup.readEntry("Opacity", 0.90), 1.0);
  m_hideCardBackground = uiGroup.readEntry("HideCardBackground", false);
  m_showKeystrokes = uiGroup.readEntry("ShowKeystrokes", true);
  m_showStatus = uiGroup.readEntry("ShowStatus", true);
  m_mascotRoaming = uiGroup.readEntry("MascotRoaming", false);
  m_counterColorHex = uiGroup.readEntry("CounterColorHex", QString());
  m_statusColorHex = uiGroup.readEntry("StatusColorHex", QString());
  m_targetScreenName = uiGroup.readEntry("TargetScreen", QString());
  m_autoHideFullscreen = uiGroup.readEntry("AutoHideFullscreen", true);
  m_onboardingDismissed = uiGroup.readEntry("OnboardingDismissed", false);

  KConfigGroup scGroup = cfg->group(QStringLiteral("Shortcuts"));
  m_toggleWidgetShortcut = QKeySequence::fromString(scGroup.readEntry("ToggleWidget", QString()), QKeySequence::PortableText);
  m_pomodoroShortcut = QKeySequence::fromString(scGroup.readEntry("TogglePomodoro", QString()), QKeySequence::PortableText);

  KConfigGroup customGroup = cfg->group(QStringLiteral("Customization"));
  m_equippedCharacterId = customGroup.readEntry("Character", QStringLiteral("office_worker"));
  m_equippedOutfitId = customGroup.readEntry("Outfit", QStringLiteral("slate"));
  m_equippedDesktopId = customGroup.readEntry("Desktop", QStringLiteral("warm_oak"));
  m_deskSize = customGroup.readEntry("DeskSize", QStringLiteral("normal"));
  m_equippedMonitorId = customGroup.readEntry("Monitor", QStringLiteral("black"));
  m_equippedScreenAnimId = customGroup.readEntry("ScreenAnim", QStringLiteral("code"));
  m_equippedMascotId = customGroup.readEntry("Mascot", QStringLiteral("none"));
  m_equippedBackgroundId = customGroup.readEntry("Background", QStringLiteral("live_window"));
  m_equippedWallClockId = customGroup.readEntry("WallClock", QStringLiteral("classic_round"));
  m_equippedWallId = customGroup.readEntry("Wall", QStringLiteral("none"));
  m_equippedFloorId = customGroup.readEntry("Floor", QStringLiteral("none"));
  m_windowWeather = customGroup.readEntry("WindowWeather", QStringLiteral("auto"));
  m_equippedAccessories = customGroup.readEntry(
    "Accessories",
    QStringList{QStringLiteral("coffee_mug"), QStringLiteral("succulent"), QStringLiteral("mech_keyboard")}
  );
  m_customColorHex = customGroup.readEntry("CustomColorHex", QString());
  m_showCoffeeSteam = customGroup.readEntry("ShowCoffeeSteam", true);
  m_deskLampOn = customGroup.readEntry("DeskLampOn", true);
  m_previewAllUnlocks = customGroup.readEntry("PreviewAllUnlocks", false);
  m_dailyRandomize = customGroup.readEntry("DailyRandomize", false);
  m_notificationsEnabled = customGroup.readEntry("NotificationsEnabled", true);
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
  statsGroup.writeEntry("MascotPets", m_mascotPets);
  statsGroup.writeEntry("PomodoroCompleted", m_pomodoroCompleted);
  statsGroup.writeEntry("CurrentStreakDays", m_currentStreakDays);
  statsGroup.writeEntry("DailyGoal", m_dailyGoal);
  statsGroup.writeEntry("UnlockedAchievements", QStringList(m_unlockedAchievements.begin(), m_unlockedAchievements.end()));
  if (m_lastActiveDate.isValid()) {
    statsGroup.writeEntry("LastActiveDate", m_lastActiveDate.toString(Qt::ISODate));
  }
  syncConfig(cfg);
}

void GamificationEngine::loadHistoryJson() {
  QFile file(historyFilePath());
  if (!file.open(QIODevice::ReadOnly)) {
    if (m_todayKeystrokes > 0) {
      recordPeriodActivity(m_todayKeystrokes, m_todayXp > 0 ? m_todayXp : m_xp);
      saveHistoryJson();
    }
    return;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isObject()) return;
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
    ++m_historyRevision;
  }
}

void GamificationEngine::loadPresetsJson() {
  m_savedPresets.clear();
  QFile file(presetsFilePath());
  if (!file.open(QIODevice::ReadOnly)) return;
  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isArray()) return;
  const QJsonArray arr = doc.array();
  for (const QJsonValue& val : arr) {
    if (val.isObject()) {
      m_savedPresets.append(val.toObject().toVariantMap());
    }
  }
}

void GamificationEngine::savePresetsJson() {
  QJsonArray arr;
  for (const QVariant& v : m_savedPresets) {
    arr.append(QJsonObject::fromVariantMap(v.toMap()));
  }
  QFile file(presetsFilePath());
  if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
  }
  if (m_companionMode) {
    Q_EMIT externalConfigSaved();
  }
}

void GamificationEngine::saveWidgetPosition() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  if (m_companionMode) {
    cfg->reparseConfiguration();
  }
  KConfigGroup uiGroup = cfg->group(QStringLiteral("Overlay"));
  uiGroup.writeEntry("Visible", m_overlayVisible);
  uiGroup.writeEntry("MarginRight", m_marginRight);
  uiGroup.writeEntry("MarginBottom", m_marginBottom);
  uiGroup.writeEntry("WidgetScale", m_widgetScale);
  uiGroup.writeEntry("Locked", m_widgetLocked);
  uiGroup.writeEntry("Opacity", m_widgetOpacity);
  uiGroup.writeEntry("HideCardBackground", m_hideCardBackground);
  uiGroup.writeEntry("ShowKeystrokes", m_showKeystrokes);
  uiGroup.writeEntry("ShowStatus", m_showStatus);
  uiGroup.writeEntry("MascotRoaming", m_mascotRoaming);
  uiGroup.writeEntry("CounterColorHex", m_counterColorHex);
  uiGroup.writeEntry("StatusColorHex", m_statusColorHex);
  uiGroup.writeEntry("TargetScreen", m_targetScreenName);
  uiGroup.writeEntry("AutoHideFullscreen", m_autoHideFullscreen);
  uiGroup.writeEntry("OnboardingDismissed", m_onboardingDismissed);
  syncConfig(cfg);
  if (m_companionMode) {
    Q_EMIT externalConfigSaved();
  }
}

void GamificationEngine::persistCustomization() {
  auto cfg = KSharedConfig::openConfig(QStringLiteral("keytaprc"));
  if (m_companionMode) {
    cfg->reparseConfiguration();
  }
  KConfigGroup customGroup = cfg->group(QStringLiteral("Customization"));
  customGroup.writeEntry("Character", m_equippedCharacterId);
  customGroup.writeEntry("Outfit", m_equippedOutfitId);
  customGroup.writeEntry("Desktop", m_equippedDesktopId);
  customGroup.writeEntry("DeskSize", m_deskSize);
  customGroup.writeEntry("Monitor", m_equippedMonitorId);
  customGroup.writeEntry("ScreenAnim", m_equippedScreenAnimId);
  customGroup.writeEntry("Mascot", m_equippedMascotId);
  customGroup.writeEntry("Background", m_equippedBackgroundId);
  customGroup.writeEntry("WallClock", m_equippedWallClockId);
  customGroup.writeEntry("Wall", m_equippedWallId);
  customGroup.writeEntry("Floor", m_equippedFloorId);
  customGroup.writeEntry("WindowWeather", m_windowWeather);
  customGroup.writeEntry("Accessories", m_equippedAccessories);
  customGroup.writeEntry("CustomColorHex", m_customColorHex);
  customGroup.writeEntry("ShowCoffeeSteam", m_showCoffeeSteam);
  customGroup.writeEntry("DeskLampOn", m_deskLampOn);
  customGroup.writeEntry("PreviewAllUnlocks", m_previewAllUnlocks);
  customGroup.writeEntry("DailyRandomize", m_dailyRandomize);
  customGroup.writeEntry("NotificationsEnabled", m_notificationsEnabled);
  syncConfig(cfg);
  if (m_companionMode) {
    Q_EMIT externalConfigSaved();
  }
}
