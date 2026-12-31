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
