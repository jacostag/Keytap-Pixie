// SPDX-License-Identifier: GPL-3.0-or-later
#include "SpriteRenderCommon.hpp"
#include "SceneLayout.hpp"

namespace keytap::sprite {

// 1. State-Reactive Mascots (Floor, Desktop Cats, Fish in Globe, Snake, Rat, Spider)
//    rowIdx: 0=idle, 1=steady, 2=flow, 3=overdrive, 4=look, 5=stretch, 6=snooze, 7=wake
// ---------------------------------------------------------------------------
void drawMascotStateCue(QPainter& p, int rowIdx, int f, int x, int y, int ox, int oy) {
  if (rowIdx == 6) {
    // Tiny floating "z" while snoozing
    const int lift = (f % 2 == 0) ? 0 : -1;
    px(p, x, y + lift, 3, 1, QColor("#93C5FD"), ox, oy);
    px(p, x + 1, y + 1 + lift, 1, 1, QColor("#93C5FD"), ox, oy);
    px(p, x, y + 2 + lift, 3, 1, QColor("#93C5FD"), ox, oy);
  } else if (rowIdx == 3) {
    // Excited overdrive zoomie sparks
    const QColor c = (f % 2 == 0) ? QColor("#FACC15") : QColor("#38BDF8");
    px(p, x + (f % 2), y - (f % 2), 1, 2, c, ox, oy);
    px(p, x + 3 - (f % 2), y + 1, 2, 1, QColor("#F97316"), ox, oy);
  } else if (rowIdx == 7 && f < 2) {
    // Startled wake-up "!"
    px(p, x + 1, y - 1, 1, 3, QColor("#FACC15"), ox, oy);
    px(p, x + 1, y + 3, 1, 1, QColor("#FACC15"), ox, oy);
  }
}

void drawMascot(QPainter& p, const QString& mascotId, int rowIdx, int f, int ox, int oy, bool roaming) {
  if (mascotId == QLatin1String("none") || mascotId.isEmpty()) {
    return;
  }

  const bool isIdle = (rowIdx == 0);
  const bool isFlow = (rowIdx == 2);
  const bool isOverdrive = (rowIdx == 3);
  const bool isLooking = (rowIdx == 4);
  const bool isStretching = (rowIdx == 5);
  const bool isSnoozing = (rowIdx == 6);
  const bool isWaking = (rowIdx == 7);
  const bool isTyping = (rowIdx == 1 || isFlow || isOverdrive);
  const int lookShift = isLooking ? ((f == 1) ? -1 : ((f == 3) ? 1 : 0)) : 0;
  const int hypeHop = isOverdrive ? ((f % 2 == 0) ? -2 : 0)
    : (isWaking && f < 2 ? -2 : (isFlow && f == 1 ? -1 : 0));

  // ---- Desktop Cats (Tuxedo, Calico, Orange Tabby, Synthwave Neon) ----
  // Perched right on top of the desk (x=44..60, y=28..41 when stationary)
  if (mascotId == QLatin1String("floor_cat")) {
    const int cx = roaming ? 14 : 45;
    const int cy = roaming ? 51 : 34;
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    const int bodyH = isSnoozing ? 6 : 7;
    box(p, cx, cy + bob + (isSnoozing ? 1 : 0), 12, bodyH, QColor("#1E293B"), ox, oy);
    px(p, cx + 2, cy + 3 + bob, 7, 3, QColor("#F8FAFC"), ox, oy); // white belly
    if (isStretching) {
      px(p, cx + 2, cy - 1 + bob, 7, 2, QColor("#1E293B"), ox, oy); // arched back
    }
    box(p, cx - 1 + lookShift, cy - 4 + headDy + bob, 7, 6, QColor("#1E293B"), ox, oy); // head
    px(p, cx - 1 + lookShift, cy - 6 + headDy + bob, 2, 2, QColor("#1E293B"), ox, oy); // left ear
    px(p, cx + 4 + lookShift, cy - 6 + headDy + bob, 2, 2, QColor("#1E293B"), ox, oy); // right ear
    px(p, cx + lookShift, cy - 5 + headDy + bob, 1, 1, QColor("#F472B6"), ox, oy);
    px(p, cx + 4 + lookShift, cy - 5 + headDy + bob, 1, 1, QColor("#F472B6"), ox, oy);
    const bool closedEyes = isSnoozing || (isIdle && f == 3);
    if (closedEyes) {
      px(p, cx + 1 + lookShift, cy - 2 + headDy + bob, 1, 1, QColor("#94A3B8"), ox, oy);
      px(p, cx + 4 + lookShift, cy - 2 + headDy + bob, 1, 1, QColor("#94A3B8"), ox, oy);
    } else {
      const QColor eyeCol = isOverdrive ? QColor("#38BDF8") : QColor("#FACC15");
      px(p, cx + 1 + lookShift, cy - 2 + headDy + bob, 1, isWaking ? 2 : 1, eyeCol, ox, oy);
      px(p, cx + 4 + lookShift, cy - 2 + headDy + bob, 1, isWaking ? 2 : 1, eyeCol, ox, oy);
    }
    px(p, cx + 2 + lookShift, cy + headDy + bob, 2, 1, QColor("#F8FAFC"), ox, oy); // muzzle
    // State-reactive tail
    const int tailDy = isSnoozing ? 4 : (isOverdrive ? ((f % 2 == 0) ? -2 : 0) : (isStretching ? -2 : (isTyping ? ((f % 2 == 0) ? 1 : 3) : ((f == 0) ? 2 : 3))));
    px(p, cx + 12, cy + tailDy + bob, 4, 2, QColor("#1E293B"), ox, oy);
    px(p, cx + 15, cy + tailDy - 1 + bob, 2, 2, QColor("#F8FAFC"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, cx + 7, cy - 9 + bob, ox, oy);
  } else if (mascotId == QLatin1String("calico_cat")) {
    const int cx = roaming ? 14 : 44;
    const int cy = roaming ? 51 : 34;
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, cx, cy + bob + (isSnoozing ? 1 : 0), 13, isSnoozing ? 6 : 7, QColor("#F8FAFC"), ox, oy);
    px(p, cx + 4, cy + 1 + bob, 5, 3, QColor("#F97316"), ox, oy); // orange patch
    px(p, cx + 9, cy + 3 + bob, 3, 3, QColor("#1E293B"), ox, oy); // black patch
    if (isStretching) {
      px(p, cx + 3, cy - 1 + bob, 6, 2, QColor("#F97316"), ox, oy); // arched stretch
    }
    box(p, cx - 1 + lookShift, cy - 5 + headDy + bob, 8, 7, QColor("#F8FAFC"), ox, oy); // head
    px(p, cx - 1 + lookShift, cy - 7 + headDy + bob, 2, 3, QColor("#F97316"), ox, oy); // orange ear
    px(p, cx + 5 + lookShift, cy - 7 + headDy + bob, 2, 3, QColor("#1E293B"), ox, oy); // black ear
    const QColor eyeCol = (isSnoozing || (isIdle && f == 3)) ? QColor("#64748B")
      : (isOverdrive ? QColor("#F97316") : kOutline);
    px(p, cx + 1 + lookShift, cy - 2 + headDy + bob, 1, isOverdrive ? 2 : 1, eyeCol, ox, oy);
    px(p, cx + 4 + lookShift, cy - 2 + headDy + bob, 1, isOverdrive ? 2 : 1, eyeCol, ox, oy);
    px(p, cx + 2 + lookShift, cy - 1 + headDy + bob, 2, 1, QColor("#F472B6"), ox, oy); // pink nose
    const int tailDy = isSnoozing ? 4 : (isOverdrive ? ((f % 2 == 0) ? -1 : 1) : (isTyping ? ((f % 2 == 0) ? 1 : 3) : 2));
    px(p, cx + 13, cy + tailDy + bob, 4, 2, QColor("#F97316"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, cx + 8, cy - 9 + bob, ox, oy);
  } else if (mascotId == QLatin1String("orange_cat")) {
    const int cx = roaming ? 14 : 44;
    const int cy = roaming ? 51 : 34;
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, cx, cy + bob + (isSnoozing ? 1 : 0), 13, isSnoozing ? 6 : 7, QColor("#EA580C"), ox, oy);
    px(p, cx + 3, cy + 1 + bob, 2, 3, QColor("#C2410C"), ox, oy); // tabby stripes
    px(p, cx + 7, cy + 1 + bob, 2, 3, QColor("#C2410C"), ox, oy);
    if (isStretching) {
      px(p, cx + 3, cy - 1 + bob, 7, 2, QColor("#EA580C"), ox, oy);
    }
    box(p, cx - 1 + lookShift, cy - 5 + headDy + bob, 8, 7, QColor("#F97316"), ox, oy); // head
    px(p, cx - 1 + lookShift, cy - 7 + headDy + bob, 2, 3, QColor("#EA580C"), ox, oy);
    px(p, cx + 5 + lookShift, cy - 7 + headDy + bob, 2, 3, QColor("#EA580C"), ox, oy);
    const QColor eyeCol = (isSnoozing || (isIdle && f == 2)) ? QColor("#9A3412")
      : (isOverdrive ? QColor("#FEF08A") : kOutline);
    px(p, cx + 1 + lookShift, cy - 2 + headDy + bob, 1, isWaking ? 2 : 1, eyeCol, ox, oy);
    px(p, cx + 4 + lookShift, cy - 2 + headDy + bob, 1, isWaking ? 2 : 1, eyeCol, ox, oy);
    px(p, cx + 2 + lookShift, cy - 1 + headDy + bob, 2, 1, QColor("#FDEBD0"), ox, oy);
    const int tailDy = isSnoozing ? 4 : (isOverdrive ? ((f % 2 == 0) ? -1 : 1) : (isTyping ? ((f % 2 == 0) ? 1 : 3) : 3));
    px(p, cx + 13, cy + tailDy + bob, 3, 2, QColor("#EA580C"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, cx + 8, cy - 9 + bob, ox, oy);
  } else if (mascotId == QLatin1String("neon_cat")) {
    const int cx = roaming ? 16 : 45;
    const int cy = roaming ? 51 : 34;
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, cx, cy + bob + (isSnoozing ? 1 : 0), 12, isSnoozing ? 6 : 7, QColor("#18181B"), ox, oy);
    box(p, cx - 1 + lookShift, cy - 5 + headDy + bob, 8, 6, QColor("#18181B"), ox, oy);
    px(p, cx - 1 + lookShift, cy - 7 + headDy + bob, 2, 2, QColor("#EC4899"), ox, oy); // neon ear tips
    px(p, cx + 5 + lookShift, cy - 7 + headDy + bob, 2, 2, QColor("#EC4899"), ox, oy);
    const QColor shadeCol = isSnoozing ? QColor("#6B21A8")
      : (isOverdrive ? ((f % 2 == 0) ? QColor("#22D3EE") : QColor("#EC4899")) : QColor("#EC4899"));
    px(p, cx + lookShift, cy - 3 + headDy + bob, 6, 2, shadeCol, ox, oy); // glowing synth shades
    if (!isSnoozing) {
      px(p, cx + 1 + lookShift + (isTyping ? (f % 2) : 0), cy - 3 + headDy + bob, 2, 1, QColor("#22D3EE"), ox, oy);
    }
    const int tailDy = isSnoozing ? 4 : (isOverdrive ? ((f % 2 == 0) ? -2 : 0) : ((f % 2 == 0) ? 0 : -2));
    px(p, cx + 12, cy + tailDy + bob, 5, 2, QColor("#22D3EE"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, cx + 7, cy - 9 + bob, ox, oy);
  } else if (mascotId == QLatin1String("fish_bowl")) {
    // Glass Fish in Globe perched on top of the desk (x=46..58, y=29..41)
    const int bx = 46;
    const int by = 30;
    // Wooden bowl base & glass rim
    box(p, bx + 2, by + 9, 8, 2, QColor("#78350F"), ox, oy);
    box(p, bx, by, 12, 10, QColor("#94A3B8"), ox, oy);       // glass globe outline
    px(p, bx + 2, by - 1, 8, 2, QColor("#CBD5E1"), ox, oy);  // open rim
    px(p, bx + 1, by + 2, 10, 7, QColor("#0284C7"), ox, oy); // water body
    px(p, bx + 2, by + 2, 8, 2, QColor("#38BDF8"), ox, oy);  // sunlit surface
    px(p, bx + 2, by + 7, 8, 2, QColor("#EAB308"), ox, oy);  // sandy gravel
    px(p, bx + 2, by + 5, 1, 3, QColor("#22C55E"), ox, oy);  // tiny seaweed
    px(p, bx + 9, by + 6, 1, 2, QColor("#16A34A"), ox, oy);
    // Goldfish behavior by state
    int fishX = bx + 4;
    int fishY = by + 4;
    if (isSnoozing) {
      fishX = bx + 4;
      fishY = by + 6; // resting near sandy bottom
    } else if (isOverdrive) {
      static constexpr int kZoomX[] = {2, 6, 7, 3};
      static constexpr int kZoomY[] = {3, 2, 5, 4};
      fishX = bx + kZoomX[f];
      fishY = by + kZoomY[f];
    } else if (isTyping) {
      static constexpr int kSwimX[] = {3, 5, 7, 5};
      fishX = bx + kSwimX[f];
      fishY = by + 4 + ((f % 2 == 0) ? 0 : -1);
    } else if (isStretching || isWaking) {
      fishX = bx + 4;
      fishY = by + 2; // peeking up near rim
    } else {
      fishX = bx + 4 + ((f % 2 == 0) ? 0 : 1) + lookShift;
      fishY = by + 4;
    }
    px(p, fishX, fishY, 3, 2, QColor("#F97316"), ox, oy);     // goldfish body
    px(p, fishX + 3, fishY, 1, 2, QColor("#FACC15"), ox, oy); // tail fin
    px(p, fishX, fishY, 1, 1, kOutline, ox, oy);              // tiny eye
    // Rising bubbles (faster/more when typing or overdrive)
    if (!isSnoozing) {
      px(p, fishX + 1, by + 2 + ((3 - f) % 2), 1, 1, QColor("#E0F2FE"), ox, oy);
      if (isFlow || isOverdrive) {
        px(p, bx + 6, by + 1 + (f % 2), 1, 1, QColor("#FFFFFF"), ox, oy);
      }
    }
    // Specular glass highlight
    px(p, bx + 1, by + 2, 1, 2, QColor(248, 250, 252, 190), ox, oy);
    drawMascotStateCue(p, rowIdx, f, bx + 4, by - 5, ox, oy);
  } else if (mascotId == QLatin1String("pixel_snake")) {
    // Coiled emerald garden snake on the floor with flicking red tongue
    const int slitherX = isOverdrive ? ((f % 2 == 0) ? -2 : 2) : (isTyping ? ((f % 2 == 0) ? -1 : 1) : 0);
    const int sx = 17 + slitherX;
    const int headLift = isSnoozing ? 4 : (isStretching ? -3 : (isOverdrive ? ((f % 2 == 0) ? -2 : 0) : (isWaking && f < 2 ? -2 : 0)));
    // Coiled body layers
    box(p, sx, 54, 13, 4, QColor("#15803D"), ox, oy);
    px(p, sx + 2, 55, 9, 2, QColor("#22C55E"), ox, oy);
    px(p, sx + 4, 56, 5, 1, QColor("#86EFAC"), ox, oy); // belly glint
    box(p, sx + 2, isSnoozing ? 53 : 51, 9, 4, QColor("#16A34A"), ox, oy);
    px(p, sx + 4, isSnoozing ? 54 : 52, 2, 1, QColor("#14532D"), ox, oy); // diamond scale
    px(p, sx + 8, isSnoozing ? 54 : 52, 2, 1, QColor("#14532D"), ox, oy);
    // Neck & head
    const int hy = 48 + headLift;
    if (!isSnoozing) {
      px(p, sx + 3, hy + 2, 3, 52 - (hy + 2), QColor("#22C55E"), ox, oy);
    }
    box(p, sx + 1 + lookShift, hy, 6, 4, QColor("#22C55E"), ox, oy);
    px(p, sx + 2 + lookShift, hy + 1, 1, 1, isSnoozing ? QColor("#14532D") : QColor("#FACC15"), ox, oy); // eye
    // Flicking forked red tongue (off while snoozing, rapid in typing/overdrive)
    const bool showTongue = !isSnoozing && (isOverdrive || (isTyping && f % 2 == 0) || (isIdle && f == 1));
    if (showTongue) {
      px(p, sx - 2 + lookShift, hy + 2, 3, 1, QColor("#EF4444"), ox, oy);
      px(p, sx - 3 + lookShift, hy + 1, 1, 1, QColor("#EF4444"), ox, oy);
      px(p, sx - 3 + lookShift, hy + 3, 1, 1, QColor("#EF4444"), ox, oy);
    }
    // Tail tip
    px(p, sx + 12, 55 - (isTyping ? (f % 2) : 0), 3, 2, QColor("#15803D"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, sx + 3, hy - 5, ox, oy);
  } else if (mascotId == QLatin1String("pixel_rat")) {
    // Cozy pixel floor rat with pink ears, whiskers & twitching long tail
    const int scurry = isOverdrive ? ((f % 2 == 0) ? -3 : 2)
      : (isTyping ? ((f == 1) ? -1 : ((f == 3) ? 1 : 0)) : 0);
    const int rx = 36 + scurry;
    const int bob = isSnoozing ? 1 : (isStretching ? -2 : hypeHop);
    box(p, rx, 52 + bob, 10, isSnoozing ? 5 : 6, QColor("#94A3B8"), ox, oy); // sleek gray body
    px(p, rx + 2, 53 + bob, 6, 2, QColor("#CBD5E1"), ox, oy);               // back highlight
    box(p, rx - 3 + lookShift, 51 + bob + (isSnoozing ? 1 : 0), 6, 5, QColor("#94A3B8"), ox, oy); // head/snout
    // Round pink ears
    px(p, rx - 1 + lookShift, 49 + bob, 2, 2, QColor("#F472B6"), ox, oy);
    px(p, rx + 2 + lookShift, 49 + bob, 2, 2, QColor("#F472B6"), ox, oy);
    // Eye & twitching pink nose
    px(p, rx - 1 + lookShift, 52 + bob, 1, 1, isSnoozing ? QColor("#475569") : kOutline, ox, oy);
    px(p, rx - 4 + lookShift, 53 + bob + ((isTyping && f % 2 == 0) ? -1 : 0), 2, 1, QColor("#F472B6"), ox, oy);
    // Long pink tail
    const int tailLift = isSnoozing ? 56 : (isOverdrive ? ((f % 2 == 0) ? 52 : 55) : ((f % 2 == 0) ? 55 : 54));
    px(p, rx + 10, tailLift + bob, 5, 1, QColor("#F472B6"), ox, oy);
    px(p, rx + 14, tailLift - 1 + bob, 2, 1, QColor("#F9A8D4"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, rx + 1, 45 + bob, ox, oy);
  } else if (mascotId == QLatin1String("pixel_spider")) {
    // Cute fuzzy pixel spider: dangles on a silk web thread under desk when stationary, skitters when roaming
    const int swing = roaming ? 0 : (isLooking ? lookShift * 2 : (isOverdrive ? ((f % 2 == 0) ? -2 : 2) : 0));
    const int spX = (roaming ? 22 : 27) + swing;
    int spY = 49;
    if (roaming) {
      spY = isSnoozing ? 53 : (51 + hypeHop);
    } else if (isSnoozing) {
      spY = 45; // tucked up high under the desk
    } else if (isOverdrive) {
      spY = 46 + (f % 2) * 5; // rapid rappel bounce
    } else if (isTyping) {
      static constexpr int kDrop[] = {47, 50, 52, 50};
      spY = kDrop[f];
    } else if (isWaking && f < 2) {
      spY = 53;
    } else {
      spY = 48 + (f % 2);
    }
    // Silk web thread from desk apron down to spider when stationary
    if (!roaming) {
      px(p, spX + 3, 44, 1, qMax(1, spY - 44), QColor(226, 232, 240, 175), ox, oy);
    }
    // Fuzzy body & head
    box(p, spX, spY, 7, 5, QColor("#18181B"), ox, oy);
    px(p, spX + 1, spY + 1, 5, 2, QColor("#334155"), ox, oy);
    // Cute eyes (dim when snoozing, glowing crimson/gold when active/overdrive)
    const QColor eyeCol = isSnoozing ? QColor("#475569")
      : (isOverdrive ? QColor("#FACC15") : QColor("#EF4444"));
    px(p, spX + 1, spY + 3, 1, 1, eyeCol, ox, oy);
    px(p, spX + 3, spY + 3, 1, 1, eyeCol, ox, oy);
    px(p, spX + 5, spY + 3, 1, 1, eyeCol, ox, oy);
    // 4 pairs of animated legs
    const int legSpan = isSnoozing ? 1 : (isStretching ? 4 : 3);
    const int legWave = isSnoozing ? 0 : ((f % 2 == 0) ? 0 : 1);
    px(p, spX - legSpan, spY + 1 + legWave, legSpan, 1, QColor("#18181B"), ox, oy);
    px(p, spX - legSpan, spY + 3 - legWave, legSpan, 1, QColor("#18181B"), ox, oy);
    px(p, spX + 7, spY + 1 - legWave, legSpan, 1, QColor("#18181B"), ox, oy);
    px(p, spX + 7, spY + 3 + legWave, legSpan, 1, QColor("#18181B"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, spX + 2, spY - 5, ox, oy);
  } else if (mascotId == QLatin1String("corgi_pup")) {
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, 35, 51 + bob + (isSnoozing ? 1 : 0), 12, isSnoozing ? 6 : 7, QColor("#E67E22"), ox, oy);
    px(p, 37, 54 + bob, 8, 3, QColor("#F8FAFC"), ox, oy); // white chest
    px(p, 36, 57 + bob, 2, 2, QColor("#F8FAFC"), ox, oy); // paws
    px(p, 44, 57 + bob, 2, 2, QColor("#F8FAFC"), ox, oy);
    box(p, 34 + lookShift, 46 + headDy + bob, 8, 7, QColor("#E67E22"), ox, oy); // head
    px(p, 34 + lookShift, 44 + headDy + bob, 2, 3, QColor("#D35400"), ox, oy); // big corgi ears
    px(p, 40 + lookShift, 44 + headDy + bob, 2, 3, QColor("#D35400"), ox, oy);
    px(p, 36 + lookShift, 50 + headDy + bob, 4, 2, QColor("#F8FAFC"), ox, oy); // snout
    const QColor eyeCol = isSnoozing ? QColor("#9A3412") : kOutline;
    px(p, 36 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    px(p, 39 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    px(p, 37 + lookShift, 50 + headDy + bob, 2, 1, kOutline, ox, oy); // nose
    const int wag = isSnoozing ? 54 : (isOverdrive ? ((f % 2 == 0) ? 50 : 53) : ((f % 2 == 0) ? 52 : 53));
    px(p, 47, wag + bob, 2, 2, QColor("#F8FAFC"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 41, 41 + bob, ox, oy);
  } else if (mascotId == QLatin1String("mini_roomba")) {
    static constexpr int kIdleX[] = {22, 23, 24, 23};
    static constexpr int kTypeX[] = {16, 24, 32, 24};
    static constexpr int kZoomX[] = {12, 34, 16, 36};
    const int rx = isSnoozing ? 24 : (isOverdrive ? kZoomX[f] : (isTyping ? kTypeX[f] : kIdleX[f]));
    box(p, rx, 53, 13, 5, QColor("#334155"), ox, oy);
    px(p, rx + 2, 54, 9, 2, QColor("#475569"), ox, oy);
    const QColor led = isSnoozing ? QColor("#F59E0B")
      : (isOverdrive ? ((f % 2 == 0) ? QColor("#F97316") : QColor("#38BDF8"))
                     : ((f % 2 == 0) ? QColor("#38BDF8") : QColor("#22C55E")));
    px(p, rx + 5, 54, 3, 2, led, ox, oy);
    if (!isSnoozing) {
      px(p, rx - 1, 56, 2, 1, (f % 2 == 0) ? QColor("#94A3B8") : QColor("#CBD5E1"), ox, oy);
    }
    drawMascotStateCue(p, rowIdx, f, rx + 5, 48, ox, oy);
  } else if (mascotId == QLatin1String("pixel_slime")) {
    const int hopY = isSnoozing ? 1
      : (isOverdrive ? ((f % 2 == 0) ? -5 : 0)
                     : (isWaking && f < 2 ? -4 : ((f == 1 || f == 2) ? (isTyping ? -3 : -1) : 0)));
    const int squashW = isSnoozing ? 14 : (isStretching ? 8 : ((f == 0) ? 12 : 10));
    const int sx = 26 + (12 - squashW) / 2;
    box(p, sx, 51 + hopY, squashW, isSnoozing ? 6 : 7, QColor("#22C55E"), ox, oy, QColor("#14532D"));
    px(p, sx + 2, 52 + hopY, 3, 2, QColor("#86EFAC"), ox, oy);
    const int eyeH = isSnoozing ? 1 : 2;
    px(p, sx + 3 + lookShift, 54 + hopY, 1, eyeH, kOutline, ox, oy);
    px(p, sx + squashW - 4 + lookShift, 54 + hopY, 1, eyeH, kOutline, ox, oy);
    drawMascotStateCue(p, rowIdx, f, sx + 4, 46 + hopY, ox, oy);
  } else if (mascotId == QLatin1String("baby_dragon")) {
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, 17, 51 + bob + (isSnoozing ? 1 : 0), 11, isSnoozing ? 6 : 7, QColor("#7C3AED"), ox, oy);
    px(p, 19, 54 + bob, 6, 3, QColor("#DDD6FE"), ox, oy);
    box(p, 14 + lookShift, 46 + headDy + bob, 7, 6, QColor("#8B5CF6"), ox, oy);
    px(p, 15 + lookShift, 44 + headDy + bob, 1, 2, QColor("#FDE047"), ox, oy);
    px(p, 18 + lookShift, 44 + headDy + bob, 1, 2, QColor("#FDE047"), ox, oy);
    if (isSnoozing) {
      px(p, 15 + lookShift, 49 + headDy + bob, 2, 1, QColor("#4C1D95"), ox, oy);
    } else {
      px(p, 15 + lookShift, 48 + headDy + bob, 2, 2, QColor("#FACC15"), ox, oy);
      px(p, 15 + lookShift, 48 + headDy + bob, 1, 1, kOutline, ox, oy);
    }
    const int wy = isSnoozing ? 50 : (isOverdrive ? ((f % 2 == 0) ? 45 : 49) : ((f % 2 == 0) ? 47 : 49));
    box(p, 21, wy + bob, 5, 4, QColor("#A855F7"), ox, oy);
    // Fire puff in overdrive / flow / steady (never while snoozing)
    if (!isSnoozing && (isOverdrive || (isTyping && f == 2))) {
      px(p, 10, 49 + bob, isOverdrive ? 5 : 4, 2, QColor("#F97316"), ox, oy);
      px(p, 8, 49 + bob, 2, 1, QColor("#FDE047"), ox, oy);
    }
    drawMascotStateCue(p, rowIdx, f, 20, 41 + bob, ox, oy);
  } else if (mascotId == QLatin1String("floor_bunny")) {
    const int hop = isSnoozing ? 1 : (isOverdrive ? ((f % 2 == 0) ? -3 : 0) : ((f == 1) ? -1 : 0));
    box(p, 18, 51 + hop, 10, isSnoozing ? 6 : 7, QColor("#F8FAFC"), ox, oy);
    box(p, 16 + lookShift, 47 + hop + (isSnoozing ? 2 : 0), 7, 6, QColor("#F8FAFC"), ox, oy);
    const int earH = isSnoozing ? 3 : (isStretching ? 7 : 6);
    box(p, 17 + lookShift, 48 - earH + hop + (isSnoozing ? 2 : 0), 2, earH, QColor("#F8FAFC"), ox, oy);
    box(p, 20 + lookShift, 48 - earH + hop + (isSnoozing ? 2 : (f % 2)), 2, earH, QColor("#F8FAFC"), ox, oy);
    px(p, 18 + lookShift, 49 + hop + (isSnoozing ? 2 : 0), 1, 1, isSnoozing ? QColor("#94A3B8") : kOutline, ox, oy);
    px(p, 16 + lookShift, 50 + hop + (isSnoozing ? 2 : 0), 1, 1, QColor("#F472B6"), ox, oy);
    px(p, 28, 54 + hop, 2, 2, QColor("#FFFFFF"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 22, 41 + hop, ox, oy);
  } else if (mascotId == QLatin1String("baby_otter")) {
    const int bob = isSnoozing ? 0 : (isOverdrive ? ((f % 2 == 0) ? -2 : 0) : ((f % 2 == 0) ? 0 : 1));
    box(p, 15, 51, 13, 7, QColor("#78350F"), ox, oy);
    px(p, 18, 52, 7, 4, QColor("#D6B89C"), ox, oy);
    box(p, 12 + lookShift, 47 + (isSnoozing ? 2 : 0), 7, 6, QColor("#92400E"), ox, oy);
    px(p, 12 + lookShift, 46 + (isSnoozing ? 2 : 0), 2, 2, QColor("#78350F"), ox, oy);
    px(p, 17 + lookShift, 46 + (isSnoozing ? 2 : 0), 2, 2, QColor("#78350F"), ox, oy);
    px(p, 13 + lookShift, 50 + (isSnoozing ? 2 : 0), 5, 2, QColor("#E7D2BC"), ox, oy);
    const QColor eyeCol = isSnoozing ? QColor("#78350F") : kOutline;
    px(p, 13 + lookShift, 49 + (isSnoozing ? 2 : 0), 1, 1, eyeCol, ox, oy);
    px(p, 16 + lookShift, 49 + (isSnoozing ? 2 : 0), 1, 1, eyeCol, ox, oy);
    px(p, 15 + lookShift, 50 + (isSnoozing ? 2 : 0), 1, 1, kOutline, ox, oy);
    // Juggles favorite pebble higher during typing/overdrive!
    const int pebLift = isOverdrive ? (f % 2 == 0 ? 4 : 1) : (isTyping ? (f % 2 == 0 ? 2 : 0) : bob);
    box(p, 20, 51 - pebLift, 4, 3, QColor("#94A3B8"), ox, oy);
    px(p, 28, (f % 2 == 0) ? 54 : 53, 5, 2, QColor("#78350F"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 19, 43, ox, oy);
  } else if (mascotId == QLatin1String("pixel_penguin")) {
    const int wad = isSnoozing ? 0 : (isOverdrive ? ((f % 2 == 0) ? -1 : 2) : ((f % 2 == 0) ? 0 : 1));
    const int bob = isSnoozing ? 2 : hypeHop;
    box(p, 36 + wad, 47 + bob, 9, isSnoozing ? 9 : 11, QColor("#1E293B"), ox, oy);
    px(p, 38 + wad, 50 + bob, 5, isSnoozing ? 5 : 7, QColor("#F8FAFC"), ox, oy);
    const QColor eyeCol = isSnoozing ? QColor("#64748B") : QColor("#FFFFFF");
    px(p, 38 + wad + lookShift, 49 + bob, 1, 1, eyeCol, ox, oy);
    px(p, 42 + wad + lookShift, 49 + bob, 1, 1, eyeCol, ox, oy);
    px(p, 39 + wad + lookShift, 50 + bob, 3, 2, QColor("#F59E0B"), ox, oy);
    px(p, 37 + wad, 57, 2, 2, QColor("#F59E0B"), ox, oy);
    px(p, 42 + wad, 57, 2, 2, QColor("#F59E0B"), ox, oy);
    const int flipY = isSnoozing ? 52 : (isOverdrive ? ((f % 2 == 0) ? 48 : 51) : ((f % 2 == 0) ? 51 : 50));
    px(p, 34 + wad, flipY + bob, 2, 4, QColor("#0F172A"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 39 + wad, 42 + bob, ox, oy);
  } else if (mascotId == QLatin1String("red_panda")) {
    const int bob = isSnoozing ? 1 : hypeHop;
    const int headDy = isSnoozing ? 3 : (isStretching ? -2 : 0);
    box(p, 16, 51 + bob + (isSnoozing ? 1 : 0), 12, isSnoozing ? 6 : 7, QColor("#B91C1C"), ox, oy);
    box(p, 14 + lookShift, 46 + headDy + bob, 8, 7, QColor("#DC2626"), ox, oy);
    px(p, 14 + lookShift, 44 + headDy + bob, 2, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 20 + lookShift, 44 + headDy + bob, 2, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 15 + lookShift, 50 + headDy + bob, 6, 2, QColor("#F8FAFC"), ox, oy);
    const QColor eyeCol = isSnoozing ? QColor("#7F1D1D") : kOutline;
    px(p, 16 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    px(p, 19 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    const int tailY = isSnoozing ? 54 : (isOverdrive ? ((f % 2 == 0) ? 49 : 51) : ((f % 2 == 0) ? 52 : 51));
    box(p, 28, tailY + bob, 7, 4, QColor("#DC2626"), ox, oy);
    px(p, 30, tailY + 1 + bob, 1, 2, QColor("#7F1D1D"), ox, oy);
    px(p, 33, tailY + 1 + bob, 1, 2, QColor("#7F1D1D"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 21, 41 + bob, ox, oy);
  } else if (mascotId == QLatin1String("pixel_hamster")) {
    box(p, 24, 46, 12, 12, QColor("#38BDF8"), ox, oy);
    px(p, 26, 48, 8, 8, QColor("#0F172A"), ox, oy);
    // Wheel spins when typing/overdrive, stops when snoozing!
    const bool spinAlt = !isSnoozing && (isOverdrive ? (f % 2 == 1) : (isTyping ? (f % 2 == 1) : (f == 2)));
    if (!spinAlt) {
      px(p, 29, 48, 2, 8, QColor("#475569"), ox, oy);
      px(p, 26, 51, 8, 2, QColor("#475569"), ox, oy);
    } else {
      px(p, 27, 49, 2, 2, QColor("#475569"), ox, oy);
      px(p, 31, 53, 2, 2, QColor("#475569"), ox, oy);
      px(p, 31, 49, 2, 2, QColor("#475569"), ox, oy);
      px(p, 27, 53, 2, 2, QColor("#475569"), ox, oy);
    }
    const int runY = isSnoozing ? 53 : (isOverdrive ? ((f % 2 == 0) ? 50 : 52) : ((f % 2 == 0) ? 52 : 51));
    box(p, 27, runY, 6, isSnoozing ? 3 : 4, QColor("#FBBF24"), ox, oy);
    px(p, 28, runY + 1, 2, 2, QColor("#FEF3C7"), ox, oy);
    px(p, 27, runY + 1, 1, 1, isSnoozing ? QColor("#B45309") : kOutline, ox, oy);
    drawMascotStateCue(p, rowIdx, f, 28, 42, ox, oy);
  } else if (mascotId == QLatin1String("super_pup")) {
    const int bob = isSnoozing ? 1 : (isOverdrive ? ((f % 2 == 0) ? -3 : -1) : hypeHop);
    const int headDy = isSnoozing ? 3 : 0;
    box(p, 35, 51 + bob + (isSnoozing ? 1 : 0), 12, isSnoozing ? 6 : 7, QColor("#F59E0B"), ox, oy);
    box(p, 34 + lookShift, 46 + headDy + bob, 8, 7, QColor("#F59E0B"), ox, oy);
    px(p, 34 + lookShift, 44 + headDy + bob, 2, 3, QColor("#B45309"), ox, oy);
    px(p, 40 + lookShift, 44 + headDy + bob, 2, 3, QColor("#B45309"), ox, oy);
    px(p, 35 + lookShift, 48 + headDy + bob, 6, 2, QColor("#DC2626"), ox, oy);
    const QColor eyeCol = isSnoozing ? QColor("#7F1D1D") : QColor("#FFFFFF");
    px(p, 36 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    px(p, 39 + lookShift, 48 + headDy + bob, 1, 1, eyeCol, ox, oy);
    const int capeFlutter = isSnoozing ? 2 : (isOverdrive ? -(f % 2) * 2 - 1 : -(f % 2));
    box(p, 39, 50 + capeFlutter + bob, 9, 4, QColor("#DC2626"), ox, oy);
    px(p, 41, 51 + capeFlutter + bob, 2, 2, QColor("#FACC15"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 40, 41 + bob, ox, oy);
  } else if (mascotId == QLatin1String("mini_phoenix")) {
    const int hop = isSnoozing ? 1 : (isOverdrive ? ((f % 2 == 0) ? -3 : -1) : ((f % 2 == 0) ? 0 : -1));
    box(p, 17, 50 + hop, 10, isSnoozing ? 7 : 8, QColor("#EA580C"), ox, oy);
    px(p, 19, 53 + hop, 6, 4, QColor("#FACC15"), ox, oy);
    px(p, 18, 47 + hop + (isSnoozing ? 2 : 0), 3, 3, QColor("#DC2626"), ox, oy);
    px(p, 18 + lookShift, 52 + hop, 1, 1, isSnoozing ? QColor("#9A3412") : kOutline, ox, oy);
    px(p, 15, 53 + hop, 2, 2, QColor("#FDE047"), ox, oy);
    box(p, 24, 49 + (isSnoozing ? 2 : hop * 2), 5, 4, QColor("#F97316"), ox, oy);
    if (!isSnoozing) {
      px(p, 28, 48 + hop, 2, 2, QColor("#FEF08A"), ox, oy);
    }
    drawMascotStateCue(p, rowIdx, f, 20, 43 + hop, ox, oy);
  } else if (mascotId == QLatin1String("spooky_ghost")) {
    const int bob = isSnoozing ? 2 : (isOverdrive ? ((f % 2 == 0) ? -4 : -1) : ((f == 1 || f == 2) ? -2 : 0));
    box(p, 20 + lookShift, 46 + bob, 11, 11, QColor(248, 250, 252, isSnoozing ? 185 : 230), ox, oy);
    px(p, 22 + lookShift, 56 + bob, 2, 2, QColor(248, 250, 252, 230), ox, oy);
    px(p, 26 + lookShift, 56 + bob, 2, 2, QColor(248, 250, 252, 230), ox, oy);
    px(p, 22 + lookShift, 50 + bob, 2, isSnoozing ? 1 : 2, kOutline, ox, oy);
    px(p, 27 + lookShift, 50 + bob, 2, isSnoozing ? 1 : 2, kOutline, ox, oy);
    px(p, 24 + lookShift, 53 + bob, 3, isOverdrive ? 2 : 1, QColor("#A855F7"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 24, 41 + bob, ox, oy);
  } else if (mascotId == QLatin1String("pixel_parrot")) {
    const int hop = isSnoozing ? 1 : (isOverdrive ? ((f % 2 == 0) ? -3 : 0) : ((f == 1 || f == 3) ? -1 : 0));
    box(p, 18, 49 + hop, 10, 9, QColor("#DC2626"), ox, oy);
    box(p, 17 + lookShift, 45 + hop + (isSnoozing ? 2 : 0), 7, 6, QColor("#EF4444"), ox, oy);
    px(p, 18 + lookShift, 43 + hop + (isSnoozing ? 2 : 0), 3, 2, QColor("#FACC15"), ox, oy);
    px(p, 18 + lookShift, 47 + hop + (isSnoozing ? 2 : 0), 2, 2, QColor("#F8FAFC"), ox, oy);
    px(p, 18 + lookShift, 47 + hop + (isSnoozing ? 2 : 0), 1, 1, isSnoozing ? QColor("#94A3B8") : kOutline, ox, oy);
    px(p, 15 + lookShift, 47 + hop + (isSnoozing ? 2 : 0), 2, 3, QColor("#FACC15"), ox, oy);
    px(p, 22, 51 + hop, 5, 2, QColor("#FACC15"), ox, oy);
    px(p, 23, 53 + hop, 5, 3, QColor("#2563EB"), ox, oy);
    px(p, 27, 54 + hop, 5, 2, QColor("#1D4ED8"), ox, oy);
    px(p, 29, 55 + hop, 4, 2, QColor("#38BDF8"), ox, oy);
    px(p, 20, 58, 2, 1, QColor("#78350F"), ox, oy);
    px(p, 24, 58, 2, 1, QColor("#78350F"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, 20, 40 + hop, ox, oy);
  } else if (mascotId == QLatin1String("mini_rover")) {
    const int roll = isSnoozing ? 0 : (isOverdrive ? (f % 2) * 2 : (f % 2));
    const int driveX = isSnoozing ? 0 : (isOverdrive ? ((f % 2 == 0) ? -2 : 2) : (isTyping ? (f % 2) : 0));
    const int rx = 18 + driveX;
    box(p, rx, 50, 13, 6, QColor("#CBD5E1"), ox, oy);
    px(p, rx + 1, 51, 9, 2, QColor("#1D4ED8"), ox, oy);
    px(p, rx + 3, 51, 1, 2, QColor("#38BDF8"), ox, oy);
    px(p, rx + 7, 51, 1, 2, QColor("#38BDF8"), ox, oy);
    px(p, rx + 1, 45, 2, 5, QColor("#94A3B8"), ox, oy);
    box(p, rx - 1 + lookShift, 43, 5, 3, QColor("#E2E8F0"), ox, oy);
    const QColor lens = isSnoozing ? QColor("#475569")
      : (isOverdrive ? QColor("#EF4444") : ((f % 2 == 0) ? QColor("#22D3EE") : QColor("#F59E0B")));
    px(p, rx + lookShift, 44, 2, 1, lens, ox, oy);
    box(p, rx + roll, 55, 3, 3, QColor("#1E293B"), ox, oy);
    box(p, rx + 5 + roll, 55, 3, 3, QColor("#1E293B"), ox, oy);
    box(p, rx + 10 + roll, 55, 3, 3, QColor("#1E293B"), ox, oy);
    drawMascotStateCue(p, rowIdx, f, rx + 4, 39, ox, oy);
  }
}


} // namespace keytap::sprite
