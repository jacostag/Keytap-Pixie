#include "DaemonClient.hpp"
#include "GamificationEngine.hpp"
#include "SpriteSheetProvider.hpp"

#include <KLocalizedContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>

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
    qmlEngine.rootContext()->setContextObject(new KLocalizedContext(&qmlEngine));
    qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
    QQuickWindow* companionWindow = qmlEngine.rootObjects().isEmpty()
        ? nullptr
        : qobject_cast<QQuickWindow*>(qmlEngine.rootObjects().constFirst());
    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));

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
    }

    QObject::connect(tray, &KStatusNotifierItem::activateRequested, &engine, [&engine]() {
        engine.setOverlayVisible(!engine.overlayVisible());
    });

    return app.exec();
}
