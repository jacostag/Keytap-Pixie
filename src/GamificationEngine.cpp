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
#include <QDBusConnectionInterface>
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
  QDBusConnection bus = QDBusConnection::sessionBus();
  if (!bus.isConnected() || !bus.interface()
      || !bus.interface()->isServiceRegistered(QStringLiteral("org.freedesktop.Notifications"))) {
    return;
  }
  QDBusInterface notify(
    QStringLiteral("org.freedesktop.Notifications"),
    QStringLiteral("/org/freedesktop/Notifications"),
    QStringLiteral("org.freedesktop.Notifications"),
    bus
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
  if (!bus.isConnected() || !bus.interface()
      || !bus.interface()->isServiceRegistered(QStringLiteral("org.freedesktop.PowerManagement.Inhibit"))) {
    return;
  }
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

