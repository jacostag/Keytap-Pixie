// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <KConfigGroup>
#include <KSharedConfig>

#include "ClockMath.hpp"
#include "GamificationEngine.hpp"
#include "IpcControl.hpp"
#include "KeyPulseMonitor.hpp"
#include "SceneLayout.hpp"
#include "SpriteSheetProvider.hpp"
#include "UpdateChecker.hpp"
#include <QFile>
#include <QSignalSpy>
#include <linux/input-event-codes.h>
#include <unistd.h>

namespace {

static QImage renderSheet(GamificationEngine& e) {
  SpriteSheetProvider provider(&e);
  QSize sz;
  return provider.requestImage(QStringLiteral("sheet"), &sz, QSize());
}

static bool cellRegionDiffers(const QImage& a, const QImage& b, int row, int col, const QRect& grid) {
  const int baseAx = col * 88 * 3;
  const int baseAy = row * 64 * 3;
  for (int gy = grid.y(); gy < grid.y() + grid.height(); ++gy) {
    for (int gx = grid.x(); gx < grid.x() + grid.width(); ++gx) {
      const int px = baseAx + gx * 3 + 1;
      const int py = baseAy + gy * 3 + 1;
      if (a.pixel(px, py) != b.pixel(px, py)) {
        return true;
      }
    }
  }
  return false;
}

static bool framesDiffer(const QImage& img, int row, int colA, int colB, const QRect& grid) {
  const int baseAx = colA * 88 * 3;
  const int baseBx = colB * 88 * 3;
  const int baseY = row * 64 * 3;
  for (int gy = grid.y(); gy < grid.y() + grid.height(); ++gy) {
    for (int gx = grid.x(); gx < grid.x() + grid.width(); ++gx) {
      const int py = baseY + gy * 3 + 1;
      if (img.pixel(baseAx + gx * 3 + 1, py) != img.pixel(baseBx + gx * 3 + 1, py)) {
        return true;
      }
    }
  }
  return false;
}

} // namespace

class TestGamificationEngine : public QObject {
  Q_OBJECT

private:
  QTemporaryDir m_tempDir;

private Q_SLOTS:
  void initTestCase() {
    QVERIFY(m_tempDir.isValid());
    qputenv("XDG_CONFIG_HOME", (m_tempDir.path() + QStringLiteral("/cfg")).toUtf8());
    qputenv("XDG_DATA_HOME", (m_tempDir.path() + QStringLiteral("/data")).toUtf8());
  }

  void testKeystrokesAndComboMultipliers() {
    GamificationEngine engine;
    QCOMPARE(engine.todayKeystrokes(), 0ULL);
    QCOMPARE(engine.comboMultiplier(), 1.0);

    engine.onKeyPulseBatch(25, 80.0);
    QCOMPARE(engine.todayKeystrokes(), 25ULL);
    QCOMPARE(engine.totalKeystrokes(), 25ULL);
    QCOMPARE(engine.comboMultiplier(), 1.5);
    QCOMPARE(engine.speedTierLabel(), QStringLiteral("Steady"));

    engine.onKeyPulseBatch(40, 180.0);
    QCOMPARE(engine.comboMultiplier(), 2.0);
    QCOMPARE(engine.speedTierLabel(), QStringLiteral("Flow"));

    engine.onKeyPulseBatch(60, 310.0);
    QCOMPARE(engine.comboMultiplier(), 3.0);
    QCOMPARE(engine.speedTierLabel(), QStringLiteral("Overdrive"));
    QVERIFY(engine.peakKpm() >= 310.0);
  }

