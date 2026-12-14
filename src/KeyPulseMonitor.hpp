// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QSocketNotifier>
#include <QString>
#include <QTimer>
#include <deque>
#include <map>
#include <memory>

struct libevdev;

/**
 * Privacy-first in-process Linux input pulse monitor.
 *
 * Security invariant:
 *   - Opens keyboard /dev/input/event* nodes read-only (O_RDONLY | O_NONBLOCK | O_CLOEXEC).
 *   - Checks ONLY (ev.type == EV_KEY && ev.value == 1 && ev.code < BTN_MISC).
 *   - Immediately discards ev.code — never maps, logs, buffers, or emits which key was pressed.
 *   - Publishes aggregated integer pulse deltas + rolling KPM every 100 ms.
 */
class KeyPulseMonitor final : public QObject {
  Q_OBJECT

public:
  static constexpr qint64 kRollingWindowMs = 5000;
  static constexpr int kFlushIntervalMs = 100;
  static constexpr int kRescanDebounceMs = 250;
  static constexpr int kEmptyRetryIntervalMs = 5000;

  explicit KeyPulseMonitor(
    const QString& inputDir = QStringLiteral("/dev/input"),
    QObject* parent = nullptr
  );
  ~KeyPulseMonitor() override;

  bool start();
  void stop();

  int keyboardCount() const noexcept { return static_cast<int>(m_devices.size()); }
  bool permissionDenied() const noexcept { return m_permissionDenied; }
  quint64 sessionCount() const noexcept { return m_sessionTotal; }
  double rollingKpm() const noexcept { return m_lastRollingKpm; }

  static bool isCountableKeyEvent(unsigned int type, unsigned int code, int value) noexcept;

public Q_SLOTS:
  bool rescanKeyboards();

Q_SIGNALS:
  void keyPulseBatch(quint32 deltaCount, double rollingKpm);
  void statusChanged(int keyboardCount, bool permissionDenied);

private Q_SLOTS:
  void flushBatch();
  void scheduleRescan();

private:
  struct DeviceHandle {
    QString path;
    int fd = -1;
    libevdev* dev = nullptr;
    std::unique_ptr<QSocketNotifier> notifier;
    ~DeviceHandle();
  };

  void drainDevice(const QString& path);
  double computeRollingKpm(qint64 nowMs);
  void updateStatus(bool sawPermissionDenied);

  QString m_inputDir;
  bool m_running = false;
  bool m_permissionDenied = false;
  int m_lastReportedCount = -1;
  bool m_lastReportedDenied = false;

  QFileSystemWatcher m_dirWatcher;
  QTimer m_rescanDebounceTimer;
  QTimer m_emptyRetryTimer;
  QTimer m_flushTimer;

  std::map<QString, std::unique_ptr<DeviceHandle>> m_devices;
  std::deque<qint64> m_pulseWindowMs;
  quint32 m_pendingDelta = 0;
  quint64 m_sessionTotal = 0;
  double m_lastRollingKpm = 0.0;
};
