#pragma once

#include <QDate>
#include <QKeySequence>
#include <QMap>
#include <QObject>
#include <QQmlEngine>
#include <QRectF>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class QNetworkAccessManager;

struct PeriodBucket {
  quint64 keys = 0;
  quint64 xp = 0;
};

class GamificationEngine : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(quint64 totalKeystrokes READ totalKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 todayKeystrokes READ todayKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 todayXp READ todayXp NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisHourKeystrokes READ thisHourKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisHourXp READ thisHourXp NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisWeekKeystrokes READ thisWeekKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisWeekXp READ thisWeekXp NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisMonthKeystrokes READ thisMonthKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisMonthXp READ thisMonthXp NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisYearKeystrokes READ thisYearKeystrokes NOTIFY statsChanged)
  Q_PROPERTY(quint64 thisYearXp READ thisYearXp NOTIFY statsChanged)
  Q_PROPERTY(double peakKpm READ peakKpm NOTIFY statsChanged)
  Q_PROPERTY(int bestCombo READ bestCombo NOTIFY statsChanged)

  Q_PROPERTY(double rollingKpm READ rollingKpm NOTIFY activityChanged)
  Q_PROPERTY(QString speedTier READ speedTier NOTIFY activityChanged)
  Q_PROPERTY(QString speedTierLabel READ speedTierLabel NOTIFY activityChanged)
  Q_PROPERTY(int speedTierRow READ speedTierRow NOTIFY activityChanged)
  Q_PROPERTY(double animationFps READ animationFps NOTIFY activityChanged)

  Q_PROPERTY(quint64 xp READ xp NOTIFY statsChanged)
  Q_PROPERTY(int level READ level NOTIFY statsChanged)
  Q_PROPERTY(QString rankTitle READ rankTitle NOTIFY statsChanged)
  Q_PROPERTY(double comboMultiplier READ comboMultiplier NOTIFY activityChanged)
  Q_PROPERTY(int currentStreakDays READ currentStreakDays NOTIFY statsChanged)
  Q_PROPERTY(int dailyGoal READ dailyGoal WRITE setDailyGoal NOTIFY configChanged)

  // Overlay & Desktop Ergonomics
  Q_PROPERTY(bool overlayVisible READ overlayVisible WRITE setOverlayVisible NOTIFY overlayChanged)
  Q_PROPERTY(int widgetMarginRight READ widgetMarginRight NOTIFY overlayChanged)
  Q_PROPERTY(int widgetMarginBottom READ widgetMarginBottom NOTIFY overlayChanged)
  Q_PROPERTY(int widgetScale READ widgetScale WRITE setWidgetScale NOTIFY overlayChanged)
  Q_PROPERTY(bool widgetLocked READ widgetLocked WRITE setWidgetLocked NOTIFY overlayChanged)
  Q_PROPERTY(double widgetOpacity READ widgetOpacity WRITE setWidgetOpacity NOTIFY overlayChanged)
  Q_PROPERTY(bool hideCardBackground READ hideCardBackground WRITE setHideCardBackground NOTIFY overlayChanged)
  Q_PROPERTY(bool showKeystrokes READ showKeystrokes WRITE setShowKeystrokes NOTIFY overlayChanged)
  Q_PROPERTY(bool showStatus READ showStatus WRITE setShowStatus NOTIFY overlayChanged)
  Q_PROPERTY(bool mascotRoaming READ mascotRoaming WRITE setMascotRoaming NOTIFY overlayChanged)
  Q_PROPERTY(QString counterColorHex READ counterColorHex WRITE setCounterColorHex NOTIFY overlayChanged)
  Q_PROPERTY(QString statusColorHex READ statusColorHex WRITE setStatusColorHex NOTIFY overlayChanged)
  Q_PROPERTY(QString targetScreenName READ targetScreenName WRITE setTargetScreenName NOTIFY overlayChanged)
  Q_PROPERTY(QStringList availableScreens READ availableScreens NOTIFY overlayChanged)
  Q_PROPERTY(bool autoHideFullscreen READ autoHideFullscreen WRITE setAutoHideFullscreen NOTIFY overlayChanged)
  Q_PROPERTY(bool fullscreenSuppressed READ fullscreenSuppressed NOTIFY overlayChanged)
  Q_PROPERTY(bool dndPaused READ dndPaused WRITE setDndPaused NOTIFY overlayChanged)
  Q_PROPERTY(bool effectiveOverlayVisible READ effectiveOverlayVisible NOTIFY overlayChanged)
  Q_PROPERTY(bool onboardingDismissed READ onboardingDismissed NOTIFY overlayChanged)
  Q_PROPERTY(int monitoredKeyboards READ monitoredKeyboards NOTIFY inputStatusChanged)
  Q_PROPERTY(bool inputPermissionDenied READ inputPermissionDenied NOTIFY inputStatusChanged)
  Q_PROPERTY(bool autostartEnabled READ autostartEnabled WRITE setAutostartEnabled NOTIFY configChanged)
  Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY configChanged)
  Q_PROPERTY(QKeySequence toggleWidgetShortcut READ toggleWidgetShortcut WRITE setToggleWidgetShortcut NOTIFY shortcutsChanged)
  Q_PROPERTY(QKeySequence pomodoroShortcut READ pomodoroShortcut WRITE setPomodoroShortcut NOTIFY shortcutsChanged)

  // On-demand Update Checker
  Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
  Q_PROPERTY(bool updateChecking READ updateChecking NOTIFY updateStatusChanged)
  Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY updateStatusChanged)
  Q_PROPERTY(QString latestReleaseVersion READ latestReleaseVersion NOTIFY updateStatusChanged)
  Q_PROPERTY(QString latestReleaseUrl READ latestReleaseUrl NOTIFY updateStatusChanged)
  Q_PROPERTY(QString updateMessage READ updateMessage NOTIFY updateStatusChanged)
  Q_PROPERTY(QString updateMessageType READ updateMessageType NOTIFY updateStatusChanged)
  Q_PROPERTY(bool updateMessageVisible READ updateMessageVisible NOTIFY updateStatusChanged)

  // Living reactions & celebrations
  Q_PROPERTY(bool mascotHappy READ mascotHappy NOTIFY reactionChanged)
  Q_PROPERTY(bool propSparkleActive READ propSparkleActive NOTIFY reactionChanged)
  Q_PROPERTY(QRectF propSparkleRect READ propSparkleRect NOTIFY reactionChanged)
  Q_PROPERTY(bool steamBoostActive READ steamBoostActive NOTIFY reactionChanged)
  Q_PROPERTY(bool celebrating READ celebrating NOTIFY reactionChanged)
  Q_PROPERTY(QString celebrationMessage READ celebrationMessage NOTIFY reactionChanged)

  // Pomodoro Focus Timer
  Q_PROPERTY(bool pomodoroRunning READ pomodoroRunning NOTIFY pomodoroChanged)
  Q_PROPERTY(bool pomodoroOnBreak READ pomodoroOnBreak NOTIFY pomodoroChanged)
  Q_PROPERTY(QString pomodoroTimeText READ pomodoroTimeText NOTIFY pomodoroChanged)
  Q_PROPERTY(int pomodoroCompleted READ pomodoroCompleted NOTIFY pomodoroChanged)

  // Native customization state
  Q_PROPERTY(QString equippedCharacterId READ equippedCharacterId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedOutfitId READ equippedOutfitId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedDesktopId READ equippedDesktopId NOTIFY customizationChanged)
  Q_PROPERTY(QString deskSize READ deskSize WRITE setDeskSize NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedMonitorId READ equippedMonitorId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedScreenAnimId READ equippedScreenAnimId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedMascotId READ equippedMascotId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedBackgroundId READ equippedBackgroundId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedWallClockId READ equippedWallClockId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedWallId READ equippedWallId NOTIFY customizationChanged)
  Q_PROPERTY(QString equippedFloorId READ equippedFloorId NOTIFY customizationChanged)
  Q_PROPERTY(QString windowWeather READ windowWeather WRITE setWindowWeather NOTIFY customizationChanged)
  Q_PROPERTY(QStringList equippedAccessories READ equippedAccessories NOTIFY customizationChanged)
  Q_PROPERTY(QString customColorHex READ customColorHex NOTIFY customizationChanged)
  Q_PROPERTY(bool showCoffeeSteam READ showCoffeeSteam WRITE setShowCoffeeSteam NOTIFY customizationChanged)
  Q_PROPERTY(bool deskLampOn READ deskLampOn WRITE setDeskLampOn NOTIFY customizationChanged)
  Q_PROPERTY(bool previewAllUnlocks READ previewAllUnlocks WRITE setPreviewAllUnlocks NOTIFY customizationChanged)
  Q_PROPERTY(bool dailyRandomize READ dailyRandomize WRITE setDailyRandomize NOTIFY customizationChanged)
  Q_PROPERTY(int spriteRevision READ spriteRevision NOTIFY spriteRevisionChanged)
  Q_PROPERTY(QRectF mugRect READ mugRect NOTIFY spriteRevisionChanged)
  Q_PROPERTY(bool mascotOnDesktop READ mascotOnDesktop NOTIFY customizationChanged)
  Q_PROPERTY(bool mascotCanRoam READ mascotCanRoam NOTIFY customizationChanged)
  Q_PROPERTY(QRectF mascotRect READ mascotRect NOTIFY spriteRevisionChanged)

  Q_PROPERTY(QVariantList charactersModel READ charactersModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList outfitsModel READ outfitsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList desktopsModel READ desktopsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList monitorsModel READ monitorsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList screenAnimsModel READ screenAnimsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList mascotsModel READ mascotsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList backgroundsModel READ backgroundsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList wallClocksModel READ wallClocksModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList wallsModel READ wallsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList floorsModel READ floorsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList everydayAccessoriesModel READ everydayAccessoriesModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList holidayAccessoriesModel READ holidayAccessoriesModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList holidayOutfitsModel READ holidayOutfitsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList colorSwatchesModel READ colorSwatchesModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList packsModel READ packsModel NOTIFY customizationChanged)
  Q_PROPERTY(QVariantList savedPresetsModel READ savedPresetsModel NOTIFY presetsChanged)
  Q_PROPERTY(QVariantList achievementsModel READ achievementsModel NOTIFY statsChanged)
  Q_PROPERTY(int unlockedAchievementsCount READ unlockedAchievementsCount NOTIFY statsChanged)

  // Statistics period models + heatmap
  Q_PROPERTY(QVariantList hourlyStatsModel READ hourlyStatsModel NOTIFY statsChanged)
  Q_PROPERTY(QVariantList dailyStatsModel READ dailyStatsModel NOTIFY statsChanged)
  Q_PROPERTY(QVariantList weeklyStatsModel READ weeklyStatsModel NOTIFY statsChanged)
  Q_PROPERTY(QVariantList monthlyStatsModel READ monthlyStatsModel NOTIFY statsChanged)
  Q_PROPERTY(QVariantList yearlyStatsModel READ yearlyStatsModel NOTIFY statsChanged)
  Q_PROPERTY(QVariantList heatmapModel READ heatmapModel NOTIFY statsChanged)

