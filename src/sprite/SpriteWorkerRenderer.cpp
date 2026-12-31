// SPDX-License-Identifier: GPL-3.0-or-later
#include "SpriteRenderCommon.hpp"
#include "CustomizationCatalog.hpp"
#include "SceneLayout.hpp"

#include <QDate>
#include <QTime>

namespace keytap::sprite {

// ---------------------------------------------------------------------------
// 2. Main 64x64 Desk & Character Frame
// ---------------------------------------------------------------------------
void drawWorkerFrame(QPainter& p, int rowIdx, int frame, const RenderConfig& cfg, int cellOx, int cellOy) {
  const auto& outfit = keytap::findOutfit(cfg.outfitId);
  const auto& desk = keytap::findDesktop(cfg.desktopId);
  const int f = ((frame % 4) + 4) % 4;
  const auto has = [&cfg](const char* id) {
    return cfg.accessories.contains(QString::fromLatin1(id));
  };

  const bool hasSideBg = !cfg.backgroundId.isEmpty() && cfg.backgroundId != QLatin1String("none");
  const int ox = cellOx + keytap::deskOffsetX(hasSideBg);
  const int oy = cellOy;

  // -1. Optional Room Wall & Floor (full width of cell)
  drawWall(p, cfg.wallId, f, cellOx, cellOy);
  drawFloor(p, cfg.floorId, f, cellOx, cellOy);

  // 0. Side Room Background & Wall Clock beside it
  if (hasSideBg) {
    drawSideBackground(p, cfg.backgroundId, cfg.windowWeather, f, cellOx, cellOy);
  }
  drawWallClock(p, cfg.wallClockId, f, cellOx, cellOy);

  QColor shirtColor(outfit.palette.shirt);
  QColor shirtShadow(outfit.palette.shirtShadow);
  if (!cfg.customColorHex.isEmpty() && QColor::isValidColorName(cfg.customColorHex)) {
    shirtColor = QColor(cfg.customColorHex);
    shirtShadow = shirtColor.darker(135);
  }
  const QColor collarColor(outfit.palette.collar);
  const QColor hairColor(outfit.palette.hair);
  const QColor hairHighlight(outfit.palette.hairHighlight);
  const QColor skinColor(outfit.palette.skin);
  const QColor skinShadow(outfit.palette.skinShadow);
  const QColor chairColor(outfit.palette.chair);

  const bool isIdle = (rowIdx == 0);
  const bool isFlow = (rowIdx == 2);
  const bool isOverdrive = (rowIdx == 3);
  const bool isLooking = (rowIdx == 4);
  const bool isStretching = (rowIdx == 5);
  const bool isSnoozing = (rowIdx == 6);
  const bool isWaking = (rowIdx == 7);
  const bool isTyping = (rowIdx == 1 || rowIdx == 2 || rowIdx == 3);

  int headBobY = 0;
  int lookShiftX = 0;
  if (isOverdrive) {
    headBobY = (f % 2 == 0) ? 0 : 1;
  } else if (isFlow) {
    headBobY = (f == 1 || f == 3) ? 1 : 0;
  } else if (isLooking) {
    lookShiftX = (f == 1) ? -2 : ((f == 3) ? 2 : 0);
  } else if (isStretching) {
    headBobY = (f == 1 || f == 2) ? -6 : -4;
  } else if (isSnoozing) {
    headBobY = (f % 2 == 0) ? 7 : 8;
  } else if (isWaking) {
    headBobY = (f == 0) ? -4 : ((f == 1) ? -2 : 0);
  }

  const bool isSipping = isIdle && f == 2 && (has("coffee_mug") || has("valentine_set"));
  const bool isBlinking = (isIdle && f == 3) || isSnoozing;

  // 1. Back-left props: Warm Architect Lamp & Mini Christmas Tree
  if (has("desk_lamp")) {
    box(p, 3, 36, 7, 4, QColor("#475569"), ox, oy);
    px(p, 6, 19, 2, 17, QColor("#64748B"), ox, oy);
    px(p, 6, 17, 9, 2, QColor("#64748B"), ox, oy);
    box(p, 12, 17, 7, 5, QColor("#94A3B8"), ox, oy);
    if (cfg.deskLampOn) {
      px(p, 13, 21, 5, 2, QColor("#FBBF24"), ox, oy);
      px(p, 10, 23, 10, 3, QColor(251, 191, 36, 55), ox, oy);
      px(p, 8, 26, 13, 4, QColor(251, 191, 36, 30), ox, oy);
    } else {
      px(p, 13, 21, 5, 2, QColor("#475569"), ox, oy);
    }
  }

  if (has("santa_set")) {
    // Detailed mini Christmas tree on far-left of desk
    box(p, 7, 36, 4, 4, QColor("#78350F"), ox, oy);
    box(p, 3, 31, 12, 6, QColor("#15803D"), ox, oy);
    box(p, 5, 26, 8, 6, QColor("#16A34A"), ox, oy);
    box(p, 7, 22, 4, 5, QColor("#22C55E"), ox, oy);
    px(p, 8, 19, 2, 3, QColor("#FACC15"), ox, oy); // star
    px(p, 7, 20, 4, 1, QColor("#FACC15"), ox, oy);
    // Twinkling ornaments
    px(p, (f % 2 == 0) ? 5 : 11, 33, 2, 2, QColor("#EF4444"), ox, oy);
    px(p, (f % 2 == 0) ? 10 : 7, 28, 2, 2, QColor("#38BDF8"), ox, oy);
    px(p, 8, 34, 2, 1, QColor("#FACC15"), ox, oy);
  }

  // 2. Office Chair Backrest
  if (cfg.characterId == QLatin1String("cozy_bot")) {
    box(p, 20, 28, 18, 12, QColor("#334155"), ox, oy);
    px(p, 22, 29, 14, 2, QColor("#38BDF8"), ox, oy);
  } else {
    box(p, 20, 24, 18, 16, chairColor, ox, oy);
    px(p, 22, 25, 14, 2, chairColor.lighter(135), ox, oy);
    px(p, 22, 27, 14, 1, kOutline, ox, oy);
  }

  // 3. Character Torso & Detailed Outfits
  const int torsoTop = 27 + (isStretching ? -5 : (isSnoozing ? 5 : headBobY));
  const int torsoH = isStretching ? 16 : (isSnoozing ? 8 : 13);
  box(p, 21, torsoTop, 16, torsoH, shirtColor, ox, oy);
  px(p, 22, torsoTop + 1, 3, torsoH - 2, shirtShadow, ox, oy);
  px(p, 33, torsoTop + 2, 3, qMax(1, torsoH - 3), shirtShadow, ox, oy);

  // Outfit-specific pixel details!
  if (cfg.outfitId == QLatin1String("slate") || cfg.outfitId == QLatin1String("breeze")) {
    // Crisp pointed white collar + button placket / tie
    px(p, 26, torsoTop + 1, 6, 3, collarColor, ox, oy);
    px(p, 28, torsoTop + 2, 2, torsoH - 4, shirtShadow.darker(115), ox, oy);
    px(p, 28, torsoTop + 4, 2, 1, collarColor, ox, oy);
    px(p, 28, torsoTop + 7, 2, 1, collarColor, ox, oy);
    if (cfg.outfitId == QLatin1String("breeze")) {
      px(p, 32, torsoTop + 5, 2, 1, QColor("#F8FAFC"), ox, oy); // pocket square
    }
  } else if (cfg.outfitId == QLatin1String("cardigan")) {
    // V-neck knit cardigan with inner shirt & buttons
    px(p, 27, torsoTop + 1, 4, 5, collarColor, ox, oy);
    px(p, 28, torsoTop + 6, 2, torsoH - 7, shirtShadow, ox, oy);
    px(p, 28, torsoTop + 7, 1, 1, QColor("#4A372B"), ox, oy);
    px(p, 28, torsoTop + 10, 1, 1, QColor("#4A372B"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("hoodie")) {
    // Hood rim + white drawstrings
    px(p, 24, torsoTop + 1, 10, 2, shirtShadow, ox, oy);
    px(p, 26, torsoTop + 3, 1, 5, QColor("#CBD5E1"), ox, oy);
    px(p, 31, torsoTop + 3, 1, 5, QColor("#CBD5E1"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("cozy_flannel")) {
    // Plaid flannel grid
    px(p, 26, torsoTop + 1, 6, 3, collarColor, ox, oy);
    for (int y = torsoTop + 4; y < torsoTop + torsoH - 1; y += 3) {
      px(p, 22, y, 14, 1, shirtShadow, ox, oy);
    }
    px(p, 25, torsoTop + 2, 1, torsoH - 3, shirtShadow, ox, oy);
    px(p, 31, torsoTop + 2, 1, torsoH - 3, shirtShadow, ox, oy);
  } else if (cfg.outfitId == QLatin1String("cyber_neon")) {
    px(p, 25, torsoTop + 1, 8, 2, collarColor, ox, oy);
    px(p, 22, torsoTop + 2, 2, torsoH - 4, QColor("#22D3EE"), ox, oy);
    px(p, 34, torsoTop + 2, 2, torsoH - 4, QColor("#EC4899"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("holiday_sweater")) {
    // Red winter sweater with gold/green diamond knit band
    px(p, 25, torsoTop + 1, 8, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 22, torsoTop + 4, 14, 2, QColor("#FACC15"), ox, oy);
    for (int x = 23; x <= 33; x += 3) {
      px(p, x, torsoTop + 6, 2, 2, QColor("#22C55E"), ox, oy);
    }
  } else if (cfg.outfitId == QLatin1String("spooky_cloak")) {
    // High dramatic vampire/witch collar + glowing pumpkin clasp
    box(p, 19, torsoTop - 1, 3, torsoH, shirtShadow, ox, oy);
    box(p, 36, torsoTop - 1, 3, torsoH, shirtShadow, ox, oy);
    px(p, 27, torsoTop + 2, 4, 3, QColor("#F97316"), ox, oy);
    px(p, 28, torsoTop + 3, 2, 1, QColor("#FDE047"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("denim_jacket")) {
    px(p, 26, torsoTop + 1, 6, 3, collarColor, ox, oy);
    px(p, 28, torsoTop + 4, 2, torsoH - 5, shirtShadow, ox, oy);
    px(p, 24, torsoTop + 5, 3, 3, shirtShadow, ox, oy); // chest pocket
    px(p, 28, torsoTop + 5, 1, 1, QColor("#F59E0B"), ox, oy); // brass buttons
    px(p, 28, torsoTop + 8, 1, 1, QColor("#F59E0B"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("lab_coat")) {
    px(p, 26, torsoTop + 1, 6, torsoH - 2, collarColor, ox, oy); // teal inner shirt
    px(p, 25, torsoTop + 1, 2, 5, QColor("#E2E8F0"), ox, oy);    // lapels
    px(p, 31, torsoTop + 1, 2, 5, QColor("#E2E8F0"), ox, oy);
    px(p, 33, torsoTop + 5, 1, 3, QColor("#3B82F6"), ox, oy);    // pocket pen
  } else if (cfg.outfitId == QLatin1String("varsity_jacket")) {
    px(p, 22, torsoTop + 1, 3, torsoH - 2, collarColor, ox, oy); // cream contrast sleeves
    px(p, 33, torsoTop + 1, 3, torsoH - 2, collarColor, ox, oy);
    px(p, 27, torsoTop + 4, 3, 3, collarColor, ox, oy);          // varsity letter patch
  } else if (cfg.outfitId == QLatin1String("kimono_haori")) {
    px(p, 26, torsoTop + 1, 6, torsoH - 2, QColor("#F8FAFC"), ox, oy);
    px(p, 25, torsoTop + 1, 2, torsoH - 2, shirtShadow, ox, oy);
    px(p, 31, torsoTop + 1, 2, torsoH - 2, shirtShadow, ox, oy);
    px(p, 26, torsoTop + 5, 6, 1, collarColor, ox, oy); // gold haori cord
  } else if (cfg.outfitId == QLatin1String("tuxedo") || cfg.outfitId == QLatin1String("newyear_sparkle")) {
    px(p, 26, torsoTop + 1, 6, torsoH - 2, QColor("#F8FAFC"), ox, oy);
    px(p, 25, torsoTop + 1, 2, 6, collarColor, ox, oy); // lapels
    px(p, 31, torsoTop + 1, 2, 6, collarColor, ox, oy);
    px(p, 27, torsoTop + 2, 4, 2, cfg.outfitId == QLatin1String("tuxedo") ? QColor("#DC2626") : QColor("#FACC15"), ox, oy); // bow tie
  } else if (cfg.outfitId == QLatin1String("valentine_cardigan")) {
    px(p, 26, torsoTop + 1, 6, 2, collarColor, ox, oy);
    px(p, 26, torsoTop + 4, 2, 2, QColor("#FFFFFF"), ox, oy); // pixel heart
    px(p, 30, torsoTop + 4, 2, 2, QColor("#FFFFFF"), ox, oy);
    px(p, 27, torsoTop + 5, 4, 2, QColor("#FFFFFF"), ox, oy);
    px(p, 28, torsoTop + 7, 2, 1, QColor("#FFFFFF"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("lunar_silk")) {
    // Festive crimson silk tunic with gold Mandarin collar & frog-knot buttons
    px(p, 25, torsoTop, 8, 2, collarColor, ox, oy);
    px(p, 28, torsoTop + 2, 2, torsoH - 3, shirtShadow, ox, oy);
    px(p, 26, torsoTop + 3, 6, 1, collarColor, ox, oy);
    px(p, 26, torsoTop + 6, 6, 1, collarColor, ox, oy);
    px(p, 26, torsoTop + 9, 6, 1, collarColor, ox, oy);
  } else if (cfg.outfitId == QLatin1String("stpatricks_vest")) {
    px(p, 26, torsoTop + 1, 6, 3, QColor("#F8FAFC"), ox, oy);
    px(p, 28, torsoTop + 4, 2, torsoH - 5, collarColor, ox, oy);
    px(p, 24, torsoTop + 5, 2, 2, QColor("#4ADE80"), ox, oy); // shamrock
  } else if (cfg.outfitId == QLatin1String("summer_hawaiian")) {
    px(p, 26, torsoTop + 1, 6, 2, collarColor, ox, oy);
    px(p, 23, torsoTop + 4, 2, 2, QColor("#FDE047"), ox, oy); // tropical flowers
    px(p, 31, torsoTop + 3, 2, 2, QColor("#FB7185"), ox, oy);
    px(p, 27, torsoTop + 7, 2, 2, QColor("#FEF08A"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("dev_bomber")) {
    px(p, 26, torsoTop + 1, 6, 2, QColor("#1E293B"), ox, oy);
    px(p, 28, torsoTop + 2, 2, torsoH - 3, QColor("#64748B"), ox, oy); // zipper
    px(p, 32, torsoTop + 4, 2, 2, collarColor, ox, oy); // glowing chest badge
  } else if (cfg.outfitId == QLatin1String("shiba_bandana")) {
    px(p, 24, torsoTop + 1, 10, 3, collarColor, ox, oy); // red triangle bandana
    px(p, 27, torsoTop + 4, 4, 2, collarColor, ox, oy);
  } else if (cfg.outfitId == QLatin1String("cat_bell_sweater")) {
    px(p, 24, torsoTop + 1, 10, 2, QColor("#DC2626"), ox, oy); // red cat collar
    px(p, 28, torsoTop + 3, 2, 2, collarColor, ox, oy);        // golden bell!
  } else if (cfg.outfitId == QLatin1String("shinobi_gi")) {
    px(p, 25, torsoTop + 1, 8, 3, shirtShadow, ox, oy);
    px(p, 22, torsoTop + 6, 14, 2, collarColor, ox, oy); // crimson obi sash
    px(p, 27, torsoTop + 2, 4, 4, QColor("#3F3F46"), ox, oy); // mesh undershirt
  } else if (cfg.outfitId == QLatin1String("mech_chassis")) {
    px(p, 23, torsoTop + 2, 12, torsoH - 4, shirtShadow, ox, oy);
    box(p, 27, torsoTop + 3, 4, 4, collarColor, ox, oy); // glowing cyan core
  } else if (cfg.outfitId == QLatin1String("eva_spacesuit")) {
    box(p, 25, torsoTop + 3, 8, 5, QColor("#E2E8F0"), ox, oy); // chest life-support pack
    px(p, 26, torsoTop + 4, 2, 2, QColor("#EF4444"), ox, oy);
    px(p, 29, torsoTop + 4, 3, 2, collarColor, ox, oy);
  } else if (cfg.outfitId == QLatin1String("frog_overalls")) {
    px(p, 22, torsoTop + 1, 14, 3, collarColor, ox, oy); // sunny yellow tee
    px(p, 24, torsoTop + 1, 2, 4, shirtColor, ox, oy);   // overall straps
    px(p, 32, torsoTop + 1, 2, 4, shirtColor, ox, oy);
    px(p, 24, torsoTop + 4, 1, 1, QColor("#FDE047"), ox, oy); // buttons
    px(p, 33, torsoTop + 4, 1, 1, QColor("#FDE047"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("plate_armor")) {
    box(p, 19, torsoTop, 4, 5, QColor("#94A3B8"), ox, oy); // shoulder pauldrons
    box(p, 35, torsoTop, 4, 5, QColor("#94A3B8"), ox, oy);
    px(p, 27, torsoTop + 3, 4, 4, collarColor, ox, oy);    // golden crest
    px(p, 28, torsoTop + 2, 2, 6, collarColor, ox, oy);
  } else if (cfg.outfitId == QLatin1String("arcane_robe")) {
    px(p, 27, torsoTop + 1, 4, torsoH - 2, collarColor, ox, oy); // gold mystic trim
    px(p, 23, torsoTop + 5, 2, 2, QColor("#C084FC"), ox, oy);    // glowing rune
    px(p, 33, torsoTop + 5, 2, 2, QColor("#C084FC"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("cyber_trench")) {
    box(p, 20, torsoTop - 1, 3, 5, shirtShadow, ox, oy); // high cyber collar
    box(p, 35, torsoTop - 1, 3, 5, shirtShadow, ox, oy);
    px(p, 23, torsoTop + 3, 12, 1, collarColor, ox, oy);
    px(p, 23, torsoTop + 7, 12, 1, QColor("#F97316"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("bamboo_vest")) {
    px(p, 26, torsoTop + 1, 6, torsoH - 2, QColor("#F8FAFC"), ox, oy);
    px(p, 25, torsoTop + 1, 2, torsoH - 2, collarColor, ox, oy); // gold trim
    px(p, 31, torsoTop + 1, 2, torsoH - 2, collarColor, ox, oy);
  } else if (cfg.outfitId == QLatin1String("hero_suit")) {
    // Flowing red cape behind shoulders + golden chest shield emblem!
    box(p, 18, torsoTop, 4, torsoH, QColor("#DC2626"), ox, oy);
    box(p, 36, torsoTop, 4, torsoH, QColor("#DC2626"), ox, oy);
    px(p, 26, torsoTop + 2, 6, 4, collarColor, ox, oy); // golden shield
    px(p, 27, torsoTop + 3, 4, 2, QColor("#DC2626"), ox, oy);
    px(p, 22, torsoTop + torsoH - 3, 14, 2, collarColor, ox, oy); // utility belt
  } else if (cfg.outfitId == QLatin1String("elven_tunic")) {
    px(p, 26, torsoTop + 1, 6, 3, collarColor, ox, oy);
    px(p, 23, torsoTop + 1, 3, torsoH - 2, QColor("#78350F"), ox, oy); // leather ranger strap
    px(p, 28, torsoTop + 4, 2, torsoH - 5, collarColor, ox, oy);       // gold filigree
  } else if (cfg.outfitId == QLatin1String("vampire_cape")) {
    // High crimson-lined Dracula collar + Victorian vest
    box(p, 18, torsoTop - 3, 4, torsoH + 2, QColor("#7F1D1D"), ox, oy);
    box(p, 36, torsoTop - 3, 4, torsoH + 2, QColor("#7F1D1D"), ox, oy);
    px(p, 26, torsoTop + 1, 6, 5, QColor("#F8FAFC"), ox, oy); // ruffled cravat
    px(p, 28, torsoTop + 3, 2, 2, QColor("#DC2626"), ox, oy); // ruby broach
  }

  // 4. Character Head (Detailed 14x14 heads!)
  const int hx = lookShiftX;
  const int hy = headBobY;
  if (cfg.characterId == QLatin1String("desk_cat")) {
    const QColor fur("#E67E22");
    const QColor furDark("#BA5F13");
    const QColor muzzle("#FDEBD0");
    // Pointed cat ears
    box(p, 21 + hx, 10 + hy, 5, 5, fur, ox, oy);
    box(p, 32 + hx, 10 + hy, 5, 5, fur, ox, oy);
    px(p, 23 + hx, 12 + hy, 2, 2, QColor("#F472B6"), ox, oy);
    px(p, 33 + hx, 12 + hy, 2, 2, QColor("#F472B6"), ox, oy);
    // Rounded cat head
    box(p, 21 + hx, 13 + hy, 16, 13, fur, ox, oy);
    // Tabby forehead stripes
    px(p, 26 + hx, 14 + hy, 2, 3, furDark, ox, oy);
    px(p, 30 + hx, 14 + hy, 2, 3, furDark, ox, oy);
    // Cute muzzle & pink nose
    px(p, 25 + hx, 20 + hy, 8, 4, muzzle, ox, oy);
    px(p, 28 + hx, 20 + hy, 2, 2, QColor("#F472B6"), ox, oy);
    // Whiskers
    px(p, 19 + hx, 20 + hy, 3, 1, kOutline, ox, oy);
    px(p, 19 + hx, 22 + hy, 3, 1, kOutline, ox, oy);
    px(p, 36 + hx, 20 + hy, 3, 1, kOutline, ox, oy);
    px(p, 36 + hx, 22 + hy, 3, 1, kOutline, ox, oy);
    // Expressive eyes
    if (!isBlinking) {
      px(p, 24 + hx, 17 + hy, 3, 3, kOutline, ox, oy);
      px(p, 31 + hx, 17 + hy, 3, 3, kOutline, ox, oy);
      px(p, 25 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
      px(p, 32 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    } else {
      px(p, 24 + hx, 19 + hy, 3, 1, furDark, ox, oy);
      px(p, 31 + hx, 19 + hy, 3, 1, furDark, ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("cozy_bot")) {
    // Antenna
    px(p, 28 + hx, 6 + hy, 2, 6, QColor("#94A3B8"), ox, oy);
    box(p, 27 + hx, 4 + hy, 4, 4, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#F67400"), ox, oy);
    // CRT Chassis
    box(p, 21 + hx, 11 + hy, 16, 15, QColor("#94A3B8"), ox, oy);
    px(p, 22 + hx, 12 + hy, 14, 2, QColor("#E2E8F0"), ox, oy);
    box(p, 23 + hx, 14 + hy, 12, 10, QColor("#0F172A"), ox, oy);
    // Glowing LED face
    const QColor eyeCol = isOverdrive ? QColor("#F67400") : (isSnoozing ? QColor("#64748B") : QColor("#22D3EE"));
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 2, 3, eyeCol, ox, oy);
      px(p, 31 + hx, 17 + hy, 2, 3, eyeCol, ox, oy);
      px(p, 27 + hx, 21 + hy, 4, 1, eyeCol, ox, oy); // smile
    } else {
      px(p, 25 + hx, 19 + hy, 3, 1, eyeCol, ox, oy);
      px(p, 30 + hx, 19 + hy, 3, 1, eyeCol, ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("shiba_dev")) {
    const QColor coat("#F59E0B");
    const QColor cream("#FEF3C7");
    box(p, 21 + hx, 9 + hy, 5, 6, coat, ox, oy);
    box(p, 32 + hx, 9 + hy, 5, 6, coat, ox, oy);
    px(p, 23 + hx, 11 + hy, 2, 2, cream, ox, oy);
    px(p, 33 + hx, 11 + hy, 2, 2, cream, ox, oy);
    box(p, 21 + hx, 13 + hy, 16, 13, coat, ox, oy);
    px(p, 22 + hx, 19 + hy, 14, 6, cream, ox, oy); // fluffy cream cheeks
    px(p, 27 + hx, 20 + hy, 4, 2, kOutline, ox, oy); // nose
    px(p, 25 + hx, 15 + hy, 2, 1, cream, ox, oy); // shiba eyebrows!
    px(p, 31 + hx, 15 + hy, 2, 1, cream, ox, oy);
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 2, 2, kOutline, ox, oy);
      px(p, 31 + hx, 17 + hy, 2, 2, kOutline, ox, oy);
    } else {
      px(p, 25 + hx, 18 + hy, 2, 1, kOutline, ox, oy);
      px(p, 31 + hx, 18 + hy, 2, 1, kOutline, ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("pixel_ninja")) {
    box(p, 21 + hx, 10 + hy, 16, 16, QColor("#18181B"), ox, oy); // shinobi hood
    px(p, 23 + hx, 16 + hy, 12, 4, skinColor, ox, oy);          // eye slit
    px(p, 21 + hx, 13 + hy, 16, 3, QColor("#DC2626"), ox, oy);  // crimson headband
    px(p, 27 + hx, 13 + hy, 4, 3, QColor("#CBD5E1"), ox, oy);   // metal plate
    px(p, 17 + hx, 14 + hy + (f % 2), 4, 2, QColor("#DC2626"), ox, oy); // flowing headband tail
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 2, 2, kOutline, ox, oy);
      px(p, 31 + hx, 17 + hy, 2, 2, kOutline, ox, oy);
      px(p, 25 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
      px(p, 31 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("astronaut")) {
    box(p, 20 + hx, 9 + hy, 18, 17, QColor("#F8FAFC"), ox, oy); // helmet
    px(p, 22 + hx, 10 + hy, 14, 2, QColor("#FFFFFF"), ox, oy);
    box(p, 22 + hx, 13 + hy, 14, 10, QColor("#F59E0B"), ox, oy); // gold reflective visor
    px(p, 24 + hx, 14 + hy, 5, 3, QColor("#FEF08A"), ox, oy);    // visor glare
    px(p, 25 + hx, 19 + hy, 8, 3, QColor("#B45309"), ox, oy);
    box(p, 18 + hx, 15 + hy, 3, 5, QColor("#CBD5E1"), ox, oy);   // side comms
  } else if (cfg.characterId == QLatin1String("cozy_frog")) {
    const QColor frog("#22C55E");
    const QColor belly("#BBF7D0");
    // Big perched frog eyes
    box(p, 22 + hx, 10 + hy, 5, 6, frog, ox, oy);
    box(p, 31 + hx, 10 + hy, 5, 6, frog, ox, oy);
    px(p, 23 + hx, 11 + hy, 3, 3, QColor("#FFFFFF"), ox, oy);
    px(p, 32 + hx, 11 + hy, 3, 3, QColor("#FFFFFF"), ox, oy);
    if (!isBlinking) {
      px(p, 24 + hx, 12 + hy, 2, 2, kOutline, ox, oy);
      px(p, 33 + hx, 12 + hy, 2, 2, kOutline, ox, oy);
    }
    box(p, 20 + hx, 15 + hy, 18, 11, frog, ox, oy);
    px(p, 22 + hx, 21 + hy, 14, 4, belly, ox, oy);
    px(p, 22 + hx, 19 + hy, 3, 2, QColor("#F472B6"), ox, oy); // rosy cheeks
    px(p, 33 + hx, 19 + hy, 3, 2, QColor("#F472B6"), ox, oy);
    px(p, 26 + hx, 20 + hy, 6, 1, kOutline, ox, oy);          // wide frog smile
  } else if (cfg.characterId == QLatin1String("cyber_fox")) {
    const QColor fur("#DC2626");
    box(p, 20 + hx, 8 + hy, 6, 7, fur, ox, oy);
    box(p, 32 + hx, 8 + hy, 6, 7, fur, ox, oy);
    px(p, 22 + hx, 10 + hy, 2, 3, QColor("#F8FAFC"), ox, oy);
    px(p, 34 + hx, 10 + hy, 2, 3, QColor("#F8FAFC"), ox, oy);
    box(p, 21 + hx, 13 + hy, 16, 13, fur, ox, oy);
    px(p, 22 + hx, 20 + hy, 14, 5, QColor("#F8FAFC"), ox, oy); // white fox cheeks
    px(p, 28 + hx, 21 + hy, 2, 2, kOutline, ox, oy);
    // Glowing cyan cyber visor!
    box(p, 22 + hx, 16 + hy, 14, 4, QColor("#06B6D4"), ox, oy);
    px(p, 24 + hx, 17 + hy, 10, 1, QColor("#A5F3FC"), ox, oy);
  } else if (cfg.characterId == QLatin1String("pixel_knight")) {
    // Crimson feather plume atop helmet
    box(p, 26 + hx, 3 + hy, 6, 6, QColor("#DC2626"), ox, oy);
    px(p, 24 + hx, 4 + hy + (f % 2), 3, 4, QColor("#EF4444"), ox, oy);
    // Gleaming steel knight helmet
    box(p, 21 + hx, 9 + hy, 16, 17, QColor("#CBD5E1"), ox, oy);
    px(p, 22 + hx, 10 + hy, 14, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 28 + hx, 10 + hy, 2, 14, QColor("#94A3B8"), ox, oy); // center ridge
    // Dark visor slit with glowing eyes
    px(p, 23 + hx, 16 + hy, 12, 3, kOutline, ox, oy);
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 2, 1, QColor("#38BDF8"), ox, oy);
      px(p, 31 + hx, 17 + hy, 2, 1, QColor("#38BDF8"), ox, oy);
    }
    px(p, 25 + hx, 21 + hy, 8, 1, QColor("#64748B"), ox, oy); // breather grille
    px(p, 25 + hx, 23 + hy, 8, 1, QColor("#64748B"), ox, oy);
  } else if (cfg.characterId == QLatin1String("cozy_panda")) {
    // Round black panda ears
    box(p, 20 + hx, 9 + hy, 5, 5, QColor("#18181B"), ox, oy);
    box(p, 33 + hx, 9 + hy, 5, 5, QColor("#18181B"), ox, oy);
    // Fluffy white panda head
    box(p, 21 + hx, 12 + hy, 16, 14, QColor("#F8FAFC"), ox, oy);
    // Iconic black eye patches
    px(p, 23 + hx, 16 + hy, 4, 4, QColor("#18181B"), ox, oy);
    px(p, 31 + hx, 16 + hy, 4, 4, QColor("#18181B"), ox, oy);
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
      px(p, 32 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    }
    px(p, 27 + hx, 21 + hy, 4, 2, QColor("#18181B"), ox, oy); // nose
    px(p, 22 + hx, 21 + hy, 2, 1, QColor("#F472B6"), ox, oy); // blush
    px(p, 34 + hx, 21 + hy, 2, 1, QColor("#F472B6"), ox, oy);
  } else if (cfg.characterId == QLatin1String("pixel_hero")) {
    // Masked superhero with swept comic hair & glowing white domino mask eyes
    px(p, 27 + hx, 24 + hy, 4, 4, skinShadow, ox, oy);
    box(p, 22 + hx, 12 + hy, 14, 14, skinColor, ox, oy);
    box(p, 21 + hx, 7 + hy, 16, 7, QColor("#18181B"), ox, oy);
    px(p, 23 + hx, 8 + hy, 6, 2, QColor("#3F3F46"), ox, oy);   // heroic hair curl
    px(p, 22 + hx, 15 + hy, 14, 5, QColor("#DC2626"), ox, oy); // crimson hero mask
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 3, 2, QColor("#FFFFFF"), ox, oy); // glowing white hero eyes
      px(p, 31 + hx, 17 + hy, 3, 2, QColor("#FFFFFF"), ox, oy);
    }
    px(p, 27 + hx, 22 + hy, 4, 1, skinShadow.darker(120), ox, oy);
  } else if (cfg.characterId == QLatin1String("elf_mage")) {
    // High Elf Archmage with pointed ears, silver hair & golden circlet
    px(p, 27 + hx, 24 + hy, 4, 4, skinShadow, ox, oy);
    box(p, 18 + hx, 15 + hy, 5, 3, QColor("#F8E2CC"), ox, oy); // pointed left elf ear
    box(p, 35 + hx, 15 + hy, 5, 3, QColor("#F8E2CC"), ox, oy); // pointed right elf ear
    box(p, 22 + hx, 12 + hy, 14, 14, QColor("#F8E2CC"), ox, oy);
    box(p, 21 + hx, 7 + hy, 16, 7, QColor("#E2E8F0"), ox, oy); // silver hair
    px(p, 21 + hx, 12 + hy, 3, 10, QColor("#CBD5E1"), ox, oy); // long locks
    px(p, 34 + hx, 12 + hy, 3, 10, QColor("#CBD5E1"), ox, oy);
    px(p, 22 + hx, 12 + hy, 14, 2, QColor("#FACC15"), ox, oy); // gold circlet
    px(p, 28 + hx, 11 + hy, 2, 3, QColor("#38BDF8"), ox, oy);  // sapphire gem
    if (!isBlinking) {
      px(p, 26 + hx, 17 + hy, 2, 3, QColor("#10B981"), ox, oy); // emerald elf eyes
      px(p, 31 + hx, 17 + hy, 2, 3, QColor("#10B981"), ox, oy);
      px(p, 26 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
      px(p, 31 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("pixel_vampire")) {
    // Pale aristocratic vampire with widow's peak, red eyes & fangs
    px(p, 27 + hx, 24 + hy, 4, 4, QColor("#CBD5E1"), ox, oy);
    box(p, 22 + hx, 12 + hy, 14, 14, QColor("#E2E8F0"), ox, oy);
    box(p, 21 + hx, 7 + hy, 16, 6, QColor("#09090B"), ox, oy);
    px(p, 28 + hx, 12 + hy, 2, 3, QColor("#09090B"), ox, oy); // widow's peak
    if (!isBlinking) {
      px(p, 25 + hx, 17 + hy, 3, 2, QColor("#DC2626"), ox, oy); // glowing crimson eyes
      px(p, 31 + hx, 17 + hy, 3, 2, QColor("#DC2626"), ox, oy);
    }
    px(p, 26 + hx, 22 + hy, 6, 1, kOutline, ox, oy);
    px(p, 27 + hx, 23 + hy, 1, 2, QColor("#FFFFFF"), ox, oy); // tiny fangs!
    px(p, 30 + hx, 23 + hy, 1, 2, QColor("#FFFFFF"), ox, oy);
  } else if (cfg.characterId == QLatin1String("pixel_skeleton")) {
    // Spooky white skull with dark hollow eye sockets & glowing green pupils
    box(p, 22 + hx, 11 + hy, 14, 12, QColor("#F8FAFC"), ox, oy);
    box(p, 24 + hx, 21 + hy, 10, 5, QColor("#E2E8F0"), ox, oy); // jaw
    px(p, 25 + hx, 23 + hy, 1, 2, kOutline, ox, oy);            // teeth
    px(p, 28 + hx, 23 + hy, 1, 2, kOutline, ox, oy);
    px(p, 31 + hx, 23 + hy, 1, 2, kOutline, ox, oy);
    px(p, 24 + hx, 15 + hy, 4, 4, kOutline, ox, oy);            // hollow eye sockets
    px(p, 30 + hx, 15 + hy, 4, 4, kOutline, ox, oy);
    if (!isBlinking) {
      px(p, 25 + hx, 16 + hy, 2, 2, QColor("#4ADE80"), ox, oy); // spooky green glow
      px(p, 31 + hx, 16 + hy, 2, 2, QColor("#4ADE80"), ox, oy);
    }
    px(p, 28 + hx, 19 + hy, 2, 2, kOutline, ox, oy);            // nasal cavity
  } else if (cfg.characterId == QLatin1String("pixel_pirate")) {
    // Captain Pixel: tricorne pirate hat with skull emblem, eye patch & gold hoop earring!
    px(p, 27 + hx, 24 + hy, 4, 4, skinShadow, ox, oy);
    box(p, 22 + hx, 12 + hy, 14, 14, skinColor, ox, oy);
    px(p, 23 + hx, 23 + hy, 12, 2, skinShadow, ox, oy);
    // Tricorne pirate hat
    box(p, 18 + hx, 7 + hy, 22, 5, QColor("#18181B"), ox, oy);
    box(p, 22 + hx, 4 + hy, 14, 5, QColor("#27272A"), ox, oy);
    px(p, 19 + hx, 11 + hy, 20, 1, QColor("#FACC15"), ox, oy); // gold hat trim
    px(p, 27 + hx, 6 + hy, 4, 3, QColor("#F8FAFC"), ox, oy);   // tiny white skull
    px(p, 28 + hx, 7 + hy, 1, 1, kOutline, ox, oy);
    px(p, 30 + hx, 7 + hy, 1, 1, kOutline, ox, oy);
    // Gold hoop earring
    px(p, 21 + hx, 20 + hy, 2, 2, QColor("#FACC15"), ox, oy);
    // Eye patch + diagonal strap on left eye, bright eye on right
    px(p, 22 + hx, 15 + hy, 14, 1, kOutline, ox, oy);
    px(p, 25 + hx, 16 + hy, 4, 4, kOutline, ox, oy); // black eye patch
    if (!isBlinking) {
      px(p, 31 + hx, 17 + hy, 2, 3, kOutline, ox, oy);
      px(p, 31 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    } else {
      px(p, 31 + hx, 19 + hy, 2, 1, QColor("#64748B"), ox, oy);
    }
    // Buccaneer mustache/beard trim
    px(p, 26 + hx, 22 + hy, 6, 1, QColor("#451A03"), ox, oy);
    px(p, 27 + hx, 23 + hy, 4, 2, QColor("#451A03"), ox, oy);
  } else if (cfg.characterId == QLatin1String("neon_rider")) {
    // Retro 80s Neon Visor Rider: swept dark hair + glowing magenta/cyan wraparound visor
    px(p, 27 + hx, 24 + hy, 4, 4, skinShadow, ox, oy);
    box(p, 22 + hx, 12 + hy, 14, 14, skinColor, ox, oy);
    px(p, 23 + hx, 23 + hy, 12, 2, skinShadow, ox, oy);
    // Swept 80s retro hair
    box(p, 20 + hx, 7 + hy, 18, 7, QColor("#1E1B4B"), ox, oy);
    px(p, 22 + hx, 8 + hy, 12, 2, QColor("#A855F7"), ox, oy); // neon hair highlight
    px(p, 19 + hx, 12 + hy, 3, 6, QColor("#1E1B4B"), ox, oy);
    // Glowing wraparound synthwave visor
    box(p, 22 + hx, 15 + hy, 14, 5, QColor("#EC4899"), ox, oy);
    px(p, 24 + hx, 16 + hy, 10, 1, QColor("#22D3EE"), ox, oy);
    px(p, 25 + hx + (f % 3), 17 + hy, 4, 1, QColor("#FEF08A"), ox, oy); // animated visor glint
    px(p, 27 + hx, 22 + hy, 4, 1, skinShadow.darker(120), ox, oy);
  } else {
    // Humanoid head (office_worker, headphone_dev, pixel_wizard)
    px(p, 27 + hx, 24 + hy, 4, 4, skinShadow, ox, oy); // neck
    box(p, 22 + hx, 12 + hy, 14, 14, skinColor, ox, oy);
    px(p, 23 + hx, 23 + hy, 12, 2, skinShadow, ox, oy); // chin shade
    // Layered Hair
    box(p, 21 + hx, 8 + hy, 16, 6, hairColor, ox, oy);
    px(p, 22 + hx, 13 + hy, 3, 6, hairColor, ox, oy); // sideburn
    px(p, 24 + hx, 9 + hy, 8, 2, hairHighlight, ox, oy); // hair shine
    px(p, 25 + hx, 13 + hy, 3, 2, hairColor, ox, oy); // bangs
    px(p, 31 + hx, 13 + hy, 3, 2, hairColor, ox, oy);

    // Expressive eyes with catchlight
    if (!isBlinking) {
      const int eyeOff = isLooking ? (lookShiftX / 2) : 0;
      px(p, 26 + hx + eyeOff, 17 + hy, 2, 3, kOutline, ox, oy);
      px(p, 31 + hx + eyeOff, 17 + hy, 2, 3, kOutline, ox, oy);
      px(p, 26 + hx + eyeOff, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
      px(p, 31 + hx + eyeOff, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    } else {
      px(p, 26 + hx, 19 + hy, 2, 1, QColor("#64748B"), ox, oy);
      px(p, 31 + hx, 19 + hy, 2, 1, QColor("#64748B"), ox, oy);
    }
    // Subtle cheek blush & mouth
    px(p, 24 + hx, 20 + hy, 2, 1, QColor(244, 114, 182, 85), ox, oy);
    px(p, 33 + hx, 20 + hy, 2, 1, QColor(244, 114, 182, 85), ox, oy);
    px(p, 28 + hx, 22 + hy, 3, 1, skinShadow.darker(115), ox, oy);

    // Focused glasses rim in Flow/Overdrive
    if (isFlow || isOverdrive) {
      px(p, 25 + hx, 16 + hy, 4, 4, QColor(61, 174, 233, 60), ox, oy);
      px(p, 30 + hx, 16 + hy, 4, 4, QColor(61, 174, 233, 60), ox, oy);
      px(p, 29 + hx, 17 + hy, 1, 1, QColor("#3DAEE9"), ox, oy);
    }

    if (cfg.characterId == QLatin1String("headphone_dev")) {
      // Over-ear studio headphones
      px(p, 21 + hx, 8 + hy, 16, 2, QColor("#3DAEE9"), ox, oy);
      box(p, 19 + hx, 14 + hy, 4, 7, QColor("#1E293B"), ox, oy);
      px(p, 20 + hx, 16 + hy, 2, 3, QColor("#3DAEE9"), ox, oy);
      box(p, 35 + hx, 14 + hy, 3, 7, QColor("#1E293B"), ox, oy);
    } else if (cfg.characterId == QLatin1String("pixel_wizard")) {
      // Flowing white beard + tall wizard hat
      box(p, 24 + hx, 22 + hy, 10, 7, QColor("#E2E8F0"), ox, oy);
      px(p, 26 + hx, 28 + hy, 6, 2, QColor("#CBD5E1"), ox, oy);
      box(p, 18 + hx, 10 + hy, 22, 3, QColor("#6D28D9"), ox, oy);
      box(p, 22 + hx, 5 + hy, 14, 6, QColor("#7C3AED"), ox, oy);
      box(p, 25 + hx, 1 + hy, 8, 5, QColor("#8B5CF6"), ox, oy);
      px(p, 23 + hx, 9 + hy, 12, 2, QColor("#FACC15"), ox, oy); // gold band
      px(p, 28 + hx, 6 + hy, 2, 2, QColor("#FEF08A"), ox, oy);  // star
    }
  }

  // 4b. Wearable Holiday Hats & Sunglasses
  if (has("santa_set")) {
    box(p, 21 + hx, 9 + hy, 16, 4, QColor("#F8FAFC"), ox, oy);  // fluffy white trim
    box(p, 22 + hx, 4 + hy, 13, 6, QColor("#DC2626"), ox, oy);  // red crown
    box(p, 26 + hx, 2 + hy, 8, 4, QColor("#DC2626"), ox, oy);
    box(p, 34 + hx, 5 + hy, 4, 4, QColor("#F8FAFC"), ox, oy);   // pom-pom
  }
  if (has("witch_set")) {
    box(p, 18 + hx, 10 + hy, 22, 3, QColor("#1E1B4B"), ox, oy);
    box(p, 22 + hx, 5 + hy, 14, 6, QColor("#312E81"), ox, oy);
    box(p, 25 + hx, 1 + hy, 7, 5, QColor("#312E81"), ox, oy);
    px(p, 23 + hx, 9 + hy, 12, 2, QColor("#F97316"), ox, oy);   // orange band
    px(p, 28 + hx, 8 + hy, 3, 3, QColor("#FACC15"), ox, oy);    // buckle
  }
  if (has("party_set")) {
    box(p, 24 + hx, 7 + hy, 10, 4, QColor("#EC4899"), ox, oy);
    box(p, 26 + hx, 4 + hy, 6, 4, QColor("#F59E0B"), ox, oy);
    box(p, 27 + hx, 1 + hy, 4, 4, QColor("#38BDF8"), ox, oy);
    px(p, 28 + hx, 0 + hy, 2, 2, QColor("#FEF08A"), ox, oy);    // pom-pom
  }
  if (has("summer_set")) {
    // Sleek dark wayfarer sunglasses with white reflection
    px(p, 24 + hx, 16 + hy, 11, 4, kOutline, ox, oy);
    px(p, 25 + hx, 17 + hy, 4, 2, QColor("#06B6D4"), ox, oy);
    px(p, 30 + hx, 17 + hy, 4, 2, QColor("#06B6D4"), ox, oy);
    px(p, 25 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
    px(p, 30 + hx, 17 + hy, 1, 1, QColor("#FFFFFF"), ox, oy);
  }
  if (has("easter_set")) {
    // Pastel bunny ears headband on top of character's head
    box(p, 23 + hx, 2 + hy, 4, 9, QColor("#F8FAFC"), ox, oy);
    box(p, 31 + hx, 2 + hy + (f % 2), 4, 9, QColor("#F8FAFC"), ox, oy);
    px(p, 24 + hx, 4 + hy, 2, 5, QColor("#F472B6"), ox, oy);
    px(p, 32 + hx, 4 + hy + (f % 2), 2, 5, QColor("#F472B6"), ox, oy);
  }
  if (has("stpatricks_set")) {
    // Emerald Leprechaun top hat with black band & golden buckle
    box(p, 19 + hx, 9 + hy, 20, 3, QColor("#15803D"), ox, oy); // brim
    box(p, 22 + hx, 2 + hy, 14, 8, QColor("#16A34A"), ox, oy); // tall crown
    px(p, 23 + hx, 8 + hy, 12, 2, QColor("#18181B"), ox, oy);  // black hatband
    px(p, 27 + hx, 7 + hy, 4, 3, QColor("#FACC15"), ox, oy);   // gold buckle
    px(p, 28 + hx, 8 + hy, 2, 1, QColor("#18181B"), ox, oy);
  }

  // 5. Secondary Vertical Monitor
  if (has("dual_monitor")) {
    box(p, 52, 13, 10, 23, QColor("#1E293B"), ox, oy);
    px(p, 54, 15, 6, 19, QColor("#0F172A"), ox, oy);
    const int sc = isTyping ? (f % 3) * 2 : 0;
    px(p, 55, 17 + sc, 4, 1, QColor("#3DAEE9"), ox, oy);
    px(p, 55, 20 + sc, 3, 1, QColor("#27AE60"), ox, oy);
    px(p, 55, 24, 4, 1, QColor("#F59E0B"), ox, oy);
    px(p, 55, 28, 3, 1, QColor("#94A3B8"), ox, oy);
    box(p, 55, 36, 4, 4, QColor("#334155"), ox, oy);
  }

  // 6. Main Computer Monitor (Black, Silver, White, Retro CRT, Curved Ultrawide)
  int scrX = 40;
  int scrY = 20;
  int scrW = 13;
  int scrH = 12;

  if (cfg.monitorId == QLatin1String("crt")) {
    // Chunky 90s beige CRT with rear housing, swivel base, and green LED
    box(p, 41, 35, 11, 5, QColor("#B5ACA0"), ox, oy);          // swivel pedestal
    box(p, 52, 18, 5, 14, QColor("#B5ACA0"), ox, oy);          // deep CRT back shell
    box(p, 37, 16, 17, 20, QColor("#D6CFC2"), ox, oy);         // chunky beige bezel
    px(p, 38, 17, 15, 2, QColor("#EAE4D9"), ox, oy);           // top highlight
    px(p, 39, 19, 13, 13, QColor("#1E293B"), ox, oy);          // inset glass recess
    px(p, 50, 33, 2, 1, isSnoozing ? QColor("#F59E0B") : QColor("#22C55E"), ox, oy); // LED
    scrX = 40;
    scrY = 20;
    scrW = 11;
    scrH = 11;
  } else if (cfg.monitorId == QLatin1String("ultrawide")) {
    box(p, 44, 34, 6, 6, QColor("#334155"), ox, oy);
    box(p, 40, 38, 14, 2, QColor("#475569"), ox, oy);
    box(p, 35, 18, 24, 17, QColor("#0F172A"), ox, oy);
    px(p, 36, 19, 22, 1, QColor("#334155"), ox, oy);
    px(p, 36, 33, 22, 1, QColor("#38BDF8"), ox, oy); // accent chin
    scrX = 37;
    scrY = 20;
    scrW = 20;
    scrH = 12;
  } else if (cfg.monitorId == QLatin1String("holo_glass")) {
    // Sleek holographic glass display floating above a glowing cyan emitter base
    box(p, 40, 37, 13, 3, QColor("#1E293B"), ox, oy);
    px(p, 42, 36, 9, 1, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#7DD3FC"), ox, oy);
    px(p, 43, 34, 7, 2, QColor(56, 189, 248, 80), ox, oy); // projection beam
    box(p, 38, 17, 17, 17, QColor(14, 165, 233, 95), ox, oy, QColor("#38BDF8"));
    px(p, 38, 17, 3, 1, QColor("#E0F2FE"), ox, oy); // top-left corner glint
    px(p, 52, 17, 3, 1, QColor("#E0F2FE"), ox, oy); // top-right corner glint
    scrX = 40;
    scrY = 19;
    scrW = 13;
    scrH = 13;
  } else if (cfg.monitorId == QLatin1String("brass_nautical")) {
    // Riveted antique brass nautical monitor with wooden stand & compass bezel
    box(p, 44, 34, 5, 6, QColor("#78350F"), ox, oy);
    box(p, 40, 38, 13, 2, QColor("#B45309"), ox, oy);
    box(p, 38, 17, 17, 18, QColor("#B45309"), ox, oy);
    px(p, 39, 18, 15, 1, QColor("#FACC15"), ox, oy); // top brass highlight
    px(p, 39, 33, 15, 1, QColor("#78350F"), ox, oy);
    // Corner brass rivets
    px(p, 39, 18, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 53, 18, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 39, 33, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 53, 33, 1, 1, QColor("#FEF08A"), ox, oy);
    scrX = 40;
    scrY = 20;
    scrW = 13;
    scrH = 12;
  } else if (cfg.monitorId == QLatin1String("space_hud")) {
    // Space Station titanium HUD flight-deck display with status LEDs
    box(p, 44, 34, 5, 6, QColor("#475569"), ox, oy);
    box(p, 40, 38, 13, 2, QColor("#64748B"), ox, oy);
    box(p, 38, 17, 17, 18, QColor("#475569"), ox, oy);
    px(p, 39, 18, 15, 1, QColor("#CBD5E1"), ox, oy);
    px(p, 40, 33, 2, 1, QColor("#22D3EE"), ox, oy);
    px(p, 43, 33, 2, 1, (f % 2 == 0) ? QColor("#4ADE80") : QColor("#15803D"), ox, oy);
    px(p, 51, 33, 2, 1, QColor("#F59E0B"), ox, oy);
    scrX = 40;
    scrY = 20;
    scrW = 13;
    scrH = 12;
  } else {
    const bool isWhite = (cfg.monitorId == QLatin1String("white"));
    const bool isSilver = (cfg.monitorId == QLatin1String("silver"));
    const QColor bezel = isWhite ? QColor("#F8FAFC") : (isSilver ? QColor("#CBD5E1") : QColor("#1E293B"));
    const QColor topEdge = isWhite ? QColor("#FFFFFF") : (isSilver ? QColor("#F1F5F9") : QColor("#475569"));
    const QColor standCol = isWhite ? QColor("#E2E8F0") : (isSilver ? QColor("#94A3B8") : QColor("#334155"));
    const QColor baseCol = isWhite ? QColor("#CBD5E1") : (isSilver ? QColor("#CBD5E1") : QColor("#475569"));

    box(p, 44, 34, 5, 6, standCol, ox, oy);
    box(p, 40, 38, 13, 2, baseCol, ox, oy);
    box(p, 38, 17, 17, 18, bezel, ox, oy);
    px(p, 39, 18, 15, 1, topEdge, ox, oy);
    scrX = 40;
    scrY = 20;
    scrW = 13;
    scrH = 12;
  }

  // 6b. Screen Interior & Animations (Code, Matrix Rain, Terminal, Waveform, Starfield)
  if (isSnoozing) {
    px(p, scrX, scrY, scrW, scrH, QColor("#060A12"), ox, oy);
    px(p, scrX + 2 + (f % qMax(1, scrW - 4)), scrY + 3 + (f % 3) * 2, 2, 2, QColor("#475569"), ox, oy);
  } else if (cfg.screenAnimId == QLatin1String("matrix")) {
    // High-density native-pixel Matrix Digital Rain (draws micro-glyph streams at 1px native resolution!)
    const int sx0 = (scrX + ox) * kCellScale;
    const int sy0 = (scrY + oy) * kCellScale;
    const int sw = scrW * kCellScale;
    const int sh = scrH * kCellScale;

    p.fillRect(sx0, sy0, sw, sh, QColor("#010602"));
    if (sw > 4 && sh > 4) {
      p.fillRect(sx0 + 1, sy0 + 1, sw - 2, sh - 2, QColor("#021006"));
    }

    static constexpr int kSeeds[] = {3, 19, 7, 29, 13, 2, 23, 11, 31, 5, 17, 27, 9, 21, 15, 1, 25, 4};
    static constexpr int kSpds[]  = {3, 5,  2, 4,  6,  3, 5,  2,  4,  3, 6,  2,  5, 3,  4,  2, 5,  3};
    const int boost = isOverdrive ? 3 : (isFlow ? 2 : (isTyping ? 1 : 0));

    // Step every 3 native pixels horizontally -> 13 to 20 crisp micro-streams!
    for (int col = 1; col < sw - 2; col += 3) {
      const int idx = (col / 3) % 18;
      const int speed = kSpds[idx] + boost;
      const int headY = (kSeeds[idx] + f * speed) % (sh + 12);
      const int trailLen = 12 + (idx % 6);

      for (int t = 0; t < trailLen; t += 2) {
        const int py = headY - t;
        if (py < 1 || py >= sh - 2) continue;

        QColor c;
        if (t == 0) {
          c = QColor("#FFFFFF");      // bright white-green leading glyph
        } else if (t == 2) {
          c = QColor("#86EFAC");      // vivid neon mint
        } else if (t <= 4) {
          c = QColor("#22C55E");      // iconic Matrix green
        } else if (t <= 8) {
          c = QColor("#16A34A");
        } else if (t <= 12) {
          c = QColor("#15803D");
        } else {
          c = QColor("#063319");      // deep phosphor tail fade
        }

        // Draw tiny 2x1 / 1x2 katakana-like micro-glyph fragments
        const int glyphShape = (idx + py + f) % 3;
        if (glyphShape == 0) {
          p.fillRect(sx0 + col, sy0 + py, 2, 1, c);
        } else if (glyphShape == 1) {
          p.fillRect(sx0 + col, sy0 + py, 1, 2, c);
        } else {
          p.fillRect(sx0 + col + 1, sy0 + py, 1, 2, c);
        }
      }
    }
  } else if (cfg.screenAnimId == QLatin1String("terminal")) {
    // Retro Green Phosphor Terminal
    px(p, scrX, scrY, scrW, scrH, QColor("#041408"), ox, oy);
    px(p, scrX + 1, scrY + 2, 1, 1, QColor("#4ADE80"), ox, oy);
    px(p, scrX + 3, scrY + 2, qMin(scrW - 4, 5 + (f % 2)), 1, QColor("#22C55E"), ox, oy);
    px(p, scrX + 1, scrY + 5, 1, 1, QColor("#4ADE80"), ox, oy);
    px(p, scrX + 3, scrY + 5, qMin(scrW - 4, 3 + ((f + 1) % 3)), 1, QColor("#22C55E"), ox, oy);
    px(p, scrX + 1, scrY + 8, 1, 1, QColor("#4ADE80"), ox, oy);
    if (f % 2 == 0) {
      px(p, scrX + 3, scrY + 8, 2, 2, QColor("#86EFAC"), ox, oy); // blinking block cursor
    }
  } else if (cfg.screenAnimId == QLatin1String("waveform")) {
    // Bouncing KPM Audio Visualizer
    px(p, scrX, scrY, scrW, scrH, QColor("#0B1020"), ox, oy);
    static const QColor kBarCols[] = {QColor("#38BDF8"), QColor("#818CF8"), QColor("#A855F7"), QColor("#EC4899")};
    for (int col = 1; col < scrW - 1; col += 2) {
      const int baseH = isOverdrive ? 8 : (isFlow ? 6 : (isTyping ? 4 : 2));
      const int h = qBound(2, baseH + ((col + f * 2) % 4) - 1, scrH - 2);
      px(p, scrX + col, scrY + scrH - 1 - h, 1, h, kBarCols[(col / 2) % 4], ox, oy);
    }
  } else if (cfg.screenAnimId == QLatin1String("starfield")) {
    // Deep Space Pixel Starfield
    px(p, scrX, scrY, scrW, scrH, QColor("#050816"), ox, oy);
    for (int i = 0; i < 6; ++i) {
      const int sx = (i * 3 + f * (isOverdrive ? 3 : 1)) % scrW;
      const int sy = (i * 2 + 1) % scrH;
      const QColor sc = (i % 3 == 0) ? QColor("#FFFFFF") : (i % 3 == 1 ? QColor("#7DD3FC") : QColor("#FDE047"));
      px(p, scrX + sx, scrY + sy, isOverdrive ? 2 : 1, 1, sc, ox, oy);
    }
  } else if (cfg.screenAnimId == QLatin1String("radar_scan")) {
    // Superhero Tactical Radar Scan
    px(p, scrX, scrY, scrW, scrH, QColor("#03150C"), ox, oy);
    const int cx = scrX + scrW / 2;
    const int cy = scrY + scrH / 2;
    px(p, cx, scrY + 1, 1, scrH - 2, QColor("#14532D"), ox, oy);
    px(p, scrX + 1, cy, scrW - 2, 1, QColor("#14532D"), ox, oy);
    // Rotating sweep line across 4 quadrants
    if (f == 0) px(p, cx, scrY + 1, 1, cy - scrY, QColor("#4ADE80"), ox, oy);
    else if (f == 1) px(p, cx, cy, scrX + scrW - 1 - cx, 1, QColor("#4ADE80"), ox, oy);
    else if (f == 2) px(p, cx, cy, 1, scrY + scrH - 1 - cy, QColor("#4ADE80"), ox, oy);
    else px(p, scrX + 1, cy, cx - scrX, 1, QColor("#4ADE80"), ox, oy);
    // Blinking alert target blips
    px(p, scrX + 3, scrY + 3, 2, 2, (f == 0) ? QColor("#EF4444") : QColor("#22C55E"), ox, oy);
    px(p, scrX + scrW - 4, scrY + scrH - 4, 2, 2, (f == 2) ? QColor("#FACC15") : QColor("#15803D"), ox, oy);
  } else if (cfg.screenAnimId == QLatin1String("arcane_runes")) {
    // Fantasy Floating Arcane Runes
    px(p, scrX, scrY, scrW, scrH, QColor("#130826"), ox, oy);
    const QColor glow = (f % 2 == 0) ? QColor("#C084FC") : QColor("#FACC15");
    px(p, scrX + 2, scrY + 2 + (f % 2), 3, 1, glow, ox, oy);
    px(p, scrX + 3, scrY + 2 + (f % 2), 1, 4, glow, ox, oy);
    px(p, scrX + scrW - 5, scrY + 4 - (f % 2), 3, 3, QColor("#38BDF8"), ox, oy);
    px(p, scrX + scrW - 4, scrY + 5 - (f % 2), 1, 1, QColor("#130826"), ox, oy);
    px(p, scrX + scrW / 2 - 1, scrY + scrH - 4, 3, 2, QColor("#FACC15"), ox, oy);
  } else if (cfg.screenAnimId == QLatin1String("haunted_static")) {
    // Halloween Haunted CRT Glitch & Phantom Eyes
    px(p, scrX, scrY, scrW, scrH, QColor("#0E0614"), ox, oy);
    px(p, scrX + 1, scrY + (f * 3) % scrH, scrW - 2, 1, QColor("#7E22CE"), ox, oy);
    px(p, scrX + 2, scrY + (f * 3 + 5) % scrH, scrW - 4, 1, QColor("#22C55E"), ox, oy);
    // Glowing spooky eyes peering out of the screen!
    if (f != 3) {
      px(p, scrX + scrW / 2 - 3, scrY + scrH / 2 - 1, 2, 2, QColor("#FACC15"), ox, oy);
      px(p, scrX + scrW / 2 + 1, scrY + scrH / 2 - 1, 2, 2, QColor("#FACC15"), ox, oy);
    }
  } else if (cfg.screenAnimId == QLatin1String("treasure_map")) {
    // Animated parchment sea chart with island, dashed route & blinking red X!
    px(p, scrX, scrY, scrW, scrH, QColor("#FEF3C7"), ox, oy);
    px(p, scrX + 1, scrY + 1, scrW - 2, scrH - 2, QColor("#FDE68A"), ox, oy);
    // Ocean waves & green treasure island
    px(p, scrX + 1, scrY + scrH - 3, scrW - 2, 2, QColor("#38BDF8"), ox, oy);
    px(p, scrX + 2, scrY + 2, 4, 4, QColor("#22C55E"), ox, oy);
    // Dashed trail across map
    px(p, scrX + 4, scrY + 5, 2, 1, QColor("#78350F"), ox, oy);
    px(p, scrX + 6, scrY + 6, 2, 1, QColor("#78350F"), ox, oy);
    px(p, scrX + 8, scrY + 5, 1, 2, QColor("#78350F"), ox, oy);
    // Blinking red X marks the spot!
    const QColor xCol = (f % 2 == 0) ? QColor("#DC2626") : QColor("#EF4444");
    px(p, scrX + scrW - 5, scrY + 3, 1, 1, xCol, ox, oy);
    px(p, scrX + scrW - 3, scrY + 3, 1, 1, xCol, ox, oy);
    px(p, scrX + scrW - 4, scrY + 4, 1, 1, xCol, ox, oy);
    px(p, scrX + scrW - 5, scrY + 5, 1, 1, xCol, ox, oy);
    px(p, scrX + scrW - 3, scrY + 5, 1, 1, xCol, ox, oy);
  } else if (cfg.screenAnimId == QLatin1String("synthwave_sun")) {
    // 80s Outrun striped golden-pink sun setting over pulsing neon horizon grid
    px(p, scrX, scrY, scrW, scrH, QColor("#1E1B4B"), ox, oy);
    const int cx = scrX + scrW / 2;
    px(p, cx - 3, scrY + 1, 6, 2, QColor("#FACC15"), ox, oy);
    px(p, cx - 4, scrY + 3, 8, 2, QColor("#F97316"), ox, oy);
    px(p, cx - 3, scrY + 5, 6, 2, QColor("#EC4899"), ox, oy);
    // Dark synthwave sun scanline cutouts
    px(p, cx - 4, scrY + 4, 8, 1, QColor("#1E1B4B"), ox, oy);
    // Horizon & animated neon grid below
    px(p, scrX, scrY + 7, scrW, scrH - 7, QColor("#120520"), ox, oy);
    px(p, scrX, scrY + 7, scrW, 1, QColor("#EC4899"), ox, oy);
    px(p, scrX, scrY + 9 + (f % 2), scrW, 1, QColor("#22D3EE"), ox, oy);
    px(p, cx, scrY + 7, 1, scrH - 7, QColor("#EC4899"), ox, oy);
  } else {
    // Default: Live Code Editor
    const QColor screenBg = isOverdrive ? QColor("#14263C")
      : (isFlow ? QColor("#122234") : QColor("#0F1B29"));
    px(p, scrX, scrY, scrW, scrH, screenBg, ox, oy);
    const QColor lineGlow = isOverdrive ? QColor("#F67400")
      : (isFlow ? QColor("#3FB950") : QColor("#3DAEE9"));
    px(p, scrX + 2, scrY + 2, qMin(scrW - 3, 6 + (f % 2) * 2), 1, lineGlow, ox, oy);
    px(p, scrX + 2, scrY + 5, qMin(scrW - 3, 5 + ((f + 1) % 3) * 2), 1, QColor("#7DD3FC"), ox, oy);
    px(p, scrX + 2, scrY + 8, qMin(scrW - 3, 4 + (f % 3) * 2), 1, isTyping ? QColor("#C084FC") : QColor("#64748B"), ox, oy);
  }

  // 7. Selected Desktop Surface & Legs (Short, Normal, or Long!)
  const bool isShortDesk = (cfg.deskSize == QLatin1String("short"));
  const bool isLongDesk = (cfg.deskSize == QLatin1String("long"));
  const int deskX = isShortDesk ? 11 : (isLongDesk ? 0 : 3);
  const int deskW = isShortDesk ? 42 : (isLongDesk ? 64 : 58);
  const int legLeftX = isShortDesk ? 14 : (isLongDesk ? 2 : 7);
  const int legRightX = isShortDesk ? 46 : (isLongDesk ? 58 : 53);

  box(p, deskX, 39, deskW, 5, QColor(desk.topColor), ox, oy);
  px(p, deskX + 1, 40, deskW - 2, 2, QColor(desk.lipColor), ox, oy);
  box(p, deskX + 2, 43, deskW - 4, 4, QColor(desk.apronColor), ox, oy);
  box(p, legLeftX, 46, 4, 13, QColor(desk.legColor), ox, oy);
  box(p, legRightX, 46, 4, 13, QColor(desk.legColor), ox, oy);
  px(p, legLeftX - 1, 58, (legRightX - legLeftX) + 6, 2, QColor(15, 23, 42, 85), ox, oy);

  if (cfg.desktopId == QLatin1String("rgb_cyber")) {
    static const QColor kRgbCycle[] = {
      QColor("#38BDF8"), QColor("#A855F7"), QColor("#EC4899"), QColor("#22C55E")
    };
    px(p, deskX + 1, 42, deskW - 2, 2, kRgbCycle[f], ox, oy);
  } else if (cfg.desktopId == QLatin1String("winter_frost")) {
    px(p, deskX + 2, 40, 8, 2, QColor("#FFFFFF"), ox, oy);
    px(p, deskX + deskW / 2 - 5, 40, 10, 2, QColor("#FFFFFF"), ox, oy);
    px(p, deskX + deskW - 10, 40, 8, 2, QColor("#FFFFFF"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("sakura_wood")) {
    px(p, deskX + 5, 40, 2, 2, QColor("#F472B6"), ox, oy);
    px(p, deskX + deskW - 7, 40, 2, 2, QColor("#F472B6"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("marble_white")) {
    px(p, deskX + 8, 40, 7, 1, QColor("#CBD5E1"), ox, oy);
    px(p, deskX + deskW - 16, 42, 9, 1, QColor("#CBD5E1"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("hero_command")) {
    px(p, deskX + 4, 42, 12, 1, QColor("#FACC15"), ox, oy);
    px(p, deskX + deskW - 16, 42, 12, 1, QColor("#38BDF8"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("enchanted_oak")) {
    const QColor rune = (f % 2 == 0) ? QColor("#38BDF8") : QColor("#C084FC");
    px(p, deskX + 8, 44, 3, 2, rune, ox, oy);
    px(p, deskX + deskW / 2 - 2, 44, 4, 2, rune, ox, oy);
    px(p, deskX + deskW - 11, 44, 3, 2, rune, ox, oy);
  } else if (cfg.desktopId == QLatin1String("haunted_coffin")) {
    px(p, deskX + 2, 43, 5, 3, QColor(226, 232, 240, 120), ox, oy); // cobweb corner
    px(p, deskX + deskW - 7, 43, 5, 3, QColor(226, 232, 240, 120), ox, oy);
    px(p, deskX + deskW / 2 - 2, 44, 4, 2, QColor("#A855F7"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("copper_industrial")) {
    // Hammered copper top glint + riveted dark iron corner brackets
    px(p, deskX + 4, 40, 10, 1, QColor("#FDBA74"), ox, oy);
    px(p, deskX + deskW - 14, 40, 8, 1, QColor("#FDBA74"), ox, oy);
    px(p, deskX + 3, 44, 2, 2, QColor("#52525B"), ox, oy);
    px(p, deskX + deskW - 5, 44, 2, 2, QColor("#52525B"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("ship_quarterdeck")) {
    // Brass corner brackets & nautical wood grain
    px(p, deskX + 2, 43, 4, 3, QColor("#D97706"), ox, oy);
    px(p, deskX + deskW - 6, 43, 4, 3, QColor("#D97706"), ox, oy);
    px(p, deskX + 3, 44, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, deskX + deskW - 4, 44, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, deskX + 10, 40, deskW - 20, 1, QColor("#5C3317"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("orbital_console")) {
    // Space Station titanium desk with glowing cyan telemetry status strips
    px(p, deskX + 4, 42, 10, 1, QColor("#38BDF8"), ox, oy);
    px(p, deskX + deskW - 14, 42, 10, 1, (f % 2 == 0) ? QColor("#22D3EE") : QColor("#4ADE80"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("outrun_desk")) {
    // Outrun neon desk with pulsing hot-pink & cyan light edge
    px(p, deskX + 2, 42, deskW - 4, 1, (f % 2 == 0) ? QColor("#EC4899") : QColor("#22D3EE"), ox, oy);
    px(p, deskX + 4, 44, deskW - 8, 1, QColor("#A855F7"), ox, oy);
  }

  if (has("desk_mat")) {
    box(p, 22, 40, 25, 3, QColor("#1E293B"), ox, oy);
    px(p, 24, 41, 21, 1, QColor("#334155"), ox, oy);
  }

  if (has("rgb_strip")) {
    static const QColor kStripColors[] = {
      QColor(168, 85, 247, 200), QColor(56, 189, 248, 200),
      QColor(236, 72, 153, 200), QColor(34, 197, 94, 200)
    };
    const int stripX = legLeftX + 4;
    const int stripW = qMax(8, legRightX - stripX);
    px(p, stripX, 47, stripW, 2, kStripColors[f], ox, oy);
    px(p, stripX, 49, stripW, 2, QColor(kStripColors[f].red(), kStripColors[f].green(), kStripColors[f].blue(), 75), ox, oy);
  }

  // 7b. Floor Mascot (drawn under the desk when stationary; desktop cats & fishbowl render in section 12b)
  if (!keytap::isDesktopMascot(cfg.mascotId) && !cfg.mascotRoaming) {
    drawMascot(p, cfg.mascotId, rowIdx, f, ox, oy, false);
  }

  // 8. Detailed Keyboard
  const int kbY = (isOverdrive && f % 2 == 1) ? 37 : 38;
  if (has("mech_keyboard")) {
    box(p, 26, kbY, 16, 4, QColor("#1E293B"), ox, oy);
    px(p, 27, kbY + 1, 2, 1, QColor("#3DAEE9"), ox, oy); // Breeze ESC
    px(p, 30, kbY + 1, 9, 1, QColor("#E2E8F0"), ox, oy); // keycaps
    px(p, 39, kbY + 1, 2, 1, QColor("#F67400"), ox, oy); // Enter
  } else {
    box(p, 27, kbY, 14, 4, QColor("#CBD5E1"), ox, oy);
    px(p, 28, kbY + 2, 12, 1, QColor("#64748B"), ox, oy);
  }

  // 9. Arms & Animated Hands / Paws
  const QColor handColor = (cfg.characterId == QLatin1String("desk_cat"))
    ? QColor("#FDEBD0")
    : (cfg.characterId == QLatin1String("cozy_bot") ? QColor("#CBD5E1") : skinColor);

  if (isStretching) {
    const int armY = (f == 1 || f == 2) ? 9 : 13;
    box(p, 17, armY + 5, 4, 11, shirtColor, ox, oy);
    box(p, 17, armY, 4, 6, handColor, ox, oy);
    box(p, 37, armY + 5, 4, 11, shirtColor, ox, oy);
    box(p, 37, armY, 4, 6, handColor, ox, oy);
  } else if (isSnoozing) {
    box(p, 23, 35, 13, 5, shirtColor, ox, oy);
    px(p, 27, 36, 5, 2, handColor, ox, oy);
  } else if (isSipping) {
    box(p, 18, 25, 6, 4, shirtColor, ox, oy);
    box(p, 21, 22, 4, 4, handColor, ox, oy);
    box(p, 32, 35, 5, 4, handColor, ox, oy);
  } else {
    const bool leftUp = isTyping ? (isOverdrive ? (f % 2 == 0) : (f == 0 || f == 2)) : false;
    const bool rightUp = isTyping ? (isOverdrive ? (f % 2 == 1) : (f == 1 || f == 3)) : false;
    box(p, 23, 33, 6, 5, shirtColor, ox, oy);
    box(p, 27, leftUp ? 33 : 35, 4, 4, handColor, ox, oy);
    box(p, 32, 33, 5, 5, shirtShadow, ox, oy);
    box(p, 34, rightUp ? 33 : 35, 4, 4, handColor, ox, oy);
  }

  // 10. Coffee Mug / Valentine Heart Mug
  if (has("coffee_mug") || has("valentine_set")) {
    const int mugX = isSipping ? 19 : keytap::kMugRestX;
    const int mugY = isSipping ? 22 : keytap::kMugRestY;
    const QColor mugBody = has("valentine_set") ? QColor("#F472B6") : QColor("#F8FAFC");
    const QColor mugShade = has("valentine_set") ? QColor("#DB2777") : QColor("#CBD5E1");
    box(p, mugX, mugY, 7, 7, mugBody, ox, oy);
    px(p, mugX + 4, mugY + 1, 2, 5, mugShade, ox, oy);
    box(p, mugX - 2, mugY + 2, 3, 3, mugShade, ox, oy); // handle
    px(p, mugX + 1, mugY + 1, 5, 2, QColor("#6F4E37"), ox, oy); // coffee top
    if (has("valentine_set")) {
      px(p, mugX + 2, mugY + 4, 3, 2, QColor("#FFFFFF"), ox, oy); // heart emblem
    }

    if (cfg.showCoffeeSteam && !isSnoozing) {
      const QColor steamColor(226, 232, 240, 185);
      const QColor steamLight(226, 232, 240, 95);
      const int shiftX = (f % 2 == 0) ? 0 : 2;
      px(p, mugX + 1 + shiftX, mugY - 3, 2, 2, steamColor, ox, oy);
      px(p, mugX + 3 - shiftX, mugY - 6, 2, 2, steamColor, ox, oy);
      px(p, mugX + 1 + shiftX, mugY - 9, 2, 2, steamLight, ox, oy);
    }
  }

  // 11. Foreground Everyday Props (Detailed!)
  if (has("succulent")) {
    box(p, 5, 35, 7, 5, QColor("#C26D4A"), ox, oy);
    px(p, 5, 35, 7, 2, QColor("#D88563"), ox, oy);
    box(p, 6, 30, 5, 5, QColor("#2F855A"), ox, oy);
    px(p, 7, 29, 3, 4, QColor("#38A169"), ox, oy);
    px(p, 8, 30, 1, 2, QColor("#68D391"), ox, oy);
  }

  if (has("smartphone")) {
    box(p, 19, 33, 5, 7, QColor("#1E293B"), ox, oy);
    px(p, 20, 34, 3, 5, (f == 2) ? QColor("#38BDF8") : QColor("#0F172A"), ox, oy);
    px(p, 21, 35, 1, 1, (f % 2 == 0) ? QColor("#22C55E") : QColor("#38BDF8"), ox, oy);
    px(p, 20, 37, 3, 1, QColor("#94A3B8"), ox, oy);
  }

  if (has("studio_mic")) {
    // Articulated boom arm + condenser microphone capsule with red ON-AIR LED
    box(p, 3, 37, 4, 3, QColor("#334155"), ox, oy);
    px(p, 4, 24, 2, 13, QColor("#475569"), ox, oy);
    px(p, 4, 23, 14, 2, QColor("#64748B"), ox, oy);
    box(p, 16, 24, 6, 5, QColor("#1E293B"), ox, oy);
    px(p, 17, 25, 3, 3, QColor("#475569"), ox, oy); // mic grille
    px(p, 20, 25, 1, 1, (f % 2 == 0) ? QColor("#EF4444") : QColor("#991B1B"), ox, oy);
  }

  if (has("snack_bowl")) {
    box(p, 9, 35, 7, 5, QColor("#F8FAFC"), ox, oy);
    px(p, 10, 34, 5, 2, QColor("#F59E0B"), ox, oy);
    px(p, 11, 33, 3, 2, QColor("#FDE047"), ox, oy);
  }

  if (has("headphones_stand")) {
    box(p, 11, 38, 6, 2, QColor("#475569"), ox, oy);
    px(p, 13, 29, 2, 9, QColor("#64748B"), ox, oy);
    box(p, 11, 29, 6, 2, QColor("#1E293B"), ox, oy);
    box(p, 10, 31, 3, 5, QColor("#3DAEE9"), ox, oy);
    box(p, 15, 31, 3, 5, QColor("#3DAEE9"), ox, oy);
  }

  if (has("rubber_duck")) {
    box(p, 21, 35, 6, 5, QColor("#FACC15"), ox, oy);
    box(p, 23, 32, 4, 4, QColor("#FDE047"), ox, oy);
    px(p, 25, 33, 1, 1, kOutline, ox, oy);
    px(p, 27, 34, 2, 2, QColor("#F97316"), ox, oy); // orange bill
  }

  if (has("pomodoro_clock")) {
    box(p, 52, 34, 7, 6, QColor("#334155"), ox, oy);
    px(p, 53, 35, 5, 4, QColor("#0F172A"), ox, oy);
    px(p, 54, 36, 3, 2, isTyping ? QColor("#EF4444") : QColor("#94A3B8"), ox, oy);
  }

  if (has("desk_printer")) {
    px(p, 55, 31, 6, 3, QColor("#F8FAFC"), ox, oy); // paper in rear tray
    box(p, 54, 34, 8, 5, QColor("#CBD5E1"), ox, oy); // printer body
    px(p, 55, 37, 6, 1, kOutline, ox, oy); // output slot
    px(p, 55, 38, 6, 1 + f, QColor("#FFFFFF"), ox, oy); // emerging page
    px(p, 60, 35, 1, 1, (f % 2 == 0) ? QColor("#22C55E") : QColor("#15803D"), ox, oy); // status LED
  }

  if (has("mini_globe")) {
    // Brass-mounted spinning Earth globe on right side of desk
    box(p, 46, 38, 6, 2, QColor("#D97706"), ox, oy); // brass base
    px(p, 48, 36, 2, 2, QColor("#F59E0B"), ox, oy);  // stem
    box(p, 45, 29, 8, 8, QColor("#0284C7"), ox, oy); // ocean sphere
    const int spin = f % 3;
    px(p, 46 + spin, 31, 3, 2, QColor("#22C55E"), ox, oy); // rotating continents
    px(p, 49 - spin, 34, 2, 2, QColor("#4ADE80"), ox, oy);
  }

  if (has("hero_beacon")) {
    // Superhero mini signal beacon casting an upward golden beam
    box(p, 8, 36, 6, 4, QColor("#334155"), ox, oy);
    px(p, 9, 35, 4, 2, QColor("#FACC15"), ox, oy);
    px(p, 9, 25, 4, 10, QColor(250, 204, 21, (f % 2 == 0) ? 75 : 45), ox, oy);
  }

  if (has("crystal_ball")) {
    // Swirling mystic crystal ball on brass stand
    box(p, 7, 37, 7, 3, QColor("#D97706"), ox, oy);
    box(p, 7, 30, 7, 7, QColor("#7C3AED"), ox, oy);
    px(p, 9 + (f % 2), 32, 2, 2, QColor("#38BDF8"), ox, oy);
    px(p, 8, 31, 1, 1, QColor("#FFFFFF"), ox, oy); // specular shine
  }

  if (has("bubbling_cauldron")) {
    // Cast-iron cauldron with bubbling neon-green brew!
    box(p, 6, 33, 9, 7, QColor("#18181B"), ox, oy);
    px(p, 7, 33, 7, 2, QColor("#22C55E"), ox, oy); // glowing green potion
    px(p, 8 + (f % 3), 30 - (f % 2), 2, 2, QColor("#4ADE80"), ox, oy); // rising bubble
    px(p, 11 - (f % 2), 28 + (f % 2), 1, 1, QColor("#86EFAC"), ox, oy);
  }

  if (has("treasure_chest")) {
    // Open oak & brass treasure chest overflowing with sparkling gold coins & ruby!
    box(p, 6, 34, 10, 6, QColor("#78350F"), ox, oy); // chest base
    px(p, 6, 36, 10, 1, QColor("#D97706"), ox, oy);  // brass band
    px(p, 10, 35, 2, 3, QColor("#FACC15"), ox, oy);  // lock clasp
    box(p, 6, 30, 10, 4, QColor("#5C2D0C"), ox, oy); // open lid
    px(p, 7, 33, 8, 2, QColor("#FACC15"), ox, oy);   // pile of gold doubloons
    px(p, 9, 32, 4, 2, QColor("#FDE047"), ox, oy);
    px(p, 12, 33, 2, 1, QColor("#EF4444"), ox, oy);  // sparkling ruby
    if (f % 2 == 0) {
      px(p, 8, 29, 1, 1, QColor("#FFFFFF"), ox, oy); // treasure glint
      px(p, 14, 31, 1, 1, QColor("#FEF08A"), ox, oy);
    }
  }

  if (has("holo_planet")) {
    // Hovering glowing holographic ringed planet above a titanium emitter
    box(p, 7, 37, 8, 3, QColor("#475569"), ox, oy);
    px(p, 9, 36, 4, 1, QColor("#38BDF8"), ox, oy);
    const int bob = (f % 2 == 0) ? 0 : -1;
    px(p, 9, 29 + bob, 4, 4, QColor("#38BDF8"), ox, oy);
    px(p, 10, 30 + bob, 2, 2, QColor("#E0F2FE"), ox, oy);
    px(p, 6, 31 + bob, 10, 1, QColor("#7DD3FC"), ox, oy); // holographic ring
  }

  if (has("retro_boombox")) {
    // Classic 80s silver cassette boombox with pulsing neon speakers
    box(p, 5, 32, 13, 8, QColor("#94A3B8"), ox, oy);
    px(p, 7, 30, 9, 2, QColor("#475569"), ox, oy); // carry handle
    const int beat = f % 2;
    box(p, 6, 34, 4, 4, beat ? QColor("#EC4899") : QColor("#18181B"), ox, oy); // left speaker
    box(p, 13, 34, 4, 4, beat ? QColor("#22D3EE") : QColor("#18181B"), ox, oy); // right speaker
    px(p, 10, 35, 3, 2, QColor("#1E293B"), ox, oy); // cassette deck
  }

  // 12. Foreground Holiday Props
  if (has("witch_set")) {
    // Glowing Jack-o'-Lantern pumpkin
    box(p, 51, 33, 8, 7, QColor("#F97316"), ox, oy);
    px(p, 54, 31, 2, 2, QColor("#15803D"), ox, oy); // stem
    const QColor glow = (f % 2 == 0) ? QColor("#FEF08A") : QColor("#FACC15");
    px(p, 53, 35, 1, 1, glow, ox, oy);
    px(p, 56, 35, 1, 1, glow, ox, oy);
    px(p, 53, 37, 4, 1, glow, ox, oy);
  }

  if (has("valentine_set")) {
    // Glass vase + red rose
    box(p, 47, 35, 5, 5, QColor("#E2E8F0"), ox, oy);
    px(p, 49, 31, 1, 4, QColor("#16A34A"), ox, oy);
    box(p, 47, 28, 5, 4, QColor("#EC4899"), ox, oy);
    px(p, 48, 29, 3, 2, QColor("#F43F5E"), ox, oy);
    if (f % 2 == 0) {
      px(p, 19, 15, 2, 2, QColor("#EC4899"), ox, oy);
    }
  }

  if (has("summer_set")) {
    // Tall iced citrus drink with bent pink straw
    box(p, 16, 31, 5, 9, QColor("#38BDF8"), ox, oy);
    px(p, 17, 33, 3, 5, QColor("#FACC15"), ox, oy);
    px(p, 18, 34, 2, 2, QColor("#FFFFFF"), ox, oy); // ice cube
    px(p, 18, 27, 1, 4, QColor("#F472B6"), ox, oy); // straw
    px(p, 19, 27, 2, 1, QColor("#F472B6"), ox, oy);
  }

  if (has("party_set")) {
    px(p, 12 + (f % 3) * 2, 10 + (f % 2) * 2, 2, 2, QColor("#F59E0B"), ox, oy);
    px(p, 46 - (f % 2) * 2, 8 + (f % 3) * 2, 2, 2, QColor("#EC4899"), ox, oy);
    px(p, 20 + (f % 2) * 2, 6 + ((f + 1) % 2) * 2, 2, 2, QColor("#38BDF8"), ox, oy);
  }

  if (has("easter_set")) {
    // Woven Easter basket filled with pastel decorated eggs on left-front desk
    box(p, 6, 35, 9, 5, QColor("#B45309"), ox, oy);
    px(p, 7, 37, 7, 1, QColor("#D97706"), ox, oy);
    px(p, 7, 32, 2, 3, QColor("#F472B6"), ox, oy); // pink egg
    px(p, 9, 31, 3, 4, QColor("#38BDF8"), ox, oy); // blue egg
    px(p, 12, 32, 2, 3, QColor("#FDE047"), ox, oy); // yellow egg
  }

  if (has("stpatricks_set")) {
    // Mini black & gold lucky pot with 3-leaf shamrock clover on right desk
    box(p, 51, 35, 7, 5, QColor("#18181B"), ox, oy);
    px(p, 52, 35, 5, 1, QColor("#FACC15"), ox, oy); // gold rim / coins
    px(p, 54, 32, 1, 3, QColor("#15803D"), ox, oy); // stem
    px(p, 52, 30, 2, 2, QColor("#22C55E"), ox, oy); // left leaf
    px(p, 55, 30, 2, 2, QColor("#22C55E"), ox, oy); // right leaf
    px(p, 53, 28, 3, 2, QColor("#4ADE80"), ox, oy); // top leaf
    if (f % 2 == 0) {
      px(p, 57, 32, 1, 1, QColor("#FEF08A"), ox, oy); // lucky sparkle
    }
  }

  // 12b. Desktop Mascots (all 4 cats when stationary + Fish in Globe always) sit right on top of the desk
  if (keytap::isDesktopMascot(cfg.mascotId) && (!cfg.mascotRoaming || !keytap::mascotCanRoam(cfg.mascotId))) {
    drawMascot(p, cfg.mascotId, rowIdx, f, ox, oy, false);
  }

  // 13. State Overlays (Snooze Zzz, Wake-up !, Flow/Overdrive sparks)
  if (isSnoozing) {
    const int zShift = (f % 2) * 2;
    // Crisp pixel "Z"
    px(p, 35, 13 - zShift, 4, 1, QColor("#93C5FD"), ox, oy);
    px(p, 37, 14 - zShift, 1, 1, QColor("#93C5FD"), ox, oy);
    px(p, 36, 15 - zShift, 1, 1, QColor("#93C5FD"), ox, oy);
    px(p, 35, 16 - zShift, 4, 1, QColor("#93C5FD"), ox, oy);
    // Larger floating "Z"
    px(p, 41, 7 + zShift, 5, 1, QColor("#BFDBFE"), ox, oy);
    px(p, 44, 8 + zShift, 1, 1, QColor("#BFDBFE"), ox, oy);
    px(p, 42, 9 + zShift, 2, 1, QColor("#BFDBFE"), ox, oy);
    px(p, 41, 10 + zShift, 5, 1, QColor("#BFDBFE"), ox, oy);
  } else if (isWaking && f < 2) {
    box(p, 38, 6, 3, 7, QColor("#FACC15"), ox, oy);
    box(p, 38, 14, 3, 3, QColor("#FACC15"), ox, oy);
  } else if (isLooking && f == 1) {
    px(p, 17, 9, 3, 1, QColor("#94A3B8"), ox, oy);
    px(p, 19, 10, 1, 2, QColor("#94A3B8"), ox, oy);
    px(p, 18, 13, 1, 1, QColor("#94A3B8"), ox, oy);
  }

  if (isFlow && f % 2 == 0) {
    px(p, 32, 30, 2, 2, QColor("#3DAEE9"), ox, oy);
  }
  if (isOverdrive) {
    const QColor sparkColor = (f % 2 == 0) ? QColor("#F67400") : QColor("#3DAEE9");
    px(p, 30 + (f % 3) * 2, 29 - (f % 2) * 2, 2, 2, sparkColor, ox, oy);
    px(p, 36 - (f % 2) * 2, 27, 2, 2, QColor("#FBBF24"), ox, oy);
  }
  if (cfg.characterId == QLatin1String("pixel_wizard") && isTyping) {
    px(p, 30 + (f % 2) * 2, 31, 2, 2, QColor("#C084FC"), ox, oy);
  }
}


} // namespace keytap::sprite
