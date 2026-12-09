#include "DaemonClient.hpp"
#include "GamificationEngine.hpp"
#include "SpriteSheetProvider.hpp"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <LayerShellQt/Window>
#include <QAction>
#include <QApplication>
#include <QMargins>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QRegion>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("keytap"));
    app.setApplicationName(QStringLiteral("keytap"));
    app.setDesktopFileName(QStringLiteral("org.kde.keytap"));
    app.setQuitOnLastWindowClosed(false);

    GamificationEngine engine;
    DaemonClient daemonClient;
    daemonClient.connectToDaemon();

    QObject::connect(
        &daemonClient, &DaemonClient::keyPulseBatch,
        &engine, &GamificationEngine::onKeyPulseBatch
    );

    QQmlApplicationEngine qmlEngine;
    qmlEngine.addImageProvider(QStringLiteral("keytap"), new SpriteSheetProvider(&engine));
    KLocalization::setupLocalizedContext(&qmlEngine);
    qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
    QQuickWindow* companionWindow = qmlEngine.rootObjects().isEmpty()
        ? nullptr
        : qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constFirst());
    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));
    QQuickWindow* overlayWindow = (qmlEngine.rootObjects().size() >= 2)
        ? qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constLast())
        : nullptr;

    auto applyOverlayState = [overlayWindow, &engine]() {
        if (!overlayWindow) return;
        if (engine.widgetLocked()) {
            overlayWindow->setMask(QRegion(0, 0, 0, 0));
        } else {
            overlayWindow->setMask(QRegion());
        }
        if (auto* layerWin = LayerShellQt::Window::get(overlayWindow)) {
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
        if (!companionWindow) {
            return;
        }
        companionWindow->show();
        companionWindow->raise();
        companionWindow->requestActivate();
    };

    QObject::connect(&engine, &GamificationEngine::companionRequested, &app, showCompanion);

    // Plasma 6 System Tray toggle for showing/hiding the floating pixel-art worker
    auto* tray = new KStatusNotifierItem(&app);
    tray->setCategory(KStatusNotifierItem::ApplicationStatus);
    tray->setStatus(KStatusNotifierItem::Active);
    tray->setIconByName(QStringLiteral("input-keyboard"));
    tray->setTitle(QStringLiteral("Keytap"));

    if (QMenu* menu = tray->contextMenu()) {
        auto* openCompanionAction = new QAction(i18n("Open Companion / Settings"), menu);
        QObject::connect(openCompanionAction, &QAction::triggered, &app, showCompanion);
        menu->insertAction(menu->actions().isEmpty() ? nullptr : menu->actions().constFirst(), openCompanionAction);

        auto* toggleWidgetAction = new QAction(i18n("Toggle Floating Widget"), menu);
        QObject::connect(toggleWidgetAction, &QAction::triggered, &engine, [&engine]() {
            engine.setOverlayVisible(!engine.overlayVisible());
        });
        menu->insertAction(menu->actions().size() > 1 ? menu->actions().at(1) : nullptr, toggleWidgetAction);

        auto* toggleScaleAction = new QAction(i18n("Large Widget (2×)"), menu);
        toggleScaleAction->setCheckable(true);
        toggleScaleAction->setChecked(engine.widgetScale() == 2);
        QObject::connect(toggleScaleAction, &QAction::toggled, &engine, [&engine](bool checked) {
            engine.setWidgetScale(checked ? 2 : 1);
        });
        QObject::connect(&engine, &GamificationEngine::overlayChanged, toggleScaleAction, [&engine, toggleScaleAction]() {
            toggleScaleAction->setChecked(engine.widgetScale() == 2);
        });
        menu->insertAction(menu->actions().size() > 2 ? menu->actions().at(2) : nullptr, toggleScaleAction);

        auto* lockAction = new QAction(i18n("Lock Position (Click-Through)"), menu);
        lockAction->setCheckable(true);
        lockAction->setChecked(engine.widgetLocked());
        QObject::connect(lockAction, &QAction::toggled, &engine, [&engine](bool checked) {
            engine.setWidgetLocked(checked);
        });
        QObject::connect(&engine, &GamificationEngine::overlayChanged, lockAction, [&engine, lockAction]() {
            lockAction->setChecked(engine.widgetLocked());
        });
        menu->insertAction(menu->actions().size() > 3 ? menu->actions().at(3) : nullptr, lockAction);

        auto* showKeysAction = new QAction(i18n("Show Keytaps Counter"), menu);
        showKeysAction->setCheckable(true);
        showKeysAction->setChecked(engine.showKeystrokes());
        QObject::connect(showKeysAction, &QAction::toggled, &engine, [&engine](bool checked) {
            engine.setShowKeystrokes(checked);
        });
        QObject::connect(&engine, &GamificationEngine::overlayChanged, showKeysAction, [&engine, showKeysAction]() {
            showKeysAction->setChecked(engine.showKeystrokes());
        });
        menu->insertAction(menu->actions().size() > 4 ? menu->actions().at(4) : nullptr, showKeysAction);

        auto* showStatusAction = new QAction(i18n("Show Status Label"), menu);
        showStatusAction->setCheckable(true);
        showStatusAction->setChecked(engine.showStatus());
        QObject::connect(showStatusAction, &QAction::toggled, &engine, [&engine](bool checked) {
            engine.setShowStatus(checked);
        });
        QObject::connect(&engine, &GamificationEngine::overlayChanged, showStatusAction, [&engine, showStatusAction]() {
            showStatusAction->setChecked(engine.showStatus());
        });
        menu->insertAction(menu->actions().size() > 5 ? menu->actions().at(5) : nullptr, showStatusAction);

        auto* pomoAction = new QAction(i18n("Start / Pause Pomodoro"), menu);
        QObject::connect(pomoAction, &QAction::triggered, &engine, &GamificationEngine::togglePomodoro);
        menu->insertAction(menu->actions().size() > 6 ? menu->actions().at(6) : nullptr, pomoAction);
    }

    QObject::connect(tray, &KStatusNotifierItem::activateRequested, &engine, [&engine]() {
        engine.setOverlayVisible(!engine.overlayVisible());
    });

    return app.exec();
}