  void testSpecialThemePacksIncludingSpaceAndSynthwave() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);

    engine.equipPack(QStringLiteral("pirate"));
    QCOMPARE(engine.equippedCharacterId(), QStringLiteral("pixel_pirate"));
    QCOMPARE(engine.equippedWallId(), QStringLiteral("cabin_planks"));
    QCOMPARE(engine.equippedFloorId(), QStringLiteral("teak_deck"));
    QCOMPARE(engine.equippedWallClockId(), QStringLiteral("ships_wheel_clock"));

    engine.equipPack(QStringLiteral("space_station"));
    QCOMPARE(engine.equippedCharacterId(), QStringLiteral("astronaut"));
    QCOMPARE(engine.equippedMascotId(), QStringLiteral("mini_rover"));
    QCOMPARE(engine.equippedWallId(), QStringLiteral("metallic_cabin"));
    QCOMPARE(engine.equippedFloorId(), QStringLiteral("station_grating"));

    engine.equipPack(QStringLiteral("synthwave"));
    QCOMPARE(engine.equippedCharacterId(), QStringLiteral("neon_rider"));
    QCOMPARE(engine.equippedMascotId(), QStringLiteral("neon_cat"));
    QCOMPARE(engine.equippedWallId(), QStringLiteral("laser_grid_wall"));
    QCOMPARE(engine.equippedFloorId(), QStringLiteral("laser_grid_floor"));

    // Verify SpriteSheetProvider renders both sheet and roaming mascot strip without null images
    SpriteSheetProvider provider(&engine);
    QSize sz;
    const QImage sheet = provider.requestImage(QStringLiteral("sheet"), &sz, QSize());
    const QImage mascot = provider.requestImage(QStringLiteral("mascot"), &sz, QSize());
    QVERIFY(!sheet.isNull());
    QVERIFY(!mascot.isNull());
    QCOMPARE(sheet.width(), 88 * 4 * 3);
    QCOMPARE(mascot.width(), 32 * 4 * 3);
  }

  void testPresetsAndOnboardingPersistence() {
    {
      GamificationEngine engine;
      engine.setPreviewAllUnlocks(true);
      engine.equipPack(QStringLiteral("space_station"));
      engine.saveCurrentPreset(QStringLiteral("Orbit Test"));
      QVERIFY(!engine.savedPresetsModel().isEmpty());

      QVERIFY(!engine.onboardingDismissed());
      engine.dismissOnboarding();
      QVERIFY(engine.onboardingDismissed());

      engine.setCounterColorHex(QStringLiteral("#FACC15"));
      engine.setStatusColorHex(QStringLiteral("#38BDF8"));
      engine.setMascotRoaming(true);
      engine.snapToCorner(QStringLiteral("top-left"), 1920, 1080, 304, 344);
      QVERIFY(engine.widgetMarginRight() > 1000);
      QVERIFY(engine.widgetMarginBottom() > 500);
    }

    // Re-open engine to verify KConfig + presets JSON persistence
    GamificationEngine reloaded;
    QVERIFY(reloaded.onboardingDismissed());
    QCOMPARE(reloaded.counterColorHex(), QStringLiteral("#FACC15"));
    QCOMPARE(reloaded.statusColorHex(), QStringLiteral("#38BDF8"));
    QVERIFY(reloaded.mascotRoaming());
    QVERIFY(!reloaded.savedPresetsModel().isEmpty());
  }

  void testFullscreenDndAndInteractiveProps() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.setOverlayVisible(true);
    QVERIFY(engine.effectiveOverlayVisible());

    engine.setDndPaused(true);
    QVERIFY(!engine.effectiveOverlayVisible());
    engine.setDndPaused(false);
    QVERIFY(engine.effectiveOverlayVisible());

    const QString beforeAnim = engine.equippedScreenAnimId();
    engine.interactDeskProp(QStringLiteral("monitor"));
    QVERIFY(engine.equippedScreenAnimId() != beforeAnim);
    QVERIFY(!engine.propSparkleActive());

    // Repeated monitor clicks always pick a different animation and never show sparkle
    for (int i = 0; i < 6; ++i) {
      const QString prev = engine.equippedScreenAnimId();
      engine.interactDeskProp(QStringLiteral("monitor"));
      QVERIFY(engine.equippedScreenAnimId() != prev);
      QVERIFY(!engine.propSparkleActive());
    }

    engine.interactDeskProp(QStringLiteral("mug"));
    QVERIFY(engine.steamBoostActive());
    QVERIFY(!engine.propSparkleActive());
  }

  void testApproxClockHands() {
    using keytap::approxClockHands;
    auto d = [](int h, int m) {
      const auto c = approxClockHands(QTime(h, m));
      return qMakePair(c.hourDir, c.minuteDir);
    };
    // Cardinals (0=N, 2=E, 4=S, 6=W)
    QCOMPARE(d(0, 0), qMakePair(0, 0));
    QCOMPARE(d(3, 0), qMakePair(2, 0));
    QCOMPARE(d(6, 30), qMakePair(4, 4));
    QCOMPARE(d(9, 0), qMakePair(6, 0));
    QCOMPARE(d(9, 44), qMakePair(6, 6));
    QCOMPARE(d(9, 45), qMakePair(7, 6)); // 9:45 is halfway from 9:00 to 10:30 -> NW hour, W minute
    // Diagonals (1=NE, 3=SE, 5=SW, 7=NW)
    QCOMPARE(d(1, 30), qMakePair(1, 4));
    QCOMPARE(d(4, 22), qMakePair(3, 3));
    QCOMPARE(d(7, 37), qMakePair(5, 5));
    QCOMPARE(d(10, 52), qMakePair(7, 7));
    QCOMPARE(d(20, 12), qMakePair(5, 2)); // 8:12 -> SW hour, E minute
    QCOMPARE(d(20, 15), qMakePair(6, 2)); // 8:15 -> W hour, E minute
    // Minute 7.5-minute sector boundaries & midnight wrap-around
    QCOMPARE(d(12, 3), qMakePair(0, 0));
    QCOMPARE(d(12, 4), qMakePair(0, 1));
    QCOMPARE(d(12, 11), qMakePair(0, 1));
    QCOMPARE(d(12, 12), qMakePair(0, 2));
    QCOMPARE(d(23, 56), qMakePair(0, 7));
    QCOMPARE(d(23, 57), qMakePair(0, 0));
    // Hour 1.5-hour (90-min) sector boundaries
    QCOMPARE(d(12, 44), qMakePair(0, 6));
    QCOMPARE(d(12, 45), qMakePair(1, 6));
    QCOMPARE(d(11, 14), qMakePair(7, 2));
    QCOMPARE(d(11, 15), qMakePair(0, 2));
    // All 6 analog clocks recognized; digital/none excluded
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("classic_round")));
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("cuckoo_clock")));
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("neon_ring")));
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("cat_pendulum")));
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("ships_wheel_clock")));
    QVERIFY(keytap::isAnalogWallClock(QStringLiteral("synth_clock")));
    QVERIFY(!keytap::isAnalogWallClock(QStringLiteral("digital_led")));
    QVERIFY(!keytap::isAnalogWallClock(QStringLiteral("orbital_clock")));
    QVERIFY(!keytap::isAnalogWallClock(QStringLiteral("none")));
  }

  void testClockRefreshBumpsSpriteOnlyOnSectorChange() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectWallClock(QStringLiteral("classic_round"));
    engine.refreshClockIfNeeded(QTime(3, 0));
    QSignalSpy spy(&engine, &GamificationEngine::spriteRevisionChanged);
    engine.refreshClockIfNeeded(QTime(3, 3));   // same {2,0}
    QCOMPARE(spy.count(), 0);
    engine.refreshClockIfNeeded(QTime(3, 4));   // {2,1} (NE minute sector)
    QCOMPARE(spy.count(), 1);
    engine.refreshClockIfNeeded(QTime(3, 11));  // same {2,1}
    QCOMPARE(spy.count(), 1);
    engine.refreshClockIfNeeded(QTime(3, 12));  // {2,2} (E minute sector)
    QCOMPARE(spy.count(), 2);
    engine.selectWallClock(QStringLiteral("digital_led"));
    spy.clear();
    engine.refreshClockIfNeeded(QTime(9, 0));
    QCOMPARE(spy.count(), 0);
  }

  void testSceneHitTesting() {
    using keytap::hitTestScene;
    using keytap::SceneHitInput;
    for (bool side : {true, false}) {
      const int off = side ? 24 : 12;
      const QString bg = side ? QStringLiteral("city_window") : QStringLiteral("none");
      const SceneHitInput withMug{
        side, true, QStringLiteral("black"),
        {QStringLiteral("coffee_mug"), QStringLiteral("desk_printer"), QStringLiteral("dual_monitor")},
        QStringLiteral("classic_round"), bg, true, QStringLiteral("corgi_pup"), false
      };
      const SceneHitInput emptyDesk{
        side, false, QStringLiteral("black"),
        {QStringLiteral("desk_mat"), QStringLiteral("mech_keyboard"), QStringLiteral("rgb_strip"), QStringLiteral("party_set")},
        QStringLiteral("none"), QStringLiteral("none"), true, QStringLiteral("corgi_pup"), false
      };

      // Coffee mug (untouched priority & exact bounds)
      QCOMPARE(hitTestScene(off + 15, 36, withMug), QStringLiteral("mug"));
      QCOMPARE(hitTestScene(off + 11.5, 36, withMug), QStringLiteral("mug"));     // handle
      QVERIFY(hitTestScene(off + 21, 36, withMug) != QStringLiteral("mug"));      // right of mug
      QVERIFY(hitTestScene(off + 15, 28, withMug) != QStringLiteral("mug"));      // above steam

      // No phantom accessory hit when desk spot is empty or only flat/worn items equipped
      QCOMPARE(hitTestScene(off + 15, 36, emptyDesk), QString());
      QCOMPARE(hitTestScene(off + 8, 35, emptyDesk), QString());

      // Foreground accessory (desk_printer) beats monitor/dual_monitor behind it
      QCOMPARE(hitTestScene(off + 57, 35, withMug), QStringLiteral("desk_printer"));
      // Main monitor beats dual_monitor where they overlap; exposed dual_monitor strip still hits
      QCOMPARE(hitTestScene(off + 45, 25, withMug), QStringLiteral("monitor"));
      QCOMPARE(hitTestScene(off + 58, 20, withMug), QStringLiteral("dual_monitor"));
      QCOMPARE(hitTestScene(off + 36, 25, withMug), QString());
      QCOMPARE(hitTestScene(off + 36, 25, SceneHitInput{
        side, true, QStringLiteral("ultrawide"), {}, QStringLiteral("none"), bg, true, QStringLiteral("corgi_pup"), false
      }), QStringLiteral("monitor"));

      // Wall clock & side background only hit when equipped
      QCOMPARE(hitTestScene(31, 10, withMug), QStringLiteral("wall_clock"));
      QCOMPARE(hitTestScene(31, 10, emptyDesk), QString());
      QCOMPARE(hitTestScene(10, 20, withMug), side ? QStringLiteral("background") : QString());

      // Floor mascot
      QCOMPARE(hitTestScene(40, 50, withMug), QStringLiteral("mascot"));
      QCOMPARE(hitTestScene(5, 10, emptyDesk), QString());
    }
  }

  void testAccessorySparkleRectAndFunctionalShortcuts() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectBackground(QStringLiteral("city_window"));
    engine.selectWallClock(QStringLiteral("classic_round"));
    if (!engine.equippedAccessories().contains(QStringLiteral("desk_printer"))) {
      engine.toggleAccessory(QStringLiteral("desk_printer"));
    }
    if (!engine.equippedAccessories().contains(QStringLiteral("desk_lamp"))) {
      engine.toggleAccessory(QStringLiteral("desk_lamp"));
    }

    // Clicking desk_printer places sparkle directly on top of the printer
    const QString printerZone = engine.hitTestScene(24 + 57, 35);
    QCOMPARE(printerZone, QStringLiteral("desk_printer"));
    engine.interactDeskProp(printerZone);
    QVERIFY(engine.propSparkleActive());
    QCOMPARE(engine.propSparkleRect(), QRectF(24 + 54, 31, 8, 11));

    // Clicking wall_clock moves sparkle on top of the clock
    const QString clockZone = engine.hitTestScene(31, 10);
    QCOMPARE(clockZone, QStringLiteral("wall_clock"));
    engine.interactDeskProp(clockZone);
    QVERIFY(engine.propSparkleActive());
    QCOMPARE(engine.propSparkleRect(), QRectF(26, 5, 11, 11));

    // Clicking a weather window cycles auto -> clear -> rain -> snow -> auto and positions sparkle
    engine.setWindowWeather(QStringLiteral("auto"));
    const QString bgZone = engine.hitTestScene(10, 20);
    QCOMPARE(bgZone, QStringLiteral("background"));
    engine.interactDeskProp(bgZone);
    QCOMPARE(engine.windowWeather(), QStringLiteral("clear"));
    QCOMPARE(engine.propSparkleRect(), QRectF(1, 6, 22, 34));
    engine.interactDeskProp(bgZone);
    QCOMPARE(engine.windowWeather(), QStringLiteral("rain"));
    engine.interactDeskProp(bgZone);
    QCOMPARE(engine.windowWeather(), QStringLiteral("snow"));
    engine.interactDeskProp(bgZone);
    QCOMPARE(engine.windowWeather(), QStringLiteral("auto"));

    // Non-weather side background (3D printer workbench) sparkles without altering weather
    engine.selectBackground(QStringLiteral("printer_workbench"));
    engine.interactDeskProp(QStringLiteral("background"));
    QCOMPARE(engine.windowWeather(), QStringLiteral("auto"));
    QCOMPARE(engine.propSparkleRect(), QRectF(1, 7, 22, 51));

    // Clicking desk_lamp toggles its warm glow beam and visibly updates the rendered sprite
    engine.setDeskLampOn(true);
    const QImage litSheet = renderSheet(engine);
    const QString lampZone = engine.hitTestScene(24 + 14, 19);
    QCOMPARE(lampZone, QStringLiteral("desk_lamp"));
    engine.interactDeskProp(lampZone);
    QVERIFY(!engine.deskLampOn());
    QCOMPARE(engine.propSparkleRect(), QRectF(24 + 11, 17, 8, 6));
    const QImage darkSheet = renderSheet(engine);
    QVERIFY(cellRegionDiffers(litSheet, darkSheet, 0, 0, QRect(24 + 8, 21, 13, 9)));
  }

  void testEngineMugHitFollowsSideBackground() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    if (!engine.equippedAccessories().contains(QStringLiteral("coffee_mug"))) {
      engine.toggleAccessory(QStringLiteral("coffee_mug"));
    }
    engine.selectBackground(QStringLiteral("none"));
    QCOMPARE(engine.mugRect(), QRectF(23, 30, 10, 10));
    QCOMPARE(engine.hitTestScene(27, 36), QStringLiteral("mug"));
    engine.selectBackground(QStringLiteral("city_window"));
    QCOMPARE(engine.mugRect(), QRectF(35, 30, 10, 10));
    QCOMPARE(engine.hitTestScene(39, 36), QStringLiteral("mug"));
  }

  void testPrinterWorkbenchBackgroundRendersAndAnimates() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectBackground(QStringLiteral("none"));
    const QImage plain = renderSheet(engine);
    engine.selectBackground(QStringLiteral("printer_workbench"));
    QCOMPARE(engine.equippedBackgroundId(), QStringLiteral("printer_workbench"));
    const QImage printer = renderSheet(engine);
    const QRect sideColumn(1, 6, 22, 52);
    QVERIFY(cellRegionDiffers(plain, printer, 0, 0, sideColumn));
    QVERIFY(framesDiffer(printer, 0, 0, 2, QRect(4, 13, 16, 20)));
  }

  void testDeskPrinterAccessoryRendersAndAnimates() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectBackground(QStringLiteral("none"));          // desk offset = 12
    if (engine.equippedAccessories().contains(QStringLiteral("desk_printer"))) {
      engine.toggleAccessory(QStringLiteral("desk_printer"));
    }
    const QImage without = renderSheet(engine);
    engine.toggleAccessory(QStringLiteral("desk_printer"));
    QVERIFY(engine.equippedAccessories().contains(QStringLiteral("desk_printer")));
    const QImage with = renderSheet(engine);
    const QRect printerRect(12 + 54, 31, 8, 12);
    QVERIFY(cellRegionDiffers(without, with, 1, 0, printerRect));
    QVERIFY(framesDiffer(with, 1, 0, 3, printerRect));
  }

  void testShortcutSettingsPersist() {
    {
      GamificationEngine engine;
      engine.setToggleWidgetShortcut(QKeySequence());
      engine.setPomodoroShortcut(QKeySequence());
      QSignalSpy spy(&engine, &GamificationEngine::shortcutsChanged);
      engine.setToggleWidgetShortcut(QKeySequence(QStringLiteral("Meta+Shift+K")));
      engine.setToggleWidgetShortcut(QKeySequence(QStringLiteral("Meta+Shift+K")));
      QCOMPARE(spy.count(), 1);
      engine.setPomodoroShortcut(QKeySequence(QStringLiteral("Meta+Shift+P")));
      QCOMPARE(spy.count(), 2);
    }
    {
      GamificationEngine reloaded;
      QCOMPARE(reloaded.toggleWidgetShortcut(), QKeySequence(QStringLiteral("Meta+Shift+K")));
      QCOMPARE(reloaded.pomodoroShortcut(), QKeySequence(QStringLiteral("Meta+Shift+P")));
      reloaded.setPomodoroShortcut(QKeySequence());
    }
    GamificationEngine cleared;
    QVERIFY(cleared.pomodoroShortcut().isEmpty());
  }

  void testToggleOverlayFlipsVisibility() {
    GamificationEngine engine;
    engine.setOverlayVisible(true);
    engine.toggleOverlay();
    QVERIFY(!engine.overlayVisible());
    engine.toggleOverlay();
    QVERIFY(engine.overlayVisible());
  }

  void testKeyPulseMonitorPrivacyFilterAndStatus() {
    QVERIFY(KeyPulseMonitor::isCountableKeyEvent(EV_KEY, KEY_A, 1));
    QVERIFY(KeyPulseMonitor::isCountableKeyEvent(EV_KEY, KEY_SPACE, 1));
    QVERIFY(!KeyPulseMonitor::isCountableKeyEvent(EV_KEY, KEY_A, 0));     // key up
    QVERIFY(!KeyPulseMonitor::isCountableKeyEvent(EV_KEY, KEY_A, 2));     // auto-repeat
    QVERIFY(!KeyPulseMonitor::isCountableKeyEvent(EV_KEY, BTN_LEFT, 1));  // mouse button
    QVERIFY(!KeyPulseMonitor::isCountableKeyEvent(EV_REL, KEY_A, 1));     // non-key event

    QTemporaryDir fakeInputDir;
    QVERIFY(fakeInputDir.isValid());
    KeyPulseMonitor monitor(fakeInputDir.path());
    QSignalSpy statusSpy(&monitor, &KeyPulseMonitor::statusChanged);

    QVERIFY(!monitor.start());
    QCOMPARE(monitor.keyboardCount(), 0);
    QVERIFY(!monitor.permissionDenied());
    QCOMPARE(statusSpy.count(), 1);

    // Create an unreadable event0 node to verify permissionDenied detection (non-root)
    const QString blockedPath = fakeInputDir.filePath(QStringLiteral("event0"));
    QFile f(blockedPath);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.close();
    QVERIFY(f.setPermissions(QFileDevice::Permissions{}));

    QVERIFY(!monitor.rescanKeyboards());
    QCOMPARE(monitor.keyboardCount(), 0);
    if (::geteuid() != 0) {
      QVERIFY(monitor.permissionDenied());
      QCOMPARE(statusSpy.count(), 2);
    }

    // Restore permissions so QTemporaryDir cleanup succeeds cleanly
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    monitor.stop();
  }

  void testInputStatusAndAutostartDesktopFile() {
    GamificationEngine engine;
    QSignalSpy statusSpy(&engine, &GamificationEngine::inputStatusChanged);
    QSignalSpy rescanSpy(&engine, &GamificationEngine::rescanKeyboardsRequested);

    engine.setInputStatus(0, true);
    QCOMPARE(engine.monitoredKeyboards(), 0);
    QVERIFY(engine.inputPermissionDenied());
    QCOMPARE(statusSpy.count(), 1);

    engine.requestRescanKeyboards();
    QCOMPARE(rescanSpy.count(), 1);

    engine.setInputStatus(2, false);
    QCOMPARE(engine.monitoredKeyboards(), 2);
    QVERIFY(!engine.inputPermissionDenied());
    QCOMPARE(statusSpy.count(), 2);

    engine.setAutostartEnabled(true);
    QVERIFY(engine.autostartEnabled());
    const QString desktopPath = m_tempDir.path() + QStringLiteral("/cfg/autostart/org.kde.keytap.desktop");
    QFile autostartFile(desktopPath);
    QVERIFY(autostartFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString content = QString::fromUtf8(autostartFile.readAll());
    QVERIFY(content.contains(QStringLiteral("Exec=keytap-ui")));
    QVERIFY(content.contains(QStringLiteral("Icon=org.kde.keytap")));
    autostartFile.close();

    engine.setAutostartEnabled(false);
    QVERIFY(!engine.autostartEnabled());
    QVERIFY(!QFile::exists(desktopPath));
  }

  void testSingleRowSpriteMatchesFullSheet() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.equipPack(QStringLiteral("space_station"));
    SpriteSheetProvider provider(&engine);

    QSize fullSz;
    const QImage fullSheet = provider.requestImage(QStringLiteral("sheet?1"), &fullSz, QSize());
    QCOMPARE(fullSz, QSize(1056, 1536));

    QSize rowSz;
    const QImage row2 = provider.requestImage(QStringLiteral("row/2?1"), &rowSz, QSize());
    QCOMPARE(rowSz, QSize(1056, 192));
    QCOMPARE(row2, fullSheet.copy(0, 2 * 192, 1056, 192));
  }

  void testCompanionModeSyncAndConfigReload() {
    GamificationEngine resident;
    resident.onKeyPulseBatch(42, 120.0);
    resident.setInputStatus(0, true);
    const quint64 residentKeysBefore = resident.todayKeystrokes();

    GamificationEngine companion;
    companion.setCompanionMode(true);
    QSignalSpy savedSpy(&companion, &GamificationEngine::externalConfigSaved);
    QSignalSpy pomoSpy(&companion, &GamificationEngine::pomodoroActionRequested);

    companion.setDailyGoal(7500);
    QCOMPARE(savedSpy.count(), 1);
    companion.selectMonitor(QStringLiteral("crt"));
    QVERIFY(savedSpy.count() >= 2);
    companion.togglePomodoro();
    QCOMPARE(pomoSpy.count(), 1);

    // Resident reloads config from disk without losing live keystroke totals
    resident.reloadConfigFromDisk();
    QCOMPARE(resident.dailyGoal(), 7500);
    QCOMPARE(resident.equippedMonitorId(), QStringLiteral("crt"));
    QCOMPARE(resident.todayKeystrokes(), residentKeysBefore);

    // Companion pulls live runtime snapshot from resident
    companion.applyRemoteLiveState(resident.liveStateSnapshot());
    QCOMPARE(companion.todayKeystrokes(), resident.todayKeystrokes());
    QVERIFY(companion.inputPermissionDenied());
  }

  void testNewMascotsAndStateReactiveBehavior() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectBackground(QStringLiteral("none"));
    engine.setMascotRoaming(false);

    // Every new mascot renders visibly and reacts differently across states (Idle vs Overdrive vs Snooze)
    const QStringList newMascots = {
      QStringLiteral("pixel_snake"),
      QStringLiteral("fish_bowl"),
      QStringLiteral("pixel_rat"),
      QStringLiteral("pixel_spider"),
    };
    engine.selectMascot(QStringLiteral("none"));
    const QImage noMascotSheet = renderSheet(engine);

    for (const QString& id : newMascots) {
      engine.selectMascot(id);
      QCOMPARE(engine.equippedMascotId(), id);
      const QImage sheet = renderSheet(engine);
      const QRect region = keytap::isDesktopMascot(id)
        ? QRect(12 + 44, 24, 18, 19)
        : QRect(12 + 10, 42, 46, 18);
      QVERIFY2(cellRegionDiffers(noMascotSheet, sheet, 0, 0, region), qPrintable(id));

      // State-reactive check: row 6 (Snoozing) differs from row 3 (Overdrive)
      const QImage idleCell = sheet.copy(0, 0 * 192, 264, 192);
      const QImage overdriveCell = sheet.copy(0, 3 * 192, 264, 192);
      const QImage snoozeCell = sheet.copy(0, 6 * 192, 264, 192);
      const QRect pxRect(region.x() * 3, region.y() * 3, region.width() * 3, region.height() * 3);
      QVERIFY2(overdriveCell.copy(pxRect) != snoozeCell.copy(pxRect), qPrintable(id));
      QVERIFY2(idleCell.copy(pxRect) != snoozeCell.copy(pxRect), qPrintable(id));

      // Roaming strip also reflects state row
      SpriteSheetProvider provider(&engine);
      QSize sz;
      const QImage stripOverdrive = provider.requestImage(QStringLiteral("mascot/3?1"), &sz, QSize());
      const QImage stripSnooze = provider.requestImage(QStringLiteral("mascot/6?1"), &sz, QSize());
      QCOMPARE(sz, QSize(384, 60));
      QVERIFY2(stripOverdrive != stripSnooze, qPrintable(id));
    }
  }

  void testDesktopCatsAndFishBowlPlacement() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);
    engine.selectBackground(QStringLiteral("none")); // desk offset = 12
    engine.setMascotRoaming(false);

    engine.selectMascot(QStringLiteral("none"));
    const QImage plain = renderSheet(engine);

    const QStringList cats = {
      QStringLiteral("floor_cat"),
      QStringLiteral("calico_cat"),
      QStringLiteral("orange_cat"),
      QStringLiteral("neon_cat"),
    };
    for (const QString& catId : cats) {
      engine.selectMascot(catId);
      QVERIFY(engine.mascotOnDesktop());
      QVERIFY(engine.mascotCanRoam());
      QCOMPARE(engine.hitTestScene(12 + 50, 34), QStringLiteral("mascot"));
      const QImage sheet = renderSheet(engine);
      // Cat renders on top of the desk (y=26..42), NOT on the floor (y=46..58)
      QVERIFY2(cellRegionDiffers(plain, sheet, 0, 0, QRect(12 + 42, 26, 20, 16)), qPrintable(catId));
      QVERIFY2(!cellRegionDiffers(plain, sheet, 0, 0, QRect(12 + 12, 46, 40, 13)), qPrintable(catId));
    }

    // Fish in Globe sits on top of the desk and stays stationary even with Mascot Roaming enabled
    engine.selectMascot(QStringLiteral("fish_bowl"));
    QVERIFY(engine.mascotOnDesktop());
    QVERIFY(!engine.mascotCanRoam());
    engine.setMascotRoaming(true);
    const QImage bowlRoaming = renderSheet(engine);
    QVERIFY(cellRegionDiffers(plain, bowlRoaming, 0, 0, QRect(12 + 45, 28, 14, 14)));
    QCOMPARE(engine.hitTestScene(12 + 51, 35), QStringLiteral("mascot"));
  }

  void testToggleOverlayClearsDndPause() {
    GamificationEngine engine;
    engine.setOverlayVisible(true);
    engine.setDndPaused(true);
    QVERIFY(!engine.effectiveOverlayVisible());

    // Left-clicking tray while paused/hidden immediately restores visibility and clears DND
    engine.toggleOverlay();
    QVERIFY(engine.overlayVisible());
    QVERIFY(!engine.dndPaused());
    QVERIFY(engine.effectiveOverlayVisible());

    // Left-clicking again hides/disables overlay
    engine.toggleOverlay();
    QVERIFY(!engine.overlayVisible());
    QVERIFY(!engine.effectiveOverlayVisible());
  }

  void testUpdateCheckerParsingAndState() {
    using keytap::compareVersions;
    using keytap::parseLatestReleaseJson;

    QVERIFY(compareVersions(QStringLiteral("v1.4.0"), QStringLiteral("1.3.2")) > 0);
    QVERIFY(compareVersions(QStringLiteral("1.3.2"), QStringLiteral("v1.3.2")) == 0);
    QVERIFY(compareVersions(QStringLiteral("1.3.1"), QStringLiteral("1.3.2")) < 0);
    QVERIFY(compareVersions(QStringLiteral("1.4.0"), QStringLiteral("1.4.0-rc1")) > 0);

    const auto parsed = parseLatestReleaseJson(QByteArrayLiteral(
      "{\"tag_name\":\"v9.9.9\",\"html_url\":\"https://github.com/jacostag/Keytap-Pixie/releases/tag/v9.9.9\"}"
    ));
    QVERIFY(parsed.valid);
    QCOMPARE(parsed.version, QStringLiteral("9.9.9"));
    QCOMPARE(parsed.releaseUrl, QStringLiteral("https://github.com/jacostag/Keytap-Pixie/releases/tag/v9.9.9"));

    // Untrusted non-GitHub URL falls back to official releases/latest page
    const auto fallback = parseLatestReleaseJson(QByteArrayLiteral(
      "{\"tag_name\":\"v2.0.0\",\"html_url\":\"http://example.com/phish\"}"
    ));
    QVERIFY(fallback.valid);
    QCOMPARE(fallback.releaseUrl, keytap::latestReleaseWebUrl());
    QVERIFY(!parseLatestReleaseJson(QByteArrayLiteral("not json")).valid);

    GamificationEngine engine;
    QVERIFY(!engine.appVersion().isEmpty());

    // Newer release sets updateAvailable + visible positive message
    engine.applyUpdateCheckPayload(QByteArrayLiteral(
      "{\"tag_name\":\"v99.0.0\",\"html_url\":\"https://github.com/jacostag/Keytap-Pixie/releases/tag/v99.0.0\"}"
    ));
    QVERIFY(engine.updateAvailable());
    QCOMPARE(engine.latestReleaseVersion(), QStringLiteral("99.0.0"));
    QCOMPARE(engine.latestReleaseUrl(), QStringLiteral("https://github.com/jacostag/Keytap-Pixie/releases/tag/v99.0.0"));
    QVERIFY(engine.updateMessageVisible());
    QCOMPARE(engine.updateMessageType(), QStringLiteral("positive"));

    // Dismissing the 5-second message hides the banner while preserving the release button
    engine.dismissUpdateMessage();
    QVERIFY(!engine.updateMessageVisible());
    QVERIFY(engine.updateAvailable());
    QCOMPARE(engine.latestReleaseVersion(), QStringLiteral("99.0.0"));

    // Up-to-date release clears updateAvailable and shows info message
    engine.applyUpdateCheckPayload(
      QStringLiteral("{\"tag_name\":\"v%1\",\"html_url\":\"https://github.com/jacostag/Keytap-Pixie/releases/tag/v%1\"}")
        .arg(engine.appVersion())
        .toUtf8()
    );
    QVERIFY(!engine.updateAvailable());
    QVERIFY(engine.updateMessageVisible());
    QCOMPARE(engine.updateMessageType(), QStringLiteral("info"));

    // Network error shows error message
    engine.applyUpdateCheckPayload(QByteArray(), QStringLiteral("Host not found"));
    QVERIFY(engine.updateMessageVisible());
    QCOMPARE(engine.updateMessageType(), QStringLiteral("error"));
    QVERIFY(engine.updateMessage().contains(QStringLiteral("Host not found")));
  }

  void testIpcCliParsingAndFailFast() {
    auto makeParser = [](const QStringList& args, QCommandLineParser& parser) {
      parser.addOptions({
        {QStringLiteral("companion"), QStringLiteral("Open Companion.")},
        {QStringLiteral("show"), QStringLiteral("Show overlay.")},
        {QStringLiteral("hide"), QStringLiteral("Hide overlay.")},
        {QStringLiteral("toggle"), QStringLiteral("Toggle overlay.")},
        {QStringLiteral("dnd"), QStringLiteral("DND mode."), QStringLiteral("mode")},
        {QStringLiteral("pomodoro"), QStringLiteral("Pomodoro action."), QStringLiteral("action")},
        {QStringLiteral("quit"), QStringLiteral("Quit.")},
      });
      QVERIFY(parser.parse(args));
    };

    keytap::IpcRequest req;
    QString err;

    // Valid flags
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--show"),
                  QStringLiteral("--dnd"), QStringLiteral("off"),
                  QStringLiteral("--pomodoro"), QStringLiteral("status")}, p);
      QVERIFY(keytap::parseIpcRequest(p, req, err));
      QVERIFY(req.hasAny());
      QCOMPARE(req.overlay, keytap::IpcRequest::OverlayOp::Show);
      QCOMPARE(req.dnd, keytap::IpcRequest::DndOp::Off);
      QCOMPARE(req.pomodoro, keytap::IpcRequest::PomodoroOp::Status);
      QVERIFY(!req.quit);
    }

    // Mutually exclusive overlay flags
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--show"), QStringLiteral("--hide")}, p);
      QVERIFY(!keytap::parseIpcRequest(p, req, err));
      QVERIFY(err.contains(QStringLiteral("mutually exclusive")));
    }

    // Companion cannot be combined with IPC flags
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--companion"), QStringLiteral("--toggle")}, p);
      QVERIFY(!keytap::parseIpcRequest(p, req, err));
      QVERIFY(err.contains(QStringLiteral("--companion")));
    }

    // Invalid --dnd / --pomodoro values
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--dnd"), QStringLiteral("bogus")}, p);
      QVERIFY(!keytap::parseIpcRequest(p, req, err));
      QVERIFY(err.contains(QStringLiteral("Invalid --dnd")));
    }
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--pomodoro"), QStringLiteral("bogus")}, p);
      QVERIFY(!keytap::parseIpcRequest(p, req, err));
      QVERIFY(err.contains(QStringLiteral("Invalid --pomodoro")));
    }

    // Fail-fast when no Keytap instance is running on D-Bus
    {
      QCommandLineParser p;
      makeParser({QStringLiteral("keytap-ui"), QStringLiteral("--toggle")}, p);
      QVERIFY(keytap::parseIpcRequest(p, req, err));
      QString outBuf;
      QString errBuf;
      QTextStream outStream(&outBuf);
      QTextStream errStream(&errBuf);
      const int rc = keytap::executeIpcRequest(
        req, QStringLiteral("org.kde.keytap.NonExistentTestService"), outStream, errStream
      );
      QCOMPARE(rc, 1);
      QVERIFY(outBuf.isEmpty());
      QVERIFY(!errBuf.isEmpty());
    }
  }

  void testIpcOverlayDndAndPomodoroFormatting() {
    GamificationEngine engine;
    engine.setOverlayVisible(false);
    engine.setDndPaused(true);
    engine.setOverlayVisible(true);
    QVERIFY(engine.overlayVisible());
    QVERIFY(engine.dndPaused());
    QVERIFY(!engine.effectiveOverlayVisible());

    engine.setDndPaused(false);
    QVERIFY(engine.effectiveOverlayVisible());

    QCOMPARE(keytap::formatPomodoroStatus(engine), QStringLiteral("paused 25:00"));
    engine.togglePomodoro();
    QCOMPARE(keytap::formatPomodoroStatus(engine), QStringLiteral("running 25:00"));
    engine.resetPomodoro();
    QCOMPARE(keytap::formatPomodoroStatus(engine), QStringLiteral("paused 25:00"));
  }
  void testAccessoryOverlapAutoReplace() {
    GamificationEngine engine;
    engine.setPreviewAllUnlocks(true);

    // crystal_ball (70 px²) and treasure_chest (100 px²) overlap by 70 px² -> auto-replace
    if (!engine.equippedAccessories().contains(QStringLiteral("crystal_ball"))) {
      engine.toggleAccessory(QStringLiteral("crystal_ball"));
    }
    engine.toggleAccessory(QStringLiteral("treasure_chest"));
    QVERIFY(engine.equippedAccessories().contains(QStringLiteral("treasure_chest")));
    QVERIFY(!engine.equippedAccessories().contains(QStringLiteral("crystal_ball")));

    // pomodoro_clock (42 px²) overlaps desk_printer (88 px²) by only 30 px² (< half of 88) -> allowed
    if (!engine.equippedAccessories().contains(QStringLiteral("desk_printer"))) {
      engine.toggleAccessory(QStringLiteral("desk_printer"));
    }
    if (!engine.equippedAccessories().contains(QStringLiteral("pomodoro_clock"))) {
      engine.toggleAccessory(QStringLiteral("pomodoro_clock"));
    }
    QVERIFY(engine.equippedAccessories().contains(QStringLiteral("desk_printer")));
    QVERIFY(engine.equippedAccessories().contains(QStringLiteral("pomodoro_clock")));
  }
};

QTEST_MAIN(TestGamificationEngine)
#include "TestGamificationEngine.moc"
