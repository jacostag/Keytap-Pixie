#include "DaemonClient.hpp"

#include <QDBusConnection>

DaemonClient::DaemonClient(QObject* parent) : QObject(parent) {}

bool DaemonClient::connectToDaemon() {
    return QDBusConnection::sessionBus().connect(
        QStringLiteral("org.kde.keytap"),
        QStringLiteral("/org/kde/keytap/Counter"),
        QStringLiteral("org.kde.keytap.Counter"),
        QStringLiteral("keyPulseBatch"),
        this,
        SIGNAL(keyPulseBatch(quint32,double))
    );
}
