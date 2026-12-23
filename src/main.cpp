// SPDX-License-Identifier: GPL-3.0-or-later
#include "GamificationEngine.hpp"
#include "GlobalShortcuts.hpp"
#include "IpcControl.hpp"
#include "KeyPulseMonitor.hpp"
#include "SpriteSheetProvider.hpp"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <LayerShellQt/Window>
#include <QAction>
#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QGuiApplication>
#include <QIcon>
#include <QMargins>
#include <QMenu>
#include <QPalette>
#include <QPointer>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QRegion>
#include <QSGRendererInterface>
#include <QScreen>
#include <QStyleHints>
#include <QTextStream>
#include <QTimer>

class KeytapDBusBridge : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.kde.keytap.UI")

public:
  explicit KeytapDBusBridge(GamificationEngine* engine, QObject* parent = nullptr)
    : QObject(parent), m_engine(engine) {}

public Q_SLOTS:
  Q_SCRIPTABLE qulonglong todayKeystrokes() const { return m_engine ? m_engine->todayKeystrokes() : 0; }
  Q_SCRIPTABLE double rollingKpm() const { return m_engine ? m_engine->rollingKpm() : 0.0; }
  Q_SCRIPTABLE QString speedTierLabel() const { return m_engine ? m_engine->speedTierLabel() : QStringLiteral("Idle"); }
  Q_SCRIPTABLE bool overlayVisible() const { return m_engine ? m_engine->effectiveOverlayVisible() : false; }
  Q_SCRIPTABLE void setOverlayVisible(bool visible) {
    if (m_engine) m_engine->setOverlayVisible(visible);
  }
  Q_SCRIPTABLE void toggleOverlay() {
    if (m_engine) m_engine->toggleOverlay();
  }
  Q_SCRIPTABLE bool dndPaused() const { return m_engine ? m_engine->dndPaused() : false; }
  Q_SCRIPTABLE void setDndPaused(bool paused) {
    if (m_engine) m_engine->setDndPaused(paused);
  }
  Q_SCRIPTABLE void toggleDnd() {
    if (m_engine) m_engine->setDndPaused(!m_engine->dndPaused());
  }
  Q_SCRIPTABLE void showCompanion() {
    if (m_engine) m_engine->requestShowCompanion();
  }
  Q_SCRIPTABLE void reloadConfig() {
    if (m_engine) m_engine->reloadConfigFromDisk();
  }
  Q_SCRIPTABLE QVariantMap liveState() const {
    return m_engine ? m_engine->liveStateSnapshot() : QVariantMap();
  }
  Q_SCRIPTABLE void togglePomodoro() {
    if (m_engine) m_engine->togglePomodoro();
  }
  Q_SCRIPTABLE void resetPomodoro() {
    if (m_engine) m_engine->resetPomodoro();
  }
  Q_SCRIPTABLE QString pomodoroStatus() const {
    return m_engine ? keytap::formatPomodoroStatus(*m_engine) : QStringLiteral("paused 25:00");
  }
  Q_SCRIPTABLE void rescanKeyboards() {
    if (m_engine) m_engine->requestRescanKeyboards();
  }
  Q_SCRIPTABLE void quit() {
    auto sessionBus = QDBusConnection::sessionBus();
    if (sessionBus.isConnected()) {
      QDBusInterface companion(
        QStringLiteral("org.kde.keytap.Companion"),
        QStringLiteral("/Companion"),
        QStringLiteral("org.kde.keytap.Companion"),
        sessionBus
      );
      if (companion.isValid()) {
        companion.call(QStringLiteral("closeWindow"));
      }
    }
    QCoreApplication::quit();
  }

private:
  GamificationEngine* m_engine = nullptr;
};

class CompanionWindowBridge : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.kde.keytap.Companion")

public:
  explicit CompanionWindowBridge(QQuickWindow* window, QObject* parent = nullptr)
    : QObject(parent), m_window(window) {}

public Q_SLOTS:
  Q_SCRIPTABLE void raiseWindow() {
    if (!m_window) return;
    m_window->show();
    m_window->raise();
    m_window->requestActivate();
  }
  Q_SCRIPTABLE void closeWindow() {
    if (m_window) {
      m_window->close();
    }
    QCoreApplication::quit();
  }

