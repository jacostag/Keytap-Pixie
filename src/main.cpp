#include "GamificationEngine.hpp"
#include "GlobalShortcuts.hpp"
#include "KeyPulseMonitor.hpp"
#include "SpriteSheetProvider.hpp"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <LayerShellQt/Window>
#include <QAction>
#include <QApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QGuiApplication>
#include <QIcon>
#include <QMargins>
#include <QMenu>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QRegion>
#include <QScreen>
#include <QStyleHints>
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
    Q_SCRIPTABLE void toggleOverlay() {
        if (m_engine) m_engine->toggleOverlay();
    }
    Q_SCRIPTABLE void showCompanion() {
        if (m_engine) m_engine->requestShowCompanion();
    }

private:
    GamificationEngine* m_engine = nullptr;
};

int main(int argc, char* argv[]) {
    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLatin1(argv[i]) == QLatin1String("--smoke-test")) {
            smokeTest = true;
        }
    }

    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("keytap"));
    app.setApplicationName(QStringLiteral("keytap"));
    app.setDesktopFileName(QStringLiteral("org.kde.keytap"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/org.kde.keytap.svg")));
    app.setQuitOnLastWindowClosed(false);

    // Single-instance guard via session D-Bus: if Keytap is already running, raise its Companion window and exit
    auto sessionBus = QDBusConnection::sessionBus();
    if (!smokeTest && sessionBus.isConnected()) {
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
            qInfo("Keytap is already running; activated existing instance.");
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

    if (!smokeTest) {
        if (!pulseMonitor.start()) {
            qWarning("No readable keyboard devices in /dev/input. Add your user to the 'input' group (sudo usermod -aG input $USER) and re-login.");
        }
    }

    QQmlApplicationEngine qmlEngine;
    auto* spriteProvider = new SpriteSheetProvider(&engine);
    qmlEngine.addImageProvider(QStringLiteral("keytap"), spriteProvider);
    KLocalization::setupLocalizedContext(&qmlEngine);
    qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
    if (qmlEngine.rootObjects().isEmpty()) {
        return 1;
    }

    if (smokeTest) {
        QSize sz;
        const QImage sheet = spriteProvider->requestImage(QStringLiteral("sheet"), &sz, QSize());
        const QImage mascot = spriteProvider->requestImage(QStringLiteral("mascot"), &sz, QSize());
        if (sheet.isNull() || mascot.isNull()) {
            return 2;
        }
        return 0;
    }

    QQuickWindow* companionWindow = qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constFirst());
    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));
    QQuickWindow* overlayWindow = (qmlEngine.rootObjects().size() >= 2)
        ? qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constLast())
        : nullptr;

    // Expose lightweight session D-Bus object for the Plasma 6 Panel Plasmoid & single-instance activation
    auto* dbusBridge = new KeytapDBusBridge(&engine, &app);
    sessionBus.registerObject(
        QStringLiteral("/UI"), dbusBridge, QDBusConnection::ExportScriptableSlots
    );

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

    auto showCompanion = [companionWindow]() {
        if (!companionWindow) return;
        companionWindow->show();
        companionWindow->raise();
        companionWindow->requestActivate();
    };

    QObject::connect(&engine, &GamificationEngine::companionRequested, &app, showCompanion);

    // Plasma 6 System Tray with automatic Light/Dark + Enabled/Disabled icon switching
    auto* tray = new KStatusNotifierItem(&app);
    tray->setCategory(KStatusNotifierItem::ApplicationStatus);
    tray->setTitle(QStringLiteral("Keytap"));

    auto updateTrayIcon = [tray, &app, &engine]() {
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

        const QIcon trayIcon(iconRes);
        tray->setIconByPixmap(trayIcon);
        tray->setStatus(enabled ? KStatusNotifierItem::Active : KStatusNotifierItem::Passive);
        const QString subtitle = engine.inputPermissionDenied()
            ? i18n("Keyboard input permission needed — open Companion for setup")
            : (enabled ? i18n("Active — tracking keystroke cadence locally")
                       : i18n("Paused / Hidden — click to show floating widget"));
        tray->setToolTip(trayIcon, QStringLiteral("Keytap"), subtitle);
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

        auto* toggleWidgetAction = new QAction(i18n("Toggle Floating Widget"), menu);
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
