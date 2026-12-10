// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <KConfigGroup>
#include <KSharedConfig>

#include "GamificationEngine.hpp"
#include "SpriteSheetProvider.hpp"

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
    QVERIFY(engine.propSparkleActive());

    engine.interactDeskProp(QStringLiteral("mug"));
    QVERIFY(engine.steamBoostActive());
  }
};

QTEST_MAIN(TestGamificationEngine)
#include "TestGamificationEngine.moc"