public:
  enum class IdleStage {
    None = 0,
    LookingAround = 1,
    Stretching = 2,
    Snoozing = 3,
  };

  static constexpr double kSteadyKpm = 10.0;
  static constexpr double kFlowKpm = 150.0;
  static constexpr double kOverdriveKpm = 280.0;
  static constexpr int kComboDecayMs = 2600;
  static constexpr int kDefaultDailyGoal = 5000;
  static constexpr qint64 kLookAroundSecs = 120;
  static constexpr qint64 kStretchSecs = 300;
  static constexpr qint64 kSnoozeSecs = 600;
  static constexpr int kPomodoroWorkSecs = 25 * 60;
  static constexpr int kPomodoroBreakSecs = 5 * 60;

  explicit GamificationEngine(QObject* parent = nullptr);
  ~GamificationEngine() override;

  void setCompanionMode(bool enabled);
  void reloadConfigFromDisk();
  QVariantMap liveStateSnapshot() const;
  void applyRemoteLiveState(const QVariantMap& state);

  quint64 totalKeystrokes() const noexcept { return m_totalKeystrokes; }
  quint64 todayKeystrokes() const noexcept { return m_todayKeystrokes; }
  quint64 todayXp() const noexcept { return m_todayXp; }
  quint64 thisHourKeystrokes() const;
  quint64 thisHourXp() const;
  quint64 thisWeekKeystrokes() const;
  quint64 thisWeekXp() const;
  quint64 thisMonthKeystrokes() const;
  quint64 thisMonthXp() const;
  quint64 thisYearKeystrokes() const;
  quint64 thisYearXp() const;
  double peakKpm() const noexcept { return m_peakKpm; }
  int bestCombo() const noexcept { return m_bestCombo; }

  double rollingKpm() const noexcept { return m_rollingKpm; }
  QString speedTier() const;
  QString speedTierLabel() const;
  int speedTierRow() const noexcept;
  double animationFps() const noexcept;

  quint64 xp() const noexcept { return m_xp; }
  int level() const noexcept;
  QString rankTitle() const;
  double comboMultiplier() const noexcept;
  int currentStreakDays() const noexcept { return m_currentStreakDays; }
  int dailyGoal() const noexcept { return m_dailyGoal; }
  void setDailyGoal(int goal);

  bool overlayVisible() const noexcept { return m_overlayVisible; }
  void setOverlayVisible(bool visible);
  QKeySequence toggleWidgetShortcut() const noexcept { return m_toggleWidgetShortcut; }
  void setToggleWidgetShortcut(const QKeySequence& seq);
  QKeySequence pomodoroShortcut() const noexcept { return m_pomodoroShortcut; }
  void setPomodoroShortcut(const QKeySequence& seq);
  int widgetMarginRight() const noexcept { return m_marginRight; }
  int widgetMarginBottom() const noexcept { return m_marginBottom; }
  int widgetScale() const noexcept { return m_widgetScale; }
  void setWidgetScale(int scale);
  bool widgetLocked() const noexcept { return m_widgetLocked; }
  void setWidgetLocked(bool locked);
  double widgetOpacity() const noexcept { return m_widgetOpacity; }
  void setWidgetOpacity(double opacity);
  bool hideCardBackground() const noexcept { return m_hideCardBackground; }
  void setHideCardBackground(bool hide);
  bool showKeystrokes() const noexcept { return m_showKeystrokes; }
  void setShowKeystrokes(bool show);
  bool showStatus() const noexcept { return m_showStatus; }
  void setShowStatus(bool show);
  bool mascotRoaming() const noexcept { return m_mascotRoaming; }
  void setMascotRoaming(bool roaming);
  QString counterColorHex() const { return m_counterColorHex; }
  void setCounterColorHex(const QString& hex);
  QString statusColorHex() const { return m_statusColorHex; }
  void setStatusColorHex(const QString& hex);
  QString targetScreenName() const { return m_targetScreenName; }
  void setTargetScreenName(const QString& screenName);
  QStringList availableScreens() const;
  bool autoHideFullscreen() const noexcept { return m_autoHideFullscreen; }
  void setAutoHideFullscreen(bool enabled);
  bool fullscreenSuppressed() const noexcept { return m_fullscreenSuppressed; }
  bool dndPaused() const noexcept { return m_dndPaused; }
  void setDndPaused(bool paused);
  bool effectiveOverlayVisible() const noexcept {
    return m_overlayVisible && !m_dndPaused && !(m_autoHideFullscreen && m_fullscreenSuppressed);
  }
  bool onboardingDismissed() const noexcept { return m_onboardingDismissed; }
  int monitoredKeyboards() const noexcept { return m_monitoredKeyboards; }
  bool inputPermissionDenied() const noexcept { return m_inputPermissionDenied; }
  bool autostartEnabled() const;
  void setAutostartEnabled(bool enabled);
  bool notificationsEnabled() const noexcept { return m_notificationsEnabled; }
  void setNotificationsEnabled(bool enabled);

  QString appVersion() const;
  bool updateChecking() const noexcept { return m_updateChecking; }
  bool updateAvailable() const noexcept { return m_updateAvailable; }
  QString latestReleaseVersion() const { return m_latestReleaseVersion; }
  QString latestReleaseUrl() const { return m_latestReleaseUrl; }
  QString updateMessage() const { return m_updateMessage; }
  QString updateMessageType() const { return m_updateMessageType; }
  bool updateMessageVisible() const noexcept { return m_updateMessageVisible; }
  void applyUpdateCheckPayload(const QByteArray& payload, const QString& errorMessage = QString());

  bool mascotHappy() const noexcept { return m_mascotHappy; }
  bool propSparkleActive() const noexcept { return m_propSparkleActive; }
  QRectF propSparkleRect() const noexcept { return m_propSparkleRect; }
  bool steamBoostActive() const noexcept { return m_steamBoostActive; }
  bool celebrating() const noexcept { return m_celebrating; }
  QString celebrationMessage() const { return m_celebrationMessage; }

  bool pomodoroRunning() const noexcept { return m_pomodoroRunning; }
  bool pomodoroOnBreak() const noexcept { return m_pomodoroOnBreak; }
  QString pomodoroTimeText() const;
  int pomodoroCompleted() const noexcept { return m_pomodoroCompleted; }

  QString equippedCharacterId() const { return m_equippedCharacterId; }
  QString equippedOutfitId() const { return m_equippedOutfitId; }
  QString equippedDesktopId() const { return m_equippedDesktopId; }
  QString deskSize() const { return m_deskSize; }
  void setDeskSize(const QString& size);
  QString equippedMonitorId() const { return m_equippedMonitorId; }
  QString equippedScreenAnimId() const { return m_equippedScreenAnimId; }
  QString equippedMascotId() const { return m_equippedMascotId; }
  QString equippedBackgroundId() const { return m_equippedBackgroundId; }
  QString equippedWallClockId() const { return m_equippedWallClockId; }
  QString equippedWallId() const { return m_equippedWallId; }
  QString equippedFloorId() const { return m_equippedFloorId; }
  QString windowWeather() const { return m_windowWeather; }
  void setWindowWeather(const QString& weather);
  QStringList equippedAccessories() const { return m_equippedAccessories; }
  QString customColorHex() const { return m_customColorHex; }
  bool showCoffeeSteam() const noexcept { return m_showCoffeeSteam; }
  void setShowCoffeeSteam(bool enabled);
  bool deskLampOn() const noexcept { return m_deskLampOn; }
  void setDeskLampOn(bool on);
  bool previewAllUnlocks() const noexcept { return m_previewAllUnlocks; }
  void setPreviewAllUnlocks(bool enabled);
  bool dailyRandomize() const noexcept { return m_dailyRandomize; }
  void setDailyRandomize(bool enabled);
  int spriteRevision() const noexcept { return m_spriteRevision; }
  QRectF mugRect() const;
  bool mascotOnDesktop() const;
  bool mascotCanRoam() const;
  QRectF mascotRect() const;

  QVariantList charactersModel() const;
  QVariantList outfitsModel() const;
  QVariantList holidayOutfitsModel() const;
  QVariantList desktopsModel() const;
  QVariantList monitorsModel() const;
  QVariantList screenAnimsModel() const;
  QVariantList mascotsModel() const;
  QVariantList backgroundsModel() const;
  QVariantList wallClocksModel() const;
  QVariantList wallsModel() const;
  QVariantList floorsModel() const;
  QVariantList everydayAccessoriesModel() const;
  QVariantList holidayAccessoriesModel() const;
  QVariantList colorSwatchesModel() const;
  QVariantList packsModel() const;
  QVariantList savedPresetsModel() const;
  QVariantList achievementsModel() const;
  int unlockedAchievementsCount() const { return m_unlockedAchievements.size(); }

  QVariantList hourlyStatsModel() const;
  QVariantList dailyStatsModel() const;
  QVariantList weeklyStatsModel() const;
  QVariantList monthlyStatsModel() const;
  QVariantList yearlyStatsModel() const;
  QVariantList heatmapModel() const;

  Q_INVOKABLE void setWidgetMargins(int rightPx, int bottomPx);
  Q_INVOKABLE void saveWidgetPosition();
  Q_INVOKABLE void snapToCorner(const QString& corner, int screenW, int screenH, int winW, int winH);
  Q_INVOKABLE void resetWidgetPosition();
  Q_INVOKABLE void dismissOnboarding();
  Q_INVOKABLE void requestRescanKeyboards() { Q_EMIT rescanKeyboardsRequested(); }
  Q_INVOKABLE void requestShowCompanion() { Q_EMIT companionRequested(); }
  Q_INVOKABLE void petMascot();
  Q_INVOKABLE void interactDeskProp(const QString& zone);
  Q_INVOKABLE QString hitTestScene(double gx, double gy) const;
  Q_INVOKABLE void togglePomodoro();
  Q_INVOKABLE void resetPomodoro();
  Q_INVOKABLE void toggleOverlay();
  Q_INVOKABLE void checkForUpdates();
  Q_INVOKABLE void dismissUpdateMessage();
  Q_INVOKABLE QString exportStatsCsv() const;
  Q_INVOKABLE QString exportStatsJson() const;

  Q_INVOKABLE void selectCharacter(const QString& id);
  Q_INVOKABLE void selectOutfit(const QString& id);
  Q_INVOKABLE void selectDesktop(const QString& id);
  Q_INVOKABLE void selectMonitor(const QString& id);
  Q_INVOKABLE void selectScreenAnim(const QString& id);
  Q_INVOKABLE void selectMascot(const QString& id);
  Q_INVOKABLE void selectBackground(const QString& id);
  Q_INVOKABLE void selectWallClock(const QString& id);
  Q_INVOKABLE void selectWall(const QString& id);
  Q_INVOKABLE void selectFloor(const QString& id);
  Q_INVOKABLE void toggleAccessory(const QString& id);
  Q_INVOKABLE void selectColor(const QString& hex);
  Q_INVOKABLE void equipPack(const QString& packId);
  Q_INVOKABLE void saveCurrentPreset(const QString& name);
  Q_INVOKABLE void loadPreset(const QString& id);
  Q_INVOKABLE void deletePreset(const QString& id);
  Q_INVOKABLE void randomizeSelection();
  void refreshClockIfNeeded(const QTime& now);

