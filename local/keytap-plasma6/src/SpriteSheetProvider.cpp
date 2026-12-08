#include "SpriteSheetProvider.hpp"
#include "CustomizationCatalog.hpp"
#include "GamificationEngine.hpp"

#include <QPainter>
#include <QSet>
#include <QtMath>

namespace {

constexpr int kGridW = 44;     // 12px side-room area + 32px desk scene
constexpr int kGridH = 32;
constexpr int kCellScale = 6;  // 264x192 per cell (exact 1:1 native pixels at 2x widget size)
constexpr int kRows = 8;       // 0:idle, 1:steady, 2:flow, 3:overdrive, 4:look, 5:stretch, 6:snooze, 7:wake

struct RenderConfig {
  QString characterId;
  QString outfitId;
  QString desktopId;
  QString mascotId;
  QString backgroundId;
  QSet<QString> accessories;
  QString customColorHex;
  bool showCoffeeSteam = true;
};

void px(QPainter& p, double x, double y, double w, double h, const QColor& color, int ox, int oy) {
  p.fillRect(
    qRound((x + ox) * kCellScale),
    qRound((y + oy) * kCellScale),
    qRound(w * kCellScale),
    qRound(h * kCellScale),
    color
  );
}

// Draws room backgrounds cleanly on the LEFT SIDE of the desk (x = 1..12)
void drawSideBackground(QPainter& p, const QString& bgId, int f, int ox, int oy) {
  if (bgId == QLatin1String("none") || bgId.isEmpty()) {
    return;
  }

  if (bgId == QLatin1String("city_window")) {
    px(p, 1, 4, 11, 16, QColor("#334155"), ox, oy); // outer frame
    px(p, 2, 5, 9, 14, QColor("#0F172A"), ox, oy);  // night sky
    px(p, 8, 6, 2, 2, QColor("#FEF08A"), ox, oy);   // moon
    px(p, 4, 7, 1, 1, (f % 2 == 0) ? QColor("#E2E8F0") : QColor("#94A3B8"), ox, oy);
    px(p, 6, 6, 1, 1, (f % 2 == 1) ? QColor("#E2E8F0") : QColor("#64748B"), ox, oy);
    // City skyline
    px(p, 2, 13, 3, 6, QColor("#1E293B"), ox, oy);
    px(p, 5, 11, 3, 8, QColor("#1E293B"), ox, oy);
    px(p, 8, 14, 3, 5, QColor("#1E293B"), ox, oy);
    px(p, 3, 14, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 6, 12, 1, 1, QColor("#38BDF8"), ox, oy);
    px(p, 6, 15, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 9, 16, 1, 1, QColor("#FACC15"), ox, oy);
    // Crossbars & sill
    px(p, 6, 5, 1, 14, QColor("#334155"), ox, oy);
    px(p, 2, 11, 9, 1, QColor("#334155"), ox, oy);
    px(p, 1, 20, 11, 1, QColor("#64748B"), ox, oy);
  } else if (bgId == QLatin1String("day_window")) {
    px(p, 1, 4, 11, 16, QColor("#CBD5E1"), ox, oy);
    px(p, 2, 5, 9, 14, QColor("#38BDF8"), ox, oy);
    px(p, 8, 6, 2, 2, QColor("#FDE047"), ox, oy); // sun
    // Drifting clouds
    const int cx = 2 + (f % 3);
    px(p, cx, 8, 4, 2, QColor("#F8FAFC"), ox, oy);
    px(p, cx + 1, 7, 2, 1, QColor("#F8FAFC"), ox, oy);
    px(p, 2, 16, 9, 3, QColor("#86EFAC"), ox, oy); // distant hills
    px(p, 6, 5, 1, 14, QColor("#E2E8F0"), ox, oy);
    px(p, 2, 11, 9, 1, QColor("#E2E8F0"), ox, oy);
    px(p, 1, 20, 11, 1, QColor("#94A3B8"), ox, oy);
  } else if (bgId == QLatin1String("bookshelf")) {
    // Tall floor-to-top wooden bookcase standing beside the desk
    px(p, 1, 4, 11, 26, QColor("#5C4033"), ox, oy);
    px(p, 2, 5, 9, 6, QColor("#3E2723"), ox, oy);
    px(p, 2, 12, 9, 6, QColor("#3E2723"), ox, oy);
    px(p, 2, 19, 9, 6, QColor("#3E2723"), ox, oy);
    px(p, 2, 26, 9, 3, QColor("#3E2723"), ox, oy);
    // Shelf 1 books
    px(p, 2, 6, 2, 5, QColor("#EF4444"), ox, oy);
    px(p, 4, 7, 1, 4, QColor("#3B82F6"), ox, oy);
    px(p, 5, 6, 2, 5, QColor("#10B981"), ox, oy);
    px(p, 8, 7, 2, 4, QColor("#F59E0B"), ox, oy);
    // Shelf 2 books
    px(p, 2, 13, 2, 5, QColor("#06B6D4"), ox, oy);
    px(p, 4, 14, 2, 4, QColor("#EC4899"), ox, oy);
    px(p, 7, 13, 2, 5, QColor("#EAB308"), ox, oy);
    px(p, 9, 14, 2, 4, QColor("#8B5CF6"), ox, oy);
    // Shelf 3 books + mini globe
    px(p, 2, 20, 2, 5, QColor("#6366F1"), ox, oy);
    px(p, 4, 21, 2, 4, QColor("#14B8A6"), ox, oy);
    px(p, 8, 22, 2, 2, QColor("#38BDF8"), ox, oy);
    px(p, 8, 24, 2, 1, QColor("#94A3B8"), ox, oy);
  } else if (bgId == QLatin1String("string_lights")) {
    // Vertical glowing fairy-light curtain & standing floor lamp on the left side
    px(p, 2, 3, 9, 1, QColor("#475569"), ox, oy);
    for (int col = 0; col < 3; ++col) {
      const int sx = 3 + col * 3;
      px(p, sx, 4, 1, 18, QColor(71, 85, 105, 120), ox, oy);
      for (int row = 0; row < 4; ++row) {
        const int sy = 6 + row * 4;
        const bool bright = ((col + row + f) % 2 == 0);
        px(p, sx, sy, 1, 1, bright ? QColor("#FDE047") : QColor("#F59E0B"), ox, oy);
        px(p, sx - 1, sy, 3, 1, bright ? QColor(253, 224, 71, 75) : QColor(245, 158, 11, 35), ox, oy);
      }
    }
  } else if (bgId == QLatin1String("neon_studio")) {
    // Tall acoustic panel & neon light tower standing on the left side
    px(p, 1, 4, 11, 25, QColor("#0F172A"), ox, oy);
    px(p, 2, 6, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 7, 6, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 2, 13, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 7, 13, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 2, 20, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 7, 20, 4, 5, QColor("#1E293B"), ox, oy);
    const QColor bar = (f % 2 == 0) ? QColor("#EC4899") : QColor("#38BDF8");
    px(p, 1, 4, 1, 25, bar, ox, oy);
    px(p, 11, 4, 1, 25, bar, ox, oy);
    px(p, 2, 4, 9, 1, bar, ox, oy);
  }
}

void drawFloorMascot(QPainter& p, const QString& mascotId, int f, int ox, int oy) {
  if (mascotId == QLatin1String("none") || mascotId.isEmpty()) {
    return;
  }

  if (mascotId == QLatin1String("floor_cat")) {
    px(p, 8, 26, 5, 3, QColor("#1E293B"), ox, oy);
    px(p, 9, 27, 3, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 8, 25, 1, 1, QColor("#1E293B"), ox, oy);
    px(p, 10, 25, 1, 1, QColor("#1E293B"), ox, oy);
    px(p, 9, 26, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 13, (f % 2 == 0) ? 27 : 26, 2, 1, QColor("#1E293B"), ox, oy);
  } else if (mascotId == QLatin1String("corgi_pup")) {
    px(p, 19, 26, 5, 3, QColor("#E67E22"), ox, oy);
    px(p, 20, 27, 3, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 19, 25, 1, 1, QColor("#BA5F13"), ox, oy);
    px(p, 21, 25, 1, 1, QColor("#BA5F13"), ox, oy);
    px(p, 20, 26, 1, 1, QColor("#1E293B"), ox, oy);
    px(p, 24, (f % 2 == 0) ? 26 : 27, 1, 1, QColor("#F8FAFC"), ox, oy);
  } else if (mascotId == QLatin1String("mini_roomba")) {
    static constexpr int kPosX[] = {9, 13, 17, 13};
    const int rx = kPosX[f];
    px(p, rx, 27, 6, 2, QColor("#334155"), ox, oy);
    px(p, rx + 1, 27, 4, 1, QColor("#475569"), ox, oy);
    px(p, rx + 2, 27, 2, 1, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#22C55E"), ox, oy);
  } else if (mascotId == QLatin1String("pixel_slime")) {
    const int hopY = (f == 1 || f == 2) ? -1 : 0;
    px(p, 13, 26 + hopY, 5, 3, QColor(34, 197, 94, 220), ox, oy);
    px(p, 14, 25 + hopY, 3, 1, QColor(74, 222, 128, 220), ox, oy);
    px(p, 14, 27 + hopY, 1, 1, QColor("#0F172A"), ox, oy);
    px(p, 16, 27 + hopY, 1, 1, QColor("#0F172A"), ox, oy);
  } else if (mascotId == QLatin1String("baby_dragon")) {
    px(p, 9, 26, 5, 3, QColor("#7C3AED"), ox, oy);
    px(p, 8, 25, 2, 2, QColor("#8B5CF6"), ox, oy);
    px(p, 8, 25, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 11, (f % 2 == 0) ? 25 : 24, 2, 2, QColor("#A855F7"), ox, oy);
    if (f == 2) {
      px(p, 6, 26, 2, 1, QColor("#F97316"), ox, oy);
    }
  }
}

void drawWorkerFrame(QPainter& p, int rowIdx, int frame, const RenderConfig& cfg, int cellOx, int cellOy) {
  const auto& outfit = keytap::findOutfit(cfg.outfitId);
  const auto& desk = keytap::findDesktop(cfg.desktopId);
  const int f = ((frame % 4) + 4) % 4;
  const auto has = [&cfg](const char* id) {
    return cfg.accessories.contains(QString::fromLatin1(id));
  };

  const bool hasSideBg = !cfg.backgroundId.isEmpty() && cfg.backgroundId != QLatin1String("none");
  // Place desk at +12 when side background is active, or centered (+6) when transparent
  const int ox = cellOx + (hasSideBg ? 12 : 6);
  const int oy = cellOy;

  // 0. Side Room Background (left of the desk, never behind the character/desk)
  if (hasSideBg) {
    drawSideBackground(p, cfg.backgroundId, f, cellOx, cellOy);
  }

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
    lookShiftX = (f == 1) ? -1 : ((f == 3) ? 1 : 0);
  } else if (isStretching) {
    headBobY = (f == 1 || f == 2) ? -3 : -2;
  } else if (isSnoozing) {
    headBobY = (f % 2 == 0) ? 3 : 4;
  } else if (isWaking) {
    headBobY = (f == 0) ? -2 : ((f == 1) ? -1 : 0);
  }

  const bool isSipping = isIdle && f == 2 && (has("coffee_mug") || has("valentine_set"));
  const bool isBlinking = (isIdle && f == 3) || isSnoozing;

  // 1. Back-left props: Warm Desk Lamp & Mini Christmas Tree
  if (has("desk_lamp")) {
    px(p, 2, 18, 3, 2, QColor("#475569"), ox, oy);
    px(p, 3, 10, 1, 8, QColor("#64748B"), ox, oy);
    px(p, 3, 9, 4, 1, QColor("#64748B"), ox, oy);
    px(p, 6, 9, 3, 2, QColor("#94A3B8"), ox, oy);
    px(p, 6, 11, 3, 1, QColor("#FBBF24"), ox, oy);
    px(p, 5, 12, 4, 1, QColor(251, 191, 36, 56), ox, oy);
    px(p, 5, 13, 5, 2, QColor(251, 191, 36, 32), ox, oy);
  }

  if (has("santa_set")) {
    px(p, 4, 18, 2, 2, QColor("#78350F"), ox, oy);
    px(p, 2, 16, 6, 2, QColor("#15803D"), ox, oy);
    px(p, 3, 14, 4, 2, QColor("#16A34A"), ox, oy);
    px(p, 4, 12, 2, 2, QColor("#22C55E"), ox, oy);
    px(p, 4, 11, 2, 1, QColor("#FACC15"), ox, oy);
    px(p, (f % 2 == 0) ? 3 : 6, 16, 1, 1, QColor("#EF4444"), ox, oy);
    px(p, (f % 2 == 0) ? 5 : 4, 14, 1, 1, QColor("#38BDF8"), ox, oy);
  }

  // 2. Chair backrest
  if (cfg.characterId == QLatin1String("cozy_bot")) {
    px(p, 11, 15, 8, 5, QColor("#334155"), ox, oy);
    px(p, 12, 14, 6, 1, QColor("#38BDF8"), ox, oy);
  } else {
    px(p, 11, 13, 8, 7, chairColor, ox, oy);
    px(p, 12, 12, 6, 1, chairColor, ox, oy);
    px(p, 12, 13, 6, 1, QColor("#475569"), ox, oy);
  }

  // 3. Character Torso & Outfit
  const int torsoTop = 14 + (isStretching ? -2 : (isSnoozing ? 2 : headBobY));
  const int torsoH = isStretching ? 8 : (isSnoozing ? 4 : 6);
  px(p, 11, torsoTop, 8, torsoH, shirtColor, ox, oy);
  px(p, 11, torsoTop, 2, torsoH, shirtShadow, ox, oy);
  px(p, 17, torsoTop + 1, 2, qMax(1, torsoH - 1), shirtShadow, ox, oy);
  px(p, 14, torsoTop, 2, 2, collarColor, ox, oy);

  if (cfg.outfitId == QLatin1String("holiday_sweater")) {
    px(p, 12, torsoTop + 2, 6, 1, QColor("#FACC15"), ox, oy);
    px(p, 13, torsoTop + 3, 1, 1, QColor("#22C55E"), ox, oy);
    px(p, 16, torsoTop + 3, 1, 1, QColor("#22C55E"), ox, oy);
  } else if (cfg.outfitId == QLatin1String("spooky_cloak")) {
    px(p, 10, torsoTop, 1, torsoH - 1, shirtShadow, ox, oy);
    px(p, 19, torsoTop, 1, torsoH - 1, shirtShadow, ox, oy);
    px(p, 14, torsoTop + 1, 2, 1, QColor("#F97316"), ox, oy);
  }

  // 4. Character Head
  const int hx = lookShiftX;
  if (cfg.characterId == QLatin1String("desk_cat")) {
    const QColor fur("#E67E22");
    const QColor furDark("#BA5F13");
    const QColor muzzle("#FDEBD0");
    px(p, 11 + hx, 5 + headBobY, 2, 2, fur, ox, oy);
    px(p, 17 + hx, 5 + headBobY, 2, 2, fur, ox, oy);
    px(p, 12 + hx, 6 + headBobY, 1, 1, QColor("#F472B6"), ox, oy);
    px(p, 17 + hx, 6 + headBobY, 1, 1, QColor("#F472B6"), ox, oy);
    px(p, 11 + hx, 7 + headBobY, 8, 6, fur, ox, oy);
    px(p, 14 + hx, 7 + headBobY, 2, 1, furDark, ox, oy);
    px(p, 13 + hx, 10 + headBobY, 4, 2, muzzle, ox, oy);
    px(p, 15 + hx, 10 + headBobY, 1, 1, QColor("#F472B6"), ox, oy);
    if (!isBlinking) {
      px(p, 13 + hx, 9 + headBobY, 1, 1, QColor("#1E293B"), ox, oy);
      px(p, 17 + hx, 9 + headBobY, 1, 1, QColor("#1E293B"), ox, oy);
    } else {
      px(p, 13 + hx, 9 + headBobY, 1, 1, furDark, ox, oy);
      px(p, 17 + hx, 9 + headBobY, 1, 1, furDark, ox, oy);
    }
  } else if (cfg.characterId == QLatin1String("cozy_bot")) {
    px(p, 15 + hx, 3 + headBobY, 1, 3, QColor("#94A3B8"), ox, oy);
    px(p, 15 + hx, 2 + headBobY, 1, 1, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#F67400"), ox, oy);
    px(p, 11 + hx, 6 + headBobY, 8, 7, QColor("#94A3B8"), ox, oy);
    px(p, 11 + hx, 6 + headBobY, 8, 1, QColor("#CBD5E1"), ox, oy);
    px(p, 12 + hx, 7 + headBobY, 6, 5, QColor("#0F172A"), ox, oy);
    const QColor eyeCol = isOverdrive ? QColor("#F67400") : (isSnoozing ? QColor("#64748B") : QColor("#22D3EE"));
    if (!isBlinking) {
      px(p, 13 + hx, 9 + headBobY, 1, 2, eyeCol, ox, oy);
      px(p, 16 + hx, 9 + headBobY, 1, 2, eyeCol, ox, oy);
    } else {
      px(p, 13 + hx, 10 + headBobY, 1, 1, eyeCol, ox, oy);
      px(p, 16 + hx, 10 + headBobY, 1, 1, eyeCol, ox, oy);
    }
  } else {
    px(p, 14 + hx, 12 + headBobY, 2, 2, skinShadow, ox, oy);
    px(p, 12 + hx, 6 + headBobY, 6, 6, skinColor, ox, oy);
    px(p, 12 + hx, 11 + headBobY, 6, 1, skinShadow, ox, oy);
    px(p, 11 + hx, 4 + headBobY, 7, 2, hairColor, ox, oy);
    px(p, 11 + hx, 6 + headBobY, 2, 3, hairColor, ox, oy);
    px(p, 12 + hx, 4 + headBobY, 4, 1, hairHighlight, ox, oy);

    if (!isBlinking) {
      const int eyeOff = isLooking ? lookShiftX : 0;
      px(p, 14 + hx + eyeOff, 8 + headBobY, 1, 1, QColor("#1E293B"), ox, oy);
      px(p, 17 + hx + eyeOff, 8 + headBobY, 1, 1, QColor("#1E293B"), ox, oy);
    } else {
      px(p, 14 + hx, 9 + headBobY, 1, 1, QColor("#64748B"), ox, oy);
      px(p, 17 + hx, 9 + headBobY, 1, 1, QColor("#64748B"), ox, oy);
    }

    if (isFlow || isOverdrive) {
      px(p, 15 + hx, 8 + headBobY, 2, 1, QColor(61, 174, 233, 115), ox, oy);
    }

    if (cfg.characterId == QLatin1String("headphone_dev")) {
      px(p, 11 + hx, 4 + headBobY, 7, 1, QColor("#3DAEE9"), ox, oy);
      px(p, 10 + hx, 7 + headBobY, 2, 3, QColor("#1E293B"), ox, oy);
      px(p, 10 + hx, 8 + headBobY, 1, 1, QColor("#3DAEE9"), ox, oy);
    } else if (cfg.characterId == QLatin1String("pixel_wizard")) {
      px(p, 13 + hx, 11 + headBobY, 4, 3, QColor("#E2E8F0"), ox, oy);
      px(p, 10 + hx, 5 + headBobY, 10, 1, QColor("#6D28D9"), ox, oy);
      px(p, 12 + hx, 3 + headBobY, 6, 2, QColor("#7C3AED"), ox, oy);
      px(p, 13 + hx, 1 + headBobY, 4, 2, QColor("#8B5CF6"), ox, oy);
      px(p, 12 + hx, 4 + headBobY, 6, 1, QColor("#FACC15"), ox, oy);
    }
  }

  // 4b. Wearable Holiday Hats & Sunglasses
  if (has("santa_set")) {
    px(p, 11 + hx, 5 + headBobY, 8, 1, QColor("#F8FAFC"), ox, oy);
    px(p, 12 + hx, 3 + headBobY, 6, 2, QColor("#DC2626"), ox, oy);
    px(p, 13 + hx, 2 + headBobY, 4, 1, QColor("#DC2626"), ox, oy);
    px(p, 17 + hx, 2 + headBobY, 2, 2, QColor("#F8FAFC"), ox, oy);
  }
  if (has("witch_set")) {
    px(p, 10 + hx, 5 + headBobY, 10, 1, QColor("#1E1B4B"), ox, oy);
    px(p, 12 + hx, 4 + headBobY, 6, 1, QColor("#F97316"), ox, oy);
    px(p, 13 + hx, 2 + headBobY, 4, 2, QColor("#312E81"), ox, oy);
    px(p, 14 + hx, 1 + headBobY, 2, 1, QColor("#312E81"), ox, oy);
  }
  if (has("party_set")) {
    px(p, 13 + hx, 4 + headBobY, 4, 1, QColor("#EC4899"), ox, oy);
    px(p, 14 + hx, 2 + headBobY, 2, 2, QColor("#F59E0B"), ox, oy);
    px(p, 14 + hx, 1 + headBobY, 2, 1, QColor("#38BDF8"), ox, oy);
  }
  if (has("summer_set")) {
    px(p, 13 + hx, 8 + headBobY, 5, 1, QColor("#0F172A"), ox, oy);
    px(p, 13 + hx, 8 + headBobY, 2, 1, QColor("#06B6D4"), ox, oy);
    px(p, 16 + hx, 8 + headBobY, 2, 1, QColor("#06B6D4"), ox, oy);
  }

  // 5. Secondary Vertical Monitor
  if (has("dual_monitor")) {
    px(p, 26, 7, 4, 11, QColor("#1E293B"), ox, oy);
    px(p, 27, 8, 2, 9, QColor("#0F172A"), ox, oy);
    const int scrollOffset = isTyping ? (f % 3) : 0;
    px(p, 27, 9 + scrollOffset, 2, 1, QColor("#3DAEE9"), ox, oy);
    px(p, 27, 11 + (scrollOffset % 2), 1, 1, QColor("#27AE60"), ox, oy);
    px(p, 27, 14, 2, 1, QColor("#64748B"), ox, oy);
    px(p, 27, 18, 2, 2, QColor("#334155"), ox, oy);
  }

  // 6. Main Computer Monitor
  px(p, 22, 17, 2, 3, QColor("#334155"), ox, oy);
  px(p, 20, 19, 6, 1, QColor("#475569"), ox, oy);
  px(p, 19, 9, 8, 8, QColor("#1E293B"), ox, oy);
  px(p, 19, 9, 8, 1, QColor("#475569"), ox, oy);
  const QColor screenBg = isSnoozing ? QColor("#0A0F1A")
    : (isOverdrive ? QColor("#14263C") : (isFlow ? QColor("#122234") : QColor("#0F1B29")));
  px(p, 20, 10, 6, 6, screenBg, ox, oy);
  if (!isSnoozing) {
    const QColor lineGlow = isOverdrive ? QColor("#F67400")
      : (isFlow ? QColor("#3FB950") : QColor("#3DAEE9"));
    px(p, 21, 11, 3 + (f % 2), 1, lineGlow, ox, oy);
    px(p, 21, 13, 2 + ((f + 1) % 3), 1, QColor("#7DD3FC"), ox, oy);
    if (isTyping) {
      px(p, 21, 15, 2 + (f % 3), 1, QColor("#94A3B8"), ox, oy);
    }
  } else {
    px(p, 21 + (f % 4), 12 + (f % 2), 1, 1, QColor("#475569"), ox, oy);
  }

  // 7. Selected Desktop Surface & Legs
  px(p, 2, 20, 28, 2, QColor(desk.topColor), ox, oy);
  px(p, 2, 20, 28, 1, QColor(desk.lipColor), ox, oy);
  px(p, 3, 22, 26, 2, QColor(desk.apronColor), ox, oy);
  px(p, 4, 24, 2, 6, QColor(desk.legColor), ox, oy);
  px(p, 26, 24, 2, 6, QColor(desk.legColor), ox, oy);
  px(p, 3, 29, 26, 1, QColor(15, 23, 42, 90), ox, oy);

  if (cfg.desktopId == QLatin1String("rgb_cyber")) {
    static const QColor kRgbCycle[] = {
      QColor("#38BDF8"), QColor("#A855F7"), QColor("#EC4899"), QColor("#22C55E")
    };
    px(p, 2, 21, 28, 1, kRgbCycle[f], ox, oy);
  } else if (cfg.desktopId == QLatin1String("winter_frost")) {
    px(p, 3, 20, 4, 1, QColor("#FFFFFF"), ox, oy);
    px(p, 11, 20, 5, 1, QColor("#FFFFFF"), ox, oy);
    px(p, 23, 20, 5, 1, QColor("#FFFFFF"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("sakura_wood")) {
    px(p, 5, 20, 1, 1, QColor("#F472B6"), ox, oy);
    px(p, 25, 20, 1, 1, QColor("#F472B6"), ox, oy);
  } else if (cfg.desktopId == QLatin1String("marble_white")) {
    px(p, 8, 20, 3, 1, QColor("#CBD5E1"), ox, oy);
    px(p, 18, 21, 4, 1, QColor("#CBD5E1"), ox, oy);
  }

  if (has("desk_mat")) {
    px(p, 11, 20, 12, 1, QColor("#1E293B"), ox, oy);
    px(p, 11, 21, 12, 1, QColor("#334155"), ox, oy);
  }

  if (has("rgb_strip")) {
    static const QColor kStripColors[] = {
      QColor(168, 85, 247, 180), QColor(56, 189, 248, 180),
      QColor(236, 72, 153, 180), QColor(34, 197, 94, 180)
    };
    px(p, 6, 24, 20, 1, kStripColors[f], ox, oy);
    px(p, 6, 25, 20, 1, kStripColors[f].darker(140), ox, oy);
  }

  // 7b. Floor Mascot
  drawFloorMascot(p, cfg.mascotId, f, ox, oy);

  // 8. Keyboard
  const double kbShakeY = (isOverdrive && f % 2 == 1) ? -0.5 : 0.0;
  if (has("mech_keyboard")) {
    px(p, 14, 19 + kbShakeY, 7, 2, QColor("#1E293B"), ox, oy);
    px(p, 14, 19 + kbShakeY, 1, 1, QColor("#3DAEE9"), ox, oy);
    px(p, 16, 19 + kbShakeY, 4, 1, QColor("#CBD5E1"), ox, oy);
  } else {
    px(p, 14, 19 + kbShakeY, 6, 1, QColor("#CBD5E1"), ox, oy);
    px(p, 14, 20 + kbShakeY, 6, 1, QColor("#475569"), ox, oy);
  }

  // 9. Arms & Animated Hands / Paws
  const QColor handColor = (cfg.characterId == QLatin1String("desk_cat"))
    ? QColor("#FDEBD0")
    : (cfg.characterId == QLatin1String("cozy_bot") ? QColor("#CBD5E1") : skinColor);

  if (isStretching) {
    const int armY = (f == 1 || f == 2) ? 5 : 7;
    px(p, 9, armY + 3, 2, 5, shirtColor, ox, oy);
    px(p, 9, armY, 2, 3, handColor, ox, oy);
    px(p, 19, armY + 3, 2, 5, shirtColor, ox, oy);
    px(p, 19, armY, 2, 3, handColor, ox, oy);
  } else if (isSnoozing) {
    px(p, 12, 18, 6, 2, shirtColor, ox, oy);
    px(p, 14, 18, 2, 1, handColor, ox, oy);
  } else if (isSipping) {
    px(p, 9, 13, 3, 2, shirtColor, ox, oy);
    px(p, 11, 11, 2, 2, handColor, ox, oy);
    px(p, 16, 18, 2, 2, handColor, ox, oy);
  } else {
    const bool leftUp = isTyping ? (isOverdrive ? (f % 2 == 0) : (f == 0 || f == 2)) : false;
    const bool rightUp = isTyping ? (isOverdrive ? (f % 2 == 1) : (f == 1 || f == 3)) : false;
    px(p, 12, 17, 3, 2, shirtColor, ox, oy);
    px(p, 14, leftUp ? 17 : 18, 2, 2, handColor, ox, oy);
    px(p, 16, 17, 2, 2, shirtShadow, ox, oy);
    px(p, 17, rightUp ? 17 : 18, 2, 2, handColor, ox, oy);
  }

  // 10. Coffee Mug / Valentine Heart Mug
  if (has("coffee_mug") || has("valentine_set")) {
    const int mugX = isSipping ? 10 : 7;
    const int mugY = isSipping ? 11 : 17;
    const QColor mugBody = has("valentine_set") ? QColor("#F472B6") : QColor("#F8FAFC");
    const QColor mugShade = has("valentine_set") ? QColor("#DB2777") : QColor("#CBD5E1");
    px(p, mugX, mugY, 3, 3, mugBody, ox, oy);
    px(p, mugX + 2, mugY, 1, 3, mugShade, ox, oy);
    px(p, mugX - 1, mugY + 1, 1, 1, mugShade, ox, oy);
    px(p, mugX, mugY, 3, 1, QColor("#6F4E37"), ox, oy);

    if (cfg.showCoffeeSteam && !isSnoozing) {
      const QColor steamColor(226, 232, 240, 175);
      const QColor steamLight(226, 232, 240, 90);
      const int shiftX = (f % 2 == 0) ? 0 : 1;
      px(p, mugX + shiftX, mugY - 2, 1, 1, steamColor, ox, oy);
      px(p, mugX + 1 - shiftX, mugY - 3, 1, 1, steamColor, ox, oy);
      px(p, mugX + shiftX, mugY - 4, 1, 1, steamLight, ox, oy);
      if (isFlow || isOverdrive) {
        px(p, mugX + 2 - shiftX, mugY - 5, 1, 1, steamLight, ox, oy);
      }
    }
  }

  // 11. Foreground Everyday Props
  if (has("succulent")) {
    px(p, 3, 18, 3, 2, QColor("#C26D4A"), ox, oy);
    px(p, 3, 18, 3, 1, QColor("#D88563"), ox, oy);
    px(p, 3, 16, 1, 2, QColor("#2F855A"), ox, oy);
    px(p, 4, 15, 1, 3, QColor("#38A169"), ox, oy);
    px(p, 5, 16, 1, 2, QColor("#276749"), ox, oy);
  }

  if (has("smartphone")) {
    px(p, 10, 17, 2, 3, QColor("#1E293B"), ox, oy);
    px(p, 10, 17, 2, 2, (f == 2) ? QColor("#38BDF8") : QColor("#0F172A"), ox, oy);
    px(p, 11, 17, 1, 1, (f % 2 == 0) ? QColor("#22C55E") : QColor("#38BDF8"), ox, oy);
  }

  if (has("studio_mic")) {
    px(p, 2, 19, 2, 1, QColor("#334155"), ox, oy);
    px(p, 2, 13, 1, 6, QColor("#475569"), ox, oy);
    px(p, 3, 12, 7, 1, QColor("#64748B"), ox, oy);
    px(p, 9, 13, 3, 2, QColor("#1E293B"), ox, oy);
    px(p, 11, 13, 1, 1, (f % 2 == 0) ? QColor("#EF4444") : QColor("#991B1B"), ox, oy);
  }

  if (has("snack_bowl")) {
    px(p, 5, 18, 3, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 5, 17, 3, 1, QColor("#F59E0B"), ox, oy);
    px(p, 6, 17, 1, 1, QColor("#FDE047"), ox, oy);
  }

  if (has("headphones_stand")) {
    px(p, 6, 19, 3, 1, QColor("#475569"), ox, oy);
    px(p, 7, 15, 1, 4, QColor("#64748B"), ox, oy);
    px(p, 6, 15, 3, 1, QColor("#1E293B"), ox, oy);
    px(p, 6, 16, 1, 2, QColor("#3DAEE9"), ox, oy);
    px(p, 8, 16, 1, 2, QColor("#3DAEE9"), ox, oy);
  }

  if (has("rubber_duck")) {
    px(p, 11, 18, 3, 2, QColor("#FACC15"), ox, oy);
    px(p, 12, 17, 2, 1, QColor("#FDE047"), ox, oy);
    px(p, 14, 18, 1, 1, QColor("#F97316"), ox, oy);
  }

  if (has("pomodoro_clock")) {
    px(p, 26, 18, 3, 2, QColor("#334155"), ox, oy);
    px(p, 27, 18, 1, 1, isTyping ? QColor("#DA4453") : QColor("#94A3B8"), ox, oy);
  }

  // 12. Foreground Holiday Props
  if (has("witch_set")) {
    px(p, 26, 17, 3, 3, QColor("#F97316"), ox, oy);
    px(p, 27, 16, 1, 1, QColor("#15803D"), ox, oy);
    px(p, 27, 18, 1, 1, (f % 2 == 0) ? QColor("#FDE047") : QColor("#FBBF24"), ox, oy);
  }

  if (has("valentine_set")) {
    px(p, 24, 18, 2, 2, QColor("#E2E8F0"), ox, oy);
    px(p, 24, 16, 1, 2, QColor("#16A34A"), ox, oy);
    px(p, 24, 15, 2, 1, QColor("#EC4899"), ox, oy);
    if (f % 2 == 0) {
      px(p, 10, 8, 1, 1, QColor("#EC4899"), ox, oy);
    }
  }

  if (has("summer_set")) {
    px(p, 9, 16, 2, 4, QColor("#38BDF8"), ox, oy);
    px(p, 9, 17, 2, 2, QColor("#FACC15"), ox, oy);
    px(p, 10, 14, 1, 2, QColor("#F472B6"), ox, oy);
  }

  if (has("party_set")) {
    px(p, 6 + (f % 3), 5 + (f % 2), 1, 1, QColor("#F59E0B"), ox, oy);
    px(p, 23 - (f % 2), 4 + (f % 3), 1, 1, QColor("#EC4899"), ox, oy);
    px(p, 10 + (f % 2), 3 + ((f + 1) % 2), 1, 1, QColor("#38BDF8"), ox, oy);
  }

  // 13. State Overlays (Snooze Zzz, Wake-up !, Flow/Overdrive sparks)
  if (isSnoozing) {
    const int zShift = f % 2;
    px(p, 17, 7 - zShift, 2, 1, QColor("#93C5FD"), ox, oy);
    px(p, 18, 8 - zShift, 1, 1, QColor("#93C5FD"), ox, oy);
    px(p, 17, 9 - zShift, 2, 1, QColor("#93C5FD"), ox, oy);
    px(p, 20, 4 + zShift, 2, 1, QColor("#BFDBFE"), ox, oy);
    px(p, 20, 5 + zShift, 2, 1, QColor("#BFDBFE"), ox, oy);
  } else if (isWaking && f < 2) {
    px(p, 19, 3, 1, 3, QColor("#FACC15"), ox, oy);
    px(p, 19, 7, 1, 1, QColor("#FACC15"), ox, oy);
  } else if (isLooking && f == 1) {
    px(p, 9, 5, 1, 1, QColor("#94A3B8"), ox, oy);
    px(p, 9, 7, 1, 1, QColor("#94A3B8"), ox, oy);
  }

  if (isFlow && f % 2 == 0) {
    px(p, 16, 15, 1, 1, QColor("#3DAEE9"), ox, oy);
  }
  if (isOverdrive) {
    const QColor sparkColor = (f % 2 == 0) ? QColor("#F67400") : QColor("#3DAEE9");
    px(p, 15 + (f % 3), 15 - (f % 2), 1, 1, sparkColor, ox, oy);
    px(p, 18 - (f % 2), 14, 1, 1, QColor("#FBBF24"), ox, oy);
  }
  if (cfg.characterId == QLatin1String("pixel_wizard") && isTyping) {
    px(p, 15 + (f % 2), 16, 1, 1, QColor("#C084FC"), ox, oy);
  }
}

} // namespace

SpriteSheetProvider::SpriteSheetProvider(GamificationEngine* engine)
  : QQuickImageProvider(QQuickImageProvider::Image),
    m_engine(engine) {}

QImage SpriteSheetProvider::requestImage(const QString& /*id*/, QSize* size, const QSize& /*requestedSize*/) {
  constexpr int kSheetW = kGridW * 4 * kCellScale;       // 1056 (4 cols * 264)
  constexpr int kSheetH = kGridH * kRows * kCellScale;   // 1536 (8 rows * 192)
  QImage sheet(kSheetW, kSheetH, QImage::Format_ARGB32_Premultiplied);
  sheet.fill(Qt::transparent);

  RenderConfig cfg;
  if (m_engine) {
    cfg.characterId = m_engine->equippedCharacterId();
    cfg.outfitId = m_engine->equippedOutfitId();
    cfg.desktopId = m_engine->equippedDesktopId();
    cfg.mascotId = m_engine->equippedMascotId();
    cfg.backgroundId = m_engine->equippedBackgroundId();
    const QStringList acc = m_engine->equippedAccessories();
    cfg.accessories = QSet<QString>(acc.begin(), acc.end());
    cfg.customColorHex = m_engine->customColorHex();
    cfg.showCoffeeSteam = m_engine->showCoffeeSteam();
  }

  QPainter painter(&sheet);
  painter.setRenderHint(QPainter::Antialiasing, false);

  for (int row = 0; row < kRows; ++row) {
    for (int col = 0; col < 4; ++col) {
      drawWorkerFrame(painter, row, col, cfg, col * kGridW, row * kGridH);
    }
  }

  if (size) {
    *size = sheet.size();
  }
  return sheet;
}
