// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "GamificationEngine.hpp"
#include "IpcControl.hpp"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QObject>
#include <QString>
#include <QVariantMap>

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
  Q_SCRIPTABLE void setOverlayVisible(bool visible) {
    if (m_engine) m_engine->setOverlayVisible(visible);
  }
  Q_SCRIPTABLE void toggleOverlay() {
    if (m_engine) m_engine->toggleOverlay();
  }
  Q_SCRIPTABLE bool dndPaused() const { return m_engine ? m_engine->dndPaused() : false; }
  Q_SCRIPTABLE void setDndPaused(bool paused) {
    if (m_engine) m_engine->setDndPaused(paused);
  }
  Q_SCRIPTABLE void toggleDnd() {
    if (m_engine) m_engine->setDndPaused(!m_engine->dndPaused());
  }
  Q_SCRIPTABLE void showCompanion() {
    if (m_engine) m_engine->requestShowCompanion();
  }
  Q_SCRIPTABLE void reloadConfig() {
    if (m_engine) m_engine->reloadConfigFromDisk();
  }
  Q_SCRIPTABLE QVariantMap liveState() const {
    return m_engine ? m_engine->liveStateSnapshot() : QVariantMap();
  }
  Q_SCRIPTABLE void togglePomodoro() {
    if (m_engine) m_engine->togglePomodoro();
  }
  Q_SCRIPTABLE void resetPomodoro() {
    if (m_engine) m_engine->resetPomodoro();
  }
  Q_SCRIPTABLE QString pomodoroStatus() const {
    return m_engine ? keytap::formatPomodoroStatus(*m_engine) : QStringLiteral("paused 25:00");
  }
  Q_SCRIPTABLE void rescanKeyboards() {
    if (m_engine) m_engine->requestRescanKeyboards();
  }
  Q_SCRIPTABLE void quit() {
    auto sessionBus = QDBusConnection::sessionBus();
    if (sessionBus.isConnected()) {
      QDBusInterface companion(
        QStringLiteral("org.kde.keytap.Companion"),
        QStringLiteral("/Companion"),
        QStringLiteral("org.kde.keytap.Companion"),
        sessionBus
      );
      if (companion.isValid()) {
        companion.call(QStringLiteral("closeWindow"));
      }
    }
    QCoreApplication::quit();
  }

private:
  GamificationEngine* m_engine = nullptr;
};
