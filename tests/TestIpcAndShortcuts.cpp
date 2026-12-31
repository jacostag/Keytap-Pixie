// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest/QtTest>
#include <QAction>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QKeySequence>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>

#include "GamificationEngine.hpp"
#include "GlobalShortcuts.hpp"
#include "IpcControl.hpp"
#include "KeytapDBusBridge.hpp"

class TestIpcAndShortcuts : public QObject {
  Q_OBJECT

private:
  QTemporaryDir m_tempDir;

private Q_SLOTS:
  void initTestCase() {
    QVERIFY(m_tempDir.isValid());
    qputenv("XDG_CONFIG_HOME", (m_tempDir.path() + QStringLiteral("/cfg")).toUtf8());
    qputenv("XDG_DATA_HOME", (m_tempDir.path() + QStringLiteral("/data")).toUtf8());
  }

  void testLiveDBusIpcRoundTrip() {
    auto sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected()) {
      QSKIP("No D-Bus session bus available (run under dbus-run-session)");
    }

    GamificationEngine engine;
    engine.setOverlayVisible(true);
    engine.setDndPaused(false);

    KeytapDBusBridge bridge(&engine);
    const QString serviceName = QStringLiteral("org.kde.keytap.TestIpc%1").arg(QCoreApplication::applicationPid());
    QVERIFY(sessionBus.registerService(serviceName));
    QVERIFY(sessionBus.registerObject(
      QStringLiteral("/UI"), &bridge, QDBusConnection::ExportScriptableSlots
    ));

    auto runCli = [&](const QStringList& args, QString& outBuf, QString& errBuf) -> int {
      QCommandLineParser parser;
      parser.addOptions({
        {QStringLiteral("companion"), QStringLiteral("Open Companion.")},
        {QStringLiteral("show"), QStringLiteral("Show overlay.")},
        {QStringLiteral("hide"), QStringLiteral("Hide overlay.")},
        {QStringLiteral("toggle"), QStringLiteral("Toggle overlay.")},
        {QStringLiteral("dnd"), QStringLiteral("DND mode."), QStringLiteral("mode")},
        {QStringLiteral("pomodoro"), QStringLiteral("Pomodoro action."), QStringLiteral("action")},
        {QStringLiteral("quit"), QStringLiteral("Quit.")},
      });
      if (!parser.parse(args)) {
        return -1;
      }
      keytap::IpcRequest req;
      QString parseErr;
      if (!keytap::parseIpcRequest(parser, req, parseErr)) {
        errBuf = parseErr;
        return -2;
      }

      // Run client D-Bus call on a worker thread so the main thread's Qt event loop
      // dispatches the incoming KeytapDBusBridge slot synchronously.
      int rc = -1;
      QEventLoop waitLoop;
      QThread* worker = QThread::create([&]() {
        QTextStream outStream(&outBuf);
        QTextStream errStream(&errBuf);
        rc = keytap::executeIpcRequest(req, serviceName, outStream, errStream);
      });
      connect(worker, &QThread::finished, &waitLoop, &QEventLoop::quit);
      worker->start();
      waitLoop.exec();
      worker->wait();
      delete worker;
      return rc;
    };

    QString out, err;

    // --hide
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--hide")}, out, err), 0);
    QVERIFY(err.isEmpty());
    QVERIFY(!engine.overlayVisible());

    // --show
    out.clear(); err.clear();
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--show")}, out, err), 0);
    QVERIFY(err.isEmpty());
    QVERIFY(engine.overlayVisible());

    // --toggle
    out.clear(); err.clear();
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--toggle")}, out, err), 0);
    QVERIFY(!engine.overlayVisible());
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--toggle")}, out, err), 0);
    QVERIFY(engine.overlayVisible());

    // --dnd on / off / toggle
    out.clear(); err.clear();
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--dnd"), QStringLiteral("on")}, out, err), 0);
    QVERIFY(engine.dndPaused());
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--dnd"), QStringLiteral("off")}, out, err), 0);
    QVERIFY(!engine.dndPaused());
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--dnd"), QStringLiteral("toggle")}, out, err), 0);
    QVERIFY(engine.dndPaused());

    // --pomodoro toggle / status / reset
    out.clear(); err.clear();
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--pomodoro"), QStringLiteral("toggle")}, out, err), 0);
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--pomodoro"), QStringLiteral("status")}, out, err), 0);
    QVERIFY(out.trimmed().startsWith(QStringLiteral("running ")));

    out.clear(); err.clear();
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--pomodoro"), QStringLiteral("reset")}, out, err), 0);
    QCOMPARE(runCli({QStringLiteral("keytap-ui"), QStringLiteral("--pomodoro"), QStringLiteral("status")}, out, err), 0);
    QCOMPARE(out.trimmed(), QStringLiteral("paused 25:00"));

    sessionBus.unregisterObject(QStringLiteral("/UI"));
    sessionBus.unregisterService(serviceName);
  }

  void testGlobalShortcutsLifecycle() {
    GamificationEngine engine;
    engine.setOverlayVisible(true);
    engine.resetPomodoro();

    GlobalShortcuts shortcuts(&engine);

    auto* toggleOverlayAction = shortcuts.findChild<QAction*>(QStringLiteral("toggle-floating-widget"));
    auto* togglePomodoroAction = shortcuts.findChild<QAction*>(QStringLiteral("toggle-pomodoro"));
    QVERIFY(toggleOverlayAction != nullptr);
    QVERIFY(togglePomodoroAction != nullptr);

    toggleOverlayAction->trigger();
    QVERIFY(!engine.overlayVisible());
    toggleOverlayAction->trigger();
    QVERIFY(engine.overlayVisible());

    QVERIFY(!engine.pomodoroRunning());
    togglePomodoroAction->trigger();
    QVERIFY(engine.pomodoroRunning());

    engine.setToggleWidgetShortcut(QKeySequence(QStringLiteral("Meta+Shift+K")));
    engine.setPomodoroShortcut(QKeySequence(QStringLiteral("Meta+Shift+P")));
    engine.setToggleWidgetShortcut(QKeySequence());
    engine.setPomodoroShortcut(QKeySequence());
  }
};

QTEST_MAIN(TestIpcAndShortcuts)
#include "TestIpcAndShortcuts.moc"