private:
  QPointer<QQuickWindow> m_window;
};

static int runCompanionProcess(QApplication& app) {
  auto sessionBus = QDBusConnection::sessionBus();
  if (sessionBus.isConnected()) {
    if (!sessionBus.registerService(QStringLiteral("org.kde.keytap.Companion"))) {
      QDBusInterface existing(
        QStringLiteral("org.kde.keytap.Companion"),
        QStringLiteral("/Companion"),
        QStringLiteral("org.kde.keytap.Companion"),
        sessionBus
      );
      if (existing.isValid()) {
        existing.call(QStringLiteral("raiseWindow"));
      }
      return 0;
    }
  }

  app.setQuitOnLastWindowClosed(true);

  GamificationEngine engine;
  engine.setCompanionMode(true);

  QQmlApplicationEngine qmlEngine;
  auto* spriteProvider = new SpriteSheetProvider(&engine);
  qmlEngine.addImageProvider(QStringLiteral("keytap"), spriteProvider);
  KLocalization::setupLocalizedContext(&qmlEngine);
  qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

  qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
  if (qmlEngine.rootObjects().isEmpty()) {
    return 1;
  }

  auto* companionWindow = qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constFirst());
  if (!companionWindow) {
    return 1;
  }

  auto* windowBridge = new CompanionWindowBridge(companionWindow, &app);
  if (sessionBus.isConnected()) {
    sessionBus.registerObject(
      QStringLiteral("/Companion"), windowBridge, QDBusConnection::ExportScriptableSlots
    );
  }

  auto callResident = [sessionBus](const QString& method) {
    if (!sessionBus.isConnected()) return;
    QDBusInterface resident(
      QStringLiteral("org.kde.keytap.UI"),
      QStringLiteral("/UI"),
      QStringLiteral("org.kde.keytap.UI"),
      sessionBus
    );
    if (resident.isValid()) {
      resident.asyncCall(method);
    }
  };

  QObject::connect(&engine, &GamificationEngine::externalConfigSaved, &app, [callResident]() {
    callResident(QStringLiteral("reloadConfig"));
  });
  QObject::connect(&engine, &GamificationEngine::pomodoroActionRequested, &app, [callResident](const QString& action) {
    callResident(action == QLatin1String("reset") ? QStringLiteral("resetPomodoro") : QStringLiteral("togglePomodoro"));
  });
  QObject::connect(&engine, &GamificationEngine::rescanKeyboardsRequested, &app, [callResident]() {
    callResident(QStringLiteral("rescanKeyboards"));
  });

  auto pullLiveState = [sessionBus, &engine]() {
    if (!sessionBus.isConnected()) return;
    QDBusInterface resident(
      QStringLiteral("org.kde.keytap.UI"),
      QStringLiteral("/UI"),
      QStringLiteral("org.kde.keytap.UI"),
      sessionBus
    );
    if (!resident.isValid()) return;
    QDBusReply<QVariantMap> reply = resident.call(QStringLiteral("liveState"));
    if (reply.isValid()) {
      engine.applyRemoteLiveState(reply.value());
    }
  };
  pullLiveState();

  QTimer syncTimer;
  syncTimer.setInterval(1000);
  syncTimer.setTimerType(Qt::CoarseTimer);
  QObject::connect(&syncTimer, &QTimer::timeout, &app, pullLiveState);
  syncTimer.start();

  companionWindow->show();
  companionWindow->raise();
  companionWindow->requestActivate();

  return app.exec();
}

