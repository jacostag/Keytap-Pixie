#pragma once

#include <QObject>

class DaemonClient final : public QObject {
    Q_OBJECT
public:
    explicit DaemonClient(QObject* parent = nullptr);
    bool connectToDaemon();

Q_SIGNALS:
    void keyPulseBatch(quint32 deltaCount, double rollingKpm);
};
