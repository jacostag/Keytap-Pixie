#pragma once

#include <QObject>
#include <QSocketNotifier>
#include <QTimer>
#include <deque>
#include <memory>
#include <vector>

struct libevdev;

/**
 * Privacy-first Linux input pulse counter.
 *
 * Security invariant:
 *   - Opens keyboard /dev/input/event* nodes read-only (O_RDONLY | O_NONBLOCK).
 *   - Checks ONLY (ev.type == EV_KEY && ev.value == 1 && ev.code < BTN_MISC).
 *   - Immediately discards ev.code — never maps, logs, buffers, or emits which key was pressed.
 *   - Publishes aggregated integer pulse deltas + rolling KPM over D-Bus every 100 ms.
 */
class KeyCounterDaemon final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.keytap.Counter")

public:
    explicit KeyCounterDaemon(QObject* parent = nullptr);
    ~KeyCounterDaemon() override;

    bool initializeKeyboards();

public Q_SLOTS:
    quint64 sessionCount() const noexcept { return m_sessionTotal; }
    double rollingKpm() const noexcept { return m_lastRollingKpm; }

Q_SIGNALS:
    void keyPulseBatch(quint32 deltaCount, double rollingKpm);

private Q_SLOTS:
    void flushBatch();

private:
    struct DeviceHandle {
        int fd = -1;
        libevdev* dev = nullptr;
        std::unique_ptr<QSocketNotifier> notifier;
        ~DeviceHandle();
    };

    void drainDevice(DeviceHandle& handle);
    double computeRollingKpm(qint64 nowMs);

    std::vector<std::unique_ptr<DeviceHandle>> m_devices;
    std::deque<qint64> m_pulseWindowMs;
    QTimer m_flushTimer;
    quint32 m_pendingDelta = 0;
    quint64 m_sessionTotal = 0;
    double m_lastRollingKpm = 0.0;
};