public Q_SLOTS:
  void onKeyPulseBatch(quint32 deltaCount, double rollingKpm);
  void setInputStatus(int keyboardCount, bool permissionDenied);

Q_SIGNALS:
  void statsChanged();
  void activityChanged();
  void configChanged();
  void overlayChanged();
  void companionRequested();
  void inputStatusChanged();
  void rescanKeyboardsRequested();
  void customizationChanged();
  void spriteRevisionChanged();
  void reactionChanged();
  void pomodoroChanged();
  void presetsChanged();
  void shortcutsChanged();
  void updateStatusChanged();
  void externalConfigSaved();
  void pomodoroActionRequested(const QString& action);

private:
  void loadFromKConfig();
  void persistStats();
  void persistCustomization();
  void loadHistoryJson();
  void saveHistoryJson();
  void loadPresetsJson();
  void savePresetsJson();
  void checkDailyRollover();
  void recordPeriodActivity(quint64 deltaKeys, quint64 deltaXp);
  void evaluateAchievements();
  void triggerCelebration(const QString& message, const QString& notifyBody = QString());
  void sendDesktopNotification(const QString& summary, const QString& body);
  void tickPomodoro();
  void pollFullscreenInhibit();
  void bumpSpriteRevision();
  void updateInactivityState();
  int countUnlockedItems() const;
  bool isItemUnlocked(quint64 minKeys, int holidayMonth1 = 0, int holidayMonth2 = 0) const;

  quint64 m_totalKeystrokes = 0;
  quint64 m_todayKeystrokes = 0;
  quint64 m_todayXp = 0;
  quint64 m_xp = 0;
  double m_peakKpm = 0.0;
  int m_bestCombo = 0;
  int m_mascotPets = 0;
  int m_pomodoroCompleted = 0;
  double m_rollingKpm = 0.0;
  int m_comboCount = 0;
  int m_currentStreakDays = 0;
  int m_dailyGoal = kDefaultDailyGoal;
  bool m_goalCelebratedToday = false;
  int m_lastLevel = 1;
  QDate m_lastActiveDate;
  int m_lastRenderedHour = -1;
  int m_lastClockKey = -1;
  QSet<QString> m_unlockedAchievements;

  QMap<QString, PeriodBucket> m_hourlyHistory;
  QMap<QString, PeriodBucket> m_dailyHistory;
  QMap<QString, PeriodBucket> m_weeklyHistory;
  QMap<QString, PeriodBucket> m_monthlyHistory;
  QMap<QString, PeriodBucket> m_yearlyHistory;
  QVariantList m_savedPresets;
  bool m_historyDirty = false;
  int m_historyRevision = 0;
  bool m_companionMode = false;
  QTimer m_historyFlushTimer;

  bool m_overlayVisible = true;
  QKeySequence m_toggleWidgetShortcut;
  QKeySequence m_pomodoroShortcut;
  int m_marginRight = 28;
  int m_marginBottom = 56;
  int m_widgetScale = 1;
  bool m_widgetLocked = false;
  double m_widgetOpacity = 0.90;
  bool m_hideCardBackground = false;
  bool m_showKeystrokes = true;
  bool m_showStatus = true;
  bool m_mascotRoaming = false;
  QString m_counterColorHex;
  QString m_statusColorHex;
  QString m_targetScreenName;
  bool m_autoHideFullscreen = true;
  bool m_fullscreenSuppressed = false;
  bool m_dndPaused = false;
  bool m_onboardingDismissed = false;
  int m_monitoredKeyboards = 0;
  bool m_inputPermissionDenied = false;
  bool m_notificationsEnabled = true;

  QNetworkAccessManager* m_networkManager = nullptr;
  bool m_updateChecking = false;
  bool m_updateAvailable = false;
  QString m_latestReleaseVersion;
  QString m_latestReleaseUrl;
  QString m_updateMessage;
  QString m_updateMessageType = QStringLiteral("info");
  bool m_updateMessageVisible = false;
  QTimer m_updateMessageTimer;

  bool m_mascotHappy = false;
  QTimer m_mascotReactionTimer;
  bool m_propSparkleActive = false;
  QRectF m_propSparkleRect;
  bool m_steamBoostActive = false;
  QTimer m_propReactionTimer;
  QTimer m_fullscreenPollTimer;
  bool m_celebrating = false;
  QString m_celebrationMessage;
  QTimer m_celebrationTimer;

  bool m_pomodoroRunning = false;
  bool m_pomodoroOnBreak = false;
  int m_pomodoroRemainingSecs = kPomodoroWorkSecs;

  QTimer m_comboDecayTimer;
  QTimer m_inactivityTimer;
  QTimer m_wakeTransitionTimer;
  qint64 m_lastKeystrokeMs = 0;
  IdleStage m_idleStage = IdleStage::None;
  IdleStage m_wakingFromStage = IdleStage::None;
  bool m_isWakingUp = false;

  QString m_equippedCharacterId = QStringLiteral("office_worker");
  QString m_equippedOutfitId = QStringLiteral("slate");
  QString m_equippedDesktopId = QStringLiteral("warm_oak");
  QString m_deskSize = QStringLiteral("normal");
  QString m_equippedMonitorId = QStringLiteral("black");
  QString m_equippedScreenAnimId = QStringLiteral("code");
  QString m_equippedMascotId = QStringLiteral("none");
  QString m_equippedBackgroundId = QStringLiteral("live_window");
  QString m_equippedWallClockId = QStringLiteral("classic_round");
  QString m_equippedWallId = QStringLiteral("none");
  QString m_equippedFloorId = QStringLiteral("none");
  QString m_windowWeather = QStringLiteral("auto");
  QStringList m_equippedAccessories = {
    QStringLiteral("coffee_mug"),
    QStringLiteral("succulent"),
    QStringLiteral("mech_keyboard"),
  };
  QString m_customColorHex;
  bool m_showCoffeeSteam = true;
  bool m_deskLampOn = true;
  bool m_previewAllUnlocks = false;
  bool m_dailyRandomize = false;
  int m_spriteRevision = 1;
  int m_lastUnlockedCount = 0;
};