int main(int argc, char* argv[]) {
  Q_INIT_RESOURCE(icons);

  bool companionMode = false;
  for (int i = 1; i < argc; ++i) {
    const QString arg = QString::fromLatin1(argv[i]);
    if (arg == QLatin1String("--companion")) {
      companionMode = true;
    }
  }

  const bool cliOnlyMode = keytap::shouldUseCoreAppForCli(argc, argv);

  // Use Qt Quick Software renderer for the tiny resident 2D pixel-art overlay by default
  // to avoid loading Mesa/OpenGL/Vulkan drivers (~40-70 MB private RAM saved).
  // Short-lived --companion windows keep standard GPU rendering; env vars override both.
  if (!cliOnlyMode
      && !companionMode
      && !qEnvironmentVariableIsSet("QT_QUICK_BACKEND")
      && !qEnvironmentVariableIsSet("QSG_RHI_BACKEND")) {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
  }

  auto configureCliParser = [](QCommandLineParser& parser) {
    parser.setApplicationDescription(QStringLiteral("Privacy-first gamified keystroke companion for KDE Plasma 6 and Wayland."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions({
      {QStringLiteral("companion"), QStringLiteral("Open the Companion / Settings window.")},
      {QStringLiteral("show"), QStringLiteral("Show the floating overlay.")},
      {QStringLiteral("hide"), QStringLiteral("Hide the floating overlay.")},
      {QStringLiteral("toggle"), QStringLiteral("Toggle the floating overlay.")},
      {QStringLiteral("dnd"), QStringLiteral("Set or toggle Do Not Disturb pause (on|off|toggle)."), QStringLiteral("mode")},
      {QStringLiteral("pomodoro"), QStringLiteral("Control or query the Pomodoro timer (toggle|reset|status)."), QStringLiteral("action")},
      {QStringLiteral("quit"), QStringLiteral("Quit the running Keytap instance.")},
    });
  };

  if (cliOnlyMode) {
    QCoreApplication cliApp(argc, argv);
    cliApp.setApplicationName(QStringLiteral("keytap"));
#ifdef KEYTAP_VERSION
    cliApp.setApplicationVersion(QStringLiteral(KEYTAP_VERSION));
#endif
    QCommandLineParser parser;
    configureCliParser(parser);
    parser.process(cliApp);

    keytap::IpcRequest ipcReq;
    QString ipcParseError;
    if (!keytap::parseIpcRequest(parser, ipcReq, ipcParseError)) {
      QTextStream err(stderr);
      err << "keytap-ui: " << ipcParseError << '\n';
      return 2;
    }
    if (ipcReq.hasAny()) {
      QTextStream out(stdout);
      QTextStream err(stderr);
      return keytap::executeIpcRequest(ipcReq, QStringLiteral("org.kde.keytap.UI"), out, err);
    }
    return 0;
  }

  QApplication app(argc, argv);
  KLocalizedString::setApplicationDomain(QByteArrayLiteral("keytap"));
  app.setApplicationName(QStringLiteral("keytap"));
#ifdef KEYTAP_VERSION
  app.setApplicationVersion(QStringLiteral(KEYTAP_VERSION));
#endif
  app.setDesktopFileName(QStringLiteral("org.kde.keytap"));
  app.setWindowIcon(QIcon(QStringLiteral(":/icons/org.kde.keytap.svg")));

  QCommandLineParser parser;
  configureCliParser(parser);
  parser.process(app);

  if (companionMode) {
    return runCompanionProcess(app);
  }

  app.setQuitOnLastWindowClosed(false);

  // Single-instance guard via session D-Bus: if Keytap is already running, open Companion and exit
  auto sessionBus = QDBusConnection::sessionBus();
  if (sessionBus.isConnected()) {
    if (!sessionBus.registerService(QStringLiteral("org.kde.keytap.UI"))) {
      QDBusInterface existingUi(
        QStringLiteral("org.kde.keytap.UI"),
        QStringLiteral("/UI"),
        QStringLiteral("org.kde.keytap.UI"),
        sessionBus
      );
      if (existingUi.isValid()) {
        existingUi.call(QStringLiteral("showCompanion"));
      }
      return 0;
    }
  }

  GamificationEngine engine;
  KeyPulseMonitor pulseMonitor;

  QObject::connect(
    &pulseMonitor, &KeyPulseMonitor::keyPulseBatch,
    &engine, &GamificationEngine::onKeyPulseBatch
  );
  QObject::connect(
    &pulseMonitor, &KeyPulseMonitor::statusChanged,
    &engine, &GamificationEngine::setInputStatus
  );
  QObject::connect(
    &engine, &GamificationEngine::rescanKeyboardsRequested,
    &pulseMonitor, &KeyPulseMonitor::rescanKeyboards
  );

  if (!pulseMonitor.start()) {
    qWarning("No readable keyboard devices in /dev/input. Add your user to the 'input' group (sudo usermod -aG input $USER) and re-login.");
  }

  QQmlApplicationEngine qmlEngine;
  auto* spriteProvider = new SpriteSheetProvider(&engine);
  qmlEngine.addImageProvider(QStringLiteral("keytap"), spriteProvider);
  KLocalization::setupLocalizedContext(&qmlEngine);
  qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

  // Resident process loads ONLY lightweight FloatingOverlay (zero Kirigami / QQC2 loaded!)
  qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));
  if (qmlEngine.rootObjects().isEmpty()) {
    return 1;
  }
  QQuickWindow* overlayWindow = qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constFirst());

  // Expose lightweight session D-Bus object for Plasma 6 Plasmoid, single-instance, & --companion sync
  auto* dbusBridge = new KeytapDBusBridge(&engine, &app);
  if (sessionBus.isConnected()) {
    sessionBus.registerObject(
      QStringLiteral("/UI"), dbusBridge, QDBusConnection::ExportScriptableSlots
    );
  }

  auto applyOverlayState = [overlayWindow, &engine]() {
    if (!overlayWindow) return;
    if (engine.widgetLocked()) {
      overlayWindow->setMask(QRegion(0, 0, 0, 0));
    } else {
      overlayWindow->setMask(QRegion());
    }
    if (auto* layerWin = LayerShellQt::Window::get(overlayWindow)) {
      const QString targetName = engine.targetScreenName();
      if (targetName.isEmpty()) {
        layerWin->setProperty("wantsToBeOnActiveScreen", true);
      } else {
        for (QScreen* s : QGuiApplication::screens()) {
          if (s && s->name() == targetName) {
            if (overlayWindow->screen() != s) {
              overlayWindow->setScreen(s);
              layerWin->setProperty("wantsToBeOnActiveScreen", false);
              layerWin->setProperty("screen", QVariant::fromValue(s));
            }
            break;
          }
        }
      }
      const QMargins targetMargins(0, 0, engine.widgetMarginRight(), engine.widgetMarginBottom());
      if (layerWin->margins() != targetMargins) {
        layerWin->setMargins(targetMargins);
        overlayWindow->requestUpdate();
      }
    }
  };
  applyOverlayState();
  QObject::connect(&engine, &GamificationEngine::overlayChanged, &app, applyOverlayState);

  // On-demand Companion subprocess: launched only when requested, returns 100% RAM to OS on close
  QPointer<QProcess> companionProc;
  auto showCompanion = [&app, &companionProc, sessionBus]() {
    if (companionProc && companionProc->state() != QProcess::NotRunning) {
      if (sessionBus.isConnected()) {
        QDBusInterface existing(
          QStringLiteral("org.kde.keytap.Companion"),
          QStringLiteral("/Companion"),
          QStringLiteral("org.kde.keytap.Companion"),
          sessionBus
        );
        if (existing.isValid()) {
          existing.asyncCall(QStringLiteral("raiseWindow"));
        }
      }
      return;
    }

    auto* proc = new QProcess(&app);
    companionProc = proc;
    QObject::connect(proc, &QProcess::finished, proc, [proc, &companionProc]() {
      if (companionProc == proc) {
        companionProc.clear();
      }
      proc->deleteLater();
    });
    proc->start(QCoreApplication::applicationFilePath(), {QStringLiteral("--companion")});
  };

  QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&companionProc]() {
    if (companionProc && companionProc->state() != QProcess::NotRunning) {
      companionProc->terminate();
      if (!companionProc->waitForFinished(1000)) {
        companionProc->kill();
      }
    }
  });

  QObject::connect(&engine, &GamificationEngine::companionRequested, &app, showCompanion);

  // Plasma 6 System Tray with automatic Light/Dark + Enabled/Disabled icon switching
  auto* tray = new KStatusNotifierItem(&app);
  tray->setCategory(KStatusNotifierItem::ApplicationStatus);
  tray->setTitle(QStringLiteral("Keytap"));

  auto buildTrayIcon = [](const QString& iconRes) {
    const QIcon svgIcon(iconRes);
    QIcon multiSize;
    for (int sz : {22, 32, 48, 64}) {
      const QPixmap pm = svgIcon.pixmap(sz, sz);
      if (!pm.isNull()) {
        multiSize.addPixmap(pm);
      }
    }
    return multiSize.isNull() ? svgIcon : multiSize;
  };

  QAction* toggleWidgetAction = nullptr;
  auto updateTrayIcon = [tray, &app, &engine, buildTrayIcon, &toggleWidgetAction]() {
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    const bool isDark = (scheme == Qt::ColorScheme::Dark)
      || (scheme == Qt::ColorScheme::Unknown && app.palette().color(QPalette::Window).lightness() < 128);
    const bool enabled = engine.effectiveOverlayVisible();

    QString iconRes;
    if (enabled) {
      iconRes = isDark
        ? QStringLiteral(":/icons/tray-enabled-dark.svg")
        : QStringLiteral(":/icons/tray-enabled-light.svg");
    } else {
      iconRes = isDark
        ? QStringLiteral(":/icons/tray-disabled-dark.svg")
        : QStringLiteral(":/icons/tray-disabled-light.svg");
    }

    const QIcon trayIcon = buildTrayIcon(iconRes);
    tray->setIconByPixmap(trayIcon);
    // Keep Active status so Plasma 6 always displays the enabled/disabled icon in the panel
    // instead of hiding the disabled icon into the expanded tray drawer.
    tray->setStatus(KStatusNotifierItem::Active);
    const QString subtitle = engine.inputPermissionDenied()
      ? i18n("Keyboard input permission needed — open Companion for setup")
      : (enabled ? i18n("Enabled — click to hide floating widget")
                 : i18n("Disabled / Hidden — click to show floating widget"));
    tray->setToolTip(trayIcon, QStringLiteral("Keytap"), subtitle);
    if (toggleWidgetAction) {
      toggleWidgetAction->setText(enabled ? i18n("Hide Floating Widget") : i18n("Show Floating Widget"));
    }
  };
  updateTrayIcon();
  QObject::connect(&engine, &GamificationEngine::overlayChanged, tray, updateTrayIcon);
  QObject::connect(&engine, &GamificationEngine::inputStatusChanged, tray, updateTrayIcon);
  QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, tray, [updateTrayIcon](Qt::ColorScheme) {
    updateTrayIcon();
  });

  if (QMenu* menu = tray->contextMenu()) {
    auto* openCompanionAction = new QAction(i18n("Open Companion / Settings"), menu);
    QObject::connect(openCompanionAction, &QAction::triggered, &app, showCompanion);
    menu->insertAction(menu->actions().isEmpty() ? nullptr : menu->actions().constFirst(), openCompanionAction);

    toggleWidgetAction = new QAction(
      engine.effectiveOverlayVisible() ? i18n("Hide Floating Widget") : i18n("Show Floating Widget"),
      menu
    );
    QObject::connect(toggleWidgetAction, &QAction::triggered, &engine, &GamificationEngine::toggleOverlay);
    menu->insertAction(menu->actions().size() > 1 ? menu->actions().at(1) : nullptr, toggleWidgetAction);

    auto* dndAction = new QAction(i18n("Pause Overlay (Do Not Disturb)"), menu);
    dndAction->setCheckable(true);
    dndAction->setChecked(engine.dndPaused());
    QObject::connect(dndAction, &QAction::toggled, &engine, [&engine](bool checked) {
      engine.setDndPaused(checked);
    });
    QObject::connect(&engine, &GamificationEngine::overlayChanged, dndAction, [&engine, dndAction]() {
      dndAction->setChecked(engine.dndPaused());
    });
    menu->insertAction(menu->actions().size() > 2 ? menu->actions().at(2) : nullptr, dndAction);

    auto* toggleScaleAction = new QAction(i18n("Large Widget (2×)"), menu);
    toggleScaleAction->setCheckable(true);
    toggleScaleAction->setChecked(engine.widgetScale() == 2);
    QObject::connect(toggleScaleAction, &QAction::toggled, &engine, [&engine](bool checked) {
      engine.setWidgetScale(checked ? 2 : 1);
    });
    QObject::connect(&engine, &GamificationEngine::overlayChanged, toggleScaleAction, [&engine, toggleScaleAction]() {
      toggleScaleAction->setChecked(engine.widgetScale() == 2);
    });
    menu->insertAction(menu->actions().size() > 3 ? menu->actions().at(3) : nullptr, toggleScaleAction);

    auto* lockAction = new QAction(i18n("Lock Position (Click-Through)"), menu);
    lockAction->setCheckable(true);
    lockAction->setChecked(engine.widgetLocked());
    QObject::connect(lockAction, &QAction::toggled, &engine, [&engine](bool checked) {
      engine.setWidgetLocked(checked);
    });
    QObject::connect(&engine, &GamificationEngine::overlayChanged, lockAction, [&engine, lockAction]() {
      lockAction->setChecked(engine.widgetLocked());
    });
    menu->insertAction(menu->actions().size() > 4 ? menu->actions().at(4) : nullptr, lockAction);

    auto* showKeysAction = new QAction(i18n("Show Keytaps Counter"), menu);
    showKeysAction->setCheckable(true);
    showKeysAction->setChecked(engine.showKeystrokes());
    QObject::connect(showKeysAction, &QAction::toggled, &engine, [&engine](bool checked) {
      engine.setShowKeystrokes(checked);
    });
    QObject::connect(&engine, &GamificationEngine::overlayChanged, showKeysAction, [&engine, showKeysAction]() {
      showKeysAction->setChecked(engine.showKeystrokes());
    });
    menu->insertAction(menu->actions().size() > 5 ? menu->actions().at(5) : nullptr, showKeysAction);

    auto* showStatusAction = new QAction(i18n("Show Status Label"), menu);
    showStatusAction->setCheckable(true);
    showStatusAction->setChecked(engine.showStatus());
    QObject::connect(showStatusAction, &QAction::toggled, &engine, [&engine](bool checked) {
      engine.setShowStatus(checked);
    });
    QObject::connect(&engine, &GamificationEngine::overlayChanged, showStatusAction, [&engine, showStatusAction]() {
      showStatusAction->setChecked(engine.showStatus());
    });
    menu->insertAction(menu->actions().size() > 6 ? menu->actions().at(6) : nullptr, showStatusAction);

    auto* snapMenu = new QMenu(i18n("Snap Position"), menu);
    auto addSnap = [&](const QString& label, const QString& corner) {
      auto* a = new QAction(label, snapMenu);
      QObject::connect(a, &QAction::triggered, &engine, [&engine, overlayWindow, corner]() {
        QScreen* s = (overlayWindow && overlayWindow->screen()) ? overlayWindow->screen() : QGuiApplication::primaryScreen();
        const int sw = s ? s->size().width() : 1920;
        const int sh = s ? s->size().height() : 1080;
        const int ww = overlayWindow ? overlayWindow->width() : 160;
        const int wh = overlayWindow ? overlayWindow->height() : 180;
        engine.snapToCorner(corner, sw, sh, ww, wh);
      });
      snapMenu->addAction(a);
    };
    addSnap(i18n("Top-Left"), QStringLiteral("top-left"));
    addSnap(i18n("Top-Right"), QStringLiteral("top-right"));
    addSnap(i18n("Bottom-Left"), QStringLiteral("bottom-left"));
    addSnap(i18n("Bottom-Right"), QStringLiteral("bottom-right"));
    snapMenu->addSeparator();
    auto* resetPosAction = new QAction(i18n("Reset Position"), snapMenu);
    QObject::connect(resetPosAction, &QAction::triggered, &engine, &GamificationEngine::resetWidgetPosition);
    snapMenu->addAction(resetPosAction);
    menu->insertMenu(menu->actions().size() > 7 ? menu->actions().at(7) : nullptr, snapMenu);

    auto* pomoAction = new QAction(i18n("Start / Pause Pomodoro"), menu);
    QObject::connect(pomoAction, &QAction::triggered, &engine, &GamificationEngine::togglePomodoro);
    menu->insertAction(menu->actions().size() > 8 ? menu->actions().at(8) : nullptr, pomoAction);
  }

  QObject::connect(tray, &KStatusNotifierItem::activateRequested, &engine, &GamificationEngine::toggleOverlay);

  new GlobalShortcuts(&engine, &app);

  return app.exec();
}

#include "main.moc"
