#include "DaemonClient.hpp"
#include "GamificationEngine.hpp"

#include <KLocalizedContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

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
    qmlEngine.rootContext()->setContextObject(new KLocalizedContext(&qmlEngine));
    qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
    qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));

    // Plasma 6 System Tray toggle for showing/hiding the floating pixel-art worker
    auto* tray = new KStatusNotifierItem(&app);
    tray->setCategory(KStatusNotifierItem::ApplicationStatus);
    tray->setStatus(KStatusNotifierItem::Active);
    tray->setIconByName(QStringLiteral("input-keyboard"));
    tray->setTitle(QStringLiteral("Keytap"));
    QObject::connect(tray, &KStatusNotifierItem::activateRequested, &engine, [&engine]() {
        engine.setOverlayVisible(!engine.overlayVisible());
    });

    return app.exec();
}
