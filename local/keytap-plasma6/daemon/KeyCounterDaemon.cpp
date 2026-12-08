#include "KeyCounterDaemon.hpp"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDir>
#include <QElapsedTimer>
#include <QDateTime>
#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <linux/input-event-codes.h>
#include <unistd.h>

KeyCounterDaemon::DeviceHandle::~DeviceHandle() {
    notifier.reset();
    if (dev != nullptr) {
        libevdev_free(dev);
    }
    if (fd >= 0) {
        ::close(fd);
    }
}

KeyCounterDaemon::KeyCounterDaemon(QObject* parent) : QObject(parent) {
    m_flushTimer.setInterval(100);
    m_flushTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_flushTimer, &QTimer::timeout, this, &KeyCounterDaemon::flushBatch);
    m_flushTimer.start();
}

KeyCounterDaemon::~KeyCounterDaemon() = default;

bool KeyCounterDaemon::initializeKeyboards() {
    QDir inputDir(QStringLiteral("/dev/input"));
    const QStringList entries = inputDir.entryList({QStringLiteral("event*")}, QDir::System);

    for (const QString& entry : entries) {
        const QByteArray nodePath = inputDir.filePath(entry).toLocal8Bit();
        const int fd = ::open(nodePath.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }

        libevdev* dev = nullptr;
        if (libevdev_new_from_fd(fd, &dev) < 0) {
            ::close(fd);
            continue;
        }

        // Only attach to real keyboard devices (must expose EV_KEY and standard letter keys)
        const bool isKeyboard =
            libevdev_has_event_type(dev, EV_KEY) &&
            libevdev_has_event_code(dev, EV_KEY, KEY_A) &&
            libevdev_has_event_code(dev, EV_KEY, KEY_SPACE);

        if (!isKeyboard) {
            libevdev_free(dev);
            ::close(fd);
            continue;
        }

        auto handle = std::make_unique<DeviceHandle>();
        handle->fd = fd;
        handle->dev = dev;
        handle->notifier = std::make_unique<QSocketNotifier>(fd, QSocketNotifier::Read, this);

        DeviceHandle* rawHandle = handle.get();
        connect(handle->notifier.get(), &QSocketNotifier::activated, this, [this, rawHandle]() {
            drainDevice(*rawHandle);
        });

        m_devices.push_back(std::move(handle));
    }

    return !m_devices.empty();
}

void KeyCounterDaemon::drainDevice(DeviceHandle& handle) {
    input_event ev{};
    int rc = 0;

    while ((rc = libevdev_next_event(handle.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev)) ==
           LIBEVDEV_READ_STATUS_SUCCESS) {
        // PRIVACY BOUNDARY: Count physical keydown presses only (value == 1, excluding repeats == 2
        // and pointer buttons >= BTN_MISC). ev.code is never copied, stored, or emitted.
        if (ev.type == EV_KEY && ev.value == 1 && ev.code < BTN_MISC) {
            ++m_pendingDelta;
            ++m_sessionTotal;
            m_pulseWindowMs.push_back(QDateTime::currentMSecsSinceEpoch());
        }
    }
}

double KeyCounterDaemon::computeRollingKpm(qint64 nowMs) {
    constexpr qint64 kWindowMs = 5000;
    while (!m_pulseWindowMs.empty() && (nowMs - m_pulseWindowMs.front()) > kWindowMs) {
        m_pulseWindowMs.pop_front();
    }
    return static_cast<double>(m_pulseWindowMs.size()) * (60000.0 / static_cast<double>(kWindowMs));
}

void KeyCounterDaemon::flushBatch() {
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const double kpm = computeRollingKpm(nowMs);

    if (m_pendingDelta > 0 || qAbs(kpm - m_lastRollingKpm) >= 4.0) {
        const quint32 batch = m_pendingDelta;
        m_pendingDelta = 0;
        m_lastRollingKpm = kpm;
        Q_EMIT keyPulseBatch(batch, kpm);
    }
}

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("keytap-daemon"));

    KeyCounterDaemon daemon;
    if (!daemon.initializeKeyboards()) {
        qWarning("No readable keyboard devices in /dev/input. Add user to the 'input' group.");
    }

    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning("Failed to connect to D-Bus session bus: %s", qPrintable(bus.lastError().message()));
    } else if (!bus.registerService(QStringLiteral("org.kde.keytap"))) {
        qWarning("Failed to register D-Bus service org.kde.keytap: %s", qPrintable(bus.lastError().message()));
    }
    bus.registerObject(
        QStringLiteral("/org/kde/keytap/Counter"),
        &daemon,
        QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals
    );

    return app.exec();
}
