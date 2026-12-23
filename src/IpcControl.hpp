#pragma once

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QString>
#include <QTextStream>
#include <cstring>

#include "GamificationEngine.hpp"

namespace keytap {

inline bool shouldUseCoreAppForCli(int argc, char* argv[]) noexcept {
  for (int i = 1; i < argc; ++i) {
    const char* a = argv[i];
    if (!a) continue;
    if (std::strcmp(a, "-h") == 0
        || std::strcmp(a, "--help") == 0
        || std::strcmp(a, "--help-all") == 0
        || std::strcmp(a, "-v") == 0
        || std::strcmp(a, "--version") == 0
        || std::strcmp(a, "--show") == 0
        || std::strcmp(a, "--hide") == 0
        || std::strcmp(a, "--toggle") == 0
        || std::strcmp(a, "--dnd") == 0
        || std::strncmp(a, "--dnd=", 6) == 0
        || std::strcmp(a, "--pomodoro") == 0
        || std::strncmp(a, "--pomodoro=", 11) == 0
        || std::strcmp(a, "--quit") == 0) {
      return true;
    }
  }
  return false;
}

struct IpcRequest {
  enum class OverlayOp { None, Show, Hide, Toggle };
  enum class DndOp { None, On, Off, Toggle };
  enum class PomodoroOp { None, Toggle, Reset, Status };

  OverlayOp overlay = OverlayOp::None;
  DndOp dnd = DndOp::None;
  PomodoroOp pomodoro = PomodoroOp::None;
  bool quit = false;

  bool hasAny() const noexcept {
    return overlay != OverlayOp::None
        || dnd != DndOp::None
        || pomodoro != PomodoroOp::None
        || quit;
  }
};

inline QString formatPomodoroStatus(const GamificationEngine& engine) {
  const QString state = engine.pomodoroRunning()
    ? (engine.pomodoroOnBreak() ? QStringLiteral("break") : QStringLiteral("running"))
    : QStringLiteral("paused");
  return state + QLatin1Char(' ') + engine.pomodoroTimeText();
}

inline bool parseIpcRequest(const QCommandLineParser& parser, IpcRequest& out, QString& error) {
  out = IpcRequest{};
  const bool hasShow = parser.isSet(QStringLiteral("show"));
  const bool hasHide = parser.isSet(QStringLiteral("hide"));
  const bool hasToggle = parser.isSet(QStringLiteral("toggle"));
  const bool hasDnd = parser.isSet(QStringLiteral("dnd"));
  const bool hasPomodoro = parser.isSet(QStringLiteral("pomodoro"));
  const bool hasQuit = parser.isSet(QStringLiteral("quit"));

  if (!hasShow && !hasHide && !hasToggle && !hasDnd && !hasPomodoro && !hasQuit) {
    return true;
  }

  if (parser.isSet(QStringLiteral("companion"))) {
    error = QStringLiteral("--companion cannot be combined with IPC control flags.");
    return false;
  }

  const int overlayCount = (hasShow ? 1 : 0) + (hasHide ? 1 : 0) + (hasToggle ? 1 : 0);
  if (overlayCount > 1) {
    error = QStringLiteral("--show, --hide, and --toggle are mutually exclusive.");
    return false;
  }
  if (hasShow) out.overlay = IpcRequest::OverlayOp::Show;
  else if (hasHide) out.overlay = IpcRequest::OverlayOp::Hide;
  else if (hasToggle) out.overlay = IpcRequest::OverlayOp::Toggle;

  if (hasDnd) {
    const QString mode = parser.value(QStringLiteral("dnd")).trimmed().toLower();
    if (mode == QLatin1String("on")) out.dnd = IpcRequest::DndOp::On;
    else if (mode == QLatin1String("off")) out.dnd = IpcRequest::DndOp::Off;
    else if (mode == QLatin1String("toggle")) out.dnd = IpcRequest::DndOp::Toggle;
    else {
      error = QStringLiteral("Invalid --dnd mode '%1'. Expected: on, off, or toggle.").arg(mode);
      return false;
    }
  }

  if (hasPomodoro) {
    const QString action = parser.value(QStringLiteral("pomodoro")).trimmed().toLower();
    if (action == QLatin1String("toggle")) out.pomodoro = IpcRequest::PomodoroOp::Toggle;
    else if (action == QLatin1String("reset")) out.pomodoro = IpcRequest::PomodoroOp::Reset;
    else if (action == QLatin1String("status")) out.pomodoro = IpcRequest::PomodoroOp::Status;
    else {
      error = QStringLiteral("Invalid --pomodoro action '%1'. Expected: toggle, reset, or status.").arg(action);
      return false;
    }
  }

  out.quit = hasQuit;
  return true;
}

inline int executeIpcRequest(const IpcRequest& req, const QString& serviceName,
                             QTextStream& out, QTextStream& err) {
  auto sessionBus = QDBusConnection::sessionBus();
  if (!sessionBus.isConnected()) {
    err << "keytap-ui: Session D-Bus is not available.\n";
    return 1;
  }

  QDBusInterface iface(
    serviceName,
    QStringLiteral("/UI"),
    QStringLiteral("org.kde.keytap.UI"),
    sessionBus
  );
  if (!iface.isValid()) {
    err << "keytap-ui: Keytap is not running on session D-Bus (" << serviceName << ").\n";
    return 1;
  }

  auto checkReply = [&](const QDBusMessage& reply) -> bool {
    if (reply.type() == QDBusMessage::ErrorMessage) {
      err << "keytap-ui: D-Bus error: " << reply.errorMessage() << '\n';
      return false;
    }
    return true;
  };

  if (req.overlay == IpcRequest::OverlayOp::Show) {
    if (!checkReply(iface.call(QStringLiteral("setOverlayVisible"), true))) return 1;
  } else if (req.overlay == IpcRequest::OverlayOp::Hide) {
    if (!checkReply(iface.call(QStringLiteral("setOverlayVisible"), false))) return 1;
  } else if (req.overlay == IpcRequest::OverlayOp::Toggle) {
    if (!checkReply(iface.call(QStringLiteral("toggleOverlay")))) return 1;
  }

  if (req.dnd == IpcRequest::DndOp::On) {
    if (!checkReply(iface.call(QStringLiteral("setDndPaused"), true))) return 1;
  } else if (req.dnd == IpcRequest::DndOp::Off) {
    if (!checkReply(iface.call(QStringLiteral("setDndPaused"), false))) return 1;
  } else if (req.dnd == IpcRequest::DndOp::Toggle) {
    if (!checkReply(iface.call(QStringLiteral("toggleDnd")))) return 1;
  }

  if (req.pomodoro == IpcRequest::PomodoroOp::Toggle) {
    if (!checkReply(iface.call(QStringLiteral("togglePomodoro")))) return 1;
  } else if (req.pomodoro == IpcRequest::PomodoroOp::Reset) {
    if (!checkReply(iface.call(QStringLiteral("resetPomodoro")))) return 1;
  } else if (req.pomodoro == IpcRequest::PomodoroOp::Status) {
    const QDBusMessage reply = iface.call(QStringLiteral("pomodoroStatus"));
    if (!checkReply(reply)) return 1;
    if (!reply.arguments().isEmpty()) {
      out << reply.arguments().constFirst().toString() << '\n';
    }
  }

  if (req.quit) {
    if (!checkReply(iface.call(QStringLiteral("quit")))) return 1;
  }

  return 0;
}

} // namespace keytap
