// SPDX-License-Identifier: GPL-3.0-or-later
#include "KeyPulseMonitor.hpp"

#include <QDateTime>
#include <QDir>
#include <QSet>
#include <QtMath>
#include <cerrno>
#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <linux/input-event-codes.h>
#include <unistd.h>

KeyPulseMonitor::DeviceHandle::~DeviceHandle() {
  notifier.reset();
  if (dev != nullptr) {
    libevdev_free(dev);
  }
  if (fd >= 0) {
    ::close(fd);
  }
}

KeyPulseMonitor::KeyPulseMonitor(const QString& inputDir, QObject* parent)
  : QObject(parent), m_inputDir(inputDir) {
  m_flushTimer.setInterval(kFlushIntervalMs);
  m_flushTimer.setTimerType(Qt::CoarseTimer);
  connect(&m_flushTimer, &QTimer::timeout, this, &KeyPulseMonitor::flushBatch);

  m_rescanDebounceTimer.setSingleShot(true);
  m_rescanDebounceTimer.setInterval(kRescanDebounceMs);
  connect(&m_rescanDebounceTimer, &QTimer::timeout, this, &KeyPulseMonitor::rescanKeyboards);

  m_emptyRetryTimer.setInterval(kEmptyRetryIntervalMs);
  m_emptyRetryTimer.setTimerType(Qt::VeryCoarseTimer);
  connect(&m_emptyRetryTimer, &QTimer::timeout, this, &KeyPulseMonitor::rescanKeyboards);

  connect(&m_dirWatcher, &QFileSystemWatcher::directoryChanged, this, &KeyPulseMonitor::scheduleRescan);
}

KeyPulseMonitor::~KeyPulseMonitor() {
  stop();
}

bool KeyPulseMonitor::isCountableKeyEvent(unsigned int type, unsigned int code, int value) noexcept {
  // PRIVACY BOUNDARY: Count physical keydown presses only (value == 1, excluding repeats == 2
  // and pointer buttons >= BTN_MISC). ev.code is never copied, stored, or emitted.
  return type == EV_KEY && value == 1 && code < BTN_MISC;
}

bool KeyPulseMonitor::start() {
  if (m_running) {
    return !m_devices.empty();
  }
  m_running = true;

  if (QDir(m_inputDir).exists() && !m_dirWatcher.directories().contains(m_inputDir)) {
    m_dirWatcher.addPath(m_inputDir);
  }

  m_flushTimer.start();
  return rescanKeyboards();
}

void KeyPulseMonitor::stop() {
  if (!m_running) {
    return;
  }
  m_running = false;
  m_flushTimer.stop();
  m_rescanDebounceTimer.stop();
  m_emptyRetryTimer.stop();
  if (!m_dirWatcher.directories().isEmpty()) {
    m_dirWatcher.removePaths(m_dirWatcher.directories());
  }
  m_devices.clear();
  m_pulseWindowMs.clear();
  m_pendingDelta = 0;
  m_lastRollingKpm = 0.0;
}

void KeyPulseMonitor::scheduleRescan() {
  if (!m_running) {
    return;
  }
  m_rescanDebounceTimer.start();
}

bool KeyPulseMonitor::rescanKeyboards() {
  QDir inputDir(m_inputDir);
  if (m_running && inputDir.exists() && !m_dirWatcher.directories().contains(m_inputDir)) {
    m_dirWatcher.addPath(m_inputDir);
  }

  const QStringList entries = inputDir.entryList(
    {QStringLiteral("event*")},
    QDir::System | QDir::Files
  );

  QSet<QString> presentPaths;
  for (const QString& entry : entries) {
    presentPaths.insert(inputDir.filePath(entry));
  }

  // Drop handles for unplugged devices
  for (auto it = m_devices.begin(); it != m_devices.end();) {
    if (!presentPaths.contains(it->first)) {
      it = m_devices.erase(it);
    } else {
      ++it;
    }
  }

  bool sawPermissionDenied = false;

  for (const QString& fullPath : presentPaths) {
    if (m_devices.find(fullPath) != m_devices.end()) {
      continue;
    }

    const QByteArray nodePath = fullPath.toLocal8Bit();
    errno = 0;
    const int fd = ::open(nodePath.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
      if (errno == EACCES || errno == EPERM) {
        sawPermissionDenied = true;
      }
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
    handle->path = fullPath;
    handle->fd = fd;
    handle->dev = dev;
    handle->notifier = std::make_unique<QSocketNotifier>(fd, QSocketNotifier::Read, this);

    connect(handle->notifier.get(), &QSocketNotifier::activated, this, [this, fullPath]() {
      drainDevice(fullPath);
    });

    m_devices.emplace(fullPath, std::move(handle));
  }

  updateStatus(sawPermissionDenied);
  return !m_devices.empty();
}

void KeyPulseMonitor::drainDevice(const QString& path) {
  auto it = m_devices.find(path);
  if (it == m_devices.end()) {
    return;
  }

  DeviceHandle& handle = *it->second;
  input_event ev{};
  unsigned int flags = LIBEVDEV_READ_FLAG_NORMAL;
  int rc = 0;

  while (true) {
    rc = libevdev_next_event(handle.dev, flags, &ev);
    if (rc == LIBEVDEV_READ_STATUS_SYNC) {
      flags = LIBEVDEV_READ_FLAG_SYNC;
      continue;
    }
    if (rc == LIBEVDEV_READ_STATUS_SUCCESS) {
      flags = LIBEVDEV_READ_FLAG_NORMAL;
      if (isCountableKeyEvent(ev.type, ev.code, ev.value)) {
        ++m_pendingDelta;
        ++m_sessionTotal;
        m_pulseWindowMs.push_back(QDateTime::currentMSecsSinceEpoch());
      }
      continue;
    }
    if (rc == -EAGAIN) {
      break;
    }
    // Device disconnected (-ENODEV) or unreadable: remove it and re-scan shortly
    m_devices.erase(it);
    updateStatus(false);
    scheduleRescan();
    return;
  }
}

double KeyPulseMonitor::computeRollingKpm(qint64 nowMs) {
  while (!m_pulseWindowMs.empty() && (nowMs - m_pulseWindowMs.front()) > kRollingWindowMs) {
    m_pulseWindowMs.pop_front();
  }
  return static_cast<double>(m_pulseWindowMs.size()) *
         (60000.0 / static_cast<double>(kRollingWindowMs));
}

void KeyPulseMonitor::flushBatch() {
  const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
  const double kpm = computeRollingKpm(nowMs);

  if (m_pendingDelta > 0 || qAbs(kpm - m_lastRollingKpm) >= 4.0) {
    const quint32 batch = m_pendingDelta;
    m_pendingDelta = 0;
    m_lastRollingKpm = kpm;
    Q_EMIT keyPulseBatch(batch, kpm);
  }
}

void KeyPulseMonitor::updateStatus(bool sawPermissionDenied) {
  const int count = static_cast<int>(m_devices.size());
  m_permissionDenied = (count == 0) && sawPermissionDenied;

  if (m_running) {
    if (count == 0) {
      if (!m_emptyRetryTimer.isActive()) {
        m_emptyRetryTimer.start();
      }
    } else if (m_emptyRetryTimer.isActive()) {
      m_emptyRetryTimer.stop();
    }
  }

  if (count != m_lastReportedCount || m_permissionDenied != m_lastReportedDenied) {
    m_lastReportedCount = count;
    m_lastReportedDenied = m_permissionDenied;
    Q_EMIT statusChanged(count, m_permissionDenied);
  }
}
