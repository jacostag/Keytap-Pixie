// SPDX-License-Identifier: GPL-3.0-or-later
#include "SpriteRenderCommon.hpp"
#include "ClockMath.hpp"

#include <QDate>
#include <QTime>

namespace keytap::sprite {

// ---------------------------------------------------------------------------
// 0. Side Room Backgrounds (left 24x64 column: x = 1..22)
// ---------------------------------------------------------------------------
// Draws optional full-width room wall (y = 0..48)
void drawWall(QPainter& p, const QString& wallId, int f, int ox, int oy) {
  if (wallId == QLatin1String("none") || wallId.isEmpty()) return;

  if (wallId == QLatin1String("warm_cream")) {
    px(p, 0, 0, kGridW, 48, QColor("#EFE7DA"), ox, oy);
    px(p, 0, 45, kGridW, 3, QColor("#8C6D53"), ox, oy); // oak baseboard
    px(p, 0, 45, kGridW, 1, QColor("#A68568"), ox, oy);
  } else if (wallId == QLatin1String("slate_studio")) {
    px(p, 0, 0, kGridW, 48, QColor("#263040"), ox, oy);
    px(p, 0, 45, kGridW, 3, QColor("#18202B"), ox, oy);
  } else if (wallId == QLatin1String("red_brick")) {
    px(p, 0, 0, kGridW, 48, QColor("#7F2F23"), ox, oy);
    for (int y = 0; y < 46; y += 4) {
      px(p, 0, y, kGridW, 1, QColor("#541D15"), ox, oy);
      const int shift = ((y / 4) % 2) * 4;
      for (int x = shift; x < kGridW; x += 8) {
        px(p, x, y, 1, 4, QColor("#541D15"), ox, oy);
      }
    }
    px(p, 0, 45, kGridW, 3, QColor("#3B2314"), ox, oy);
  } else if (wallId == QLatin1String("sage_wainscot")) {
    px(p, 0, 0, kGridW, 30, QColor("#6B8E78"), ox, oy);
    px(p, 0, 30, kGridW, 18, QColor("#E5DFD3"), ox, oy);
    px(p, 0, 29, kGridW, 2, QColor("#CBD5E1"), ox, oy); // chair rail
    for (int x = 6; x < kGridW; x += 12) {
      px(p, x, 33, 8, 11, QColor("#D6CFC2"), ox, oy);
      px(p, x + 1, 34, 6, 9, QColor("#EFE7DA"), ox, oy);
    }
  } else if (wallId == QLatin1String("wood_slats")) {
    px(p, 0, 0, kGridW, 48, QColor("#1E242E"), ox, oy);
    for (int x = 1; x < kGridW; x += 4) {
      px(p, x, 0, 2, 46, QColor("#6B4423"), ox, oy);
      px(p, x, 0, 1, 46, QColor("#855830"), ox, oy);
    }
    px(p, 0, 45, kGridW, 3, QColor("#18181B"), ox, oy);
  } else if (wallId == QLatin1String("pastel_stripes")) {
    px(p, 0, 0, kGridW, 48, QColor("#DCE7F2"), ox, oy);
    for (int x = 0; x < kGridW; x += 6) {
      px(p, x, 0, 3, 46, QColor("#C8DAEB"), ox, oy);
    }
    px(p, 0, 45, kGridW, 3, QColor("#F8FAFC"), ox, oy);
  } else if (wallId == QLatin1String("concrete_loft")) {
    px(p, 0, 0, kGridW, 48, QColor("#64748B"), ox, oy);
    for (int x = 22; x < kGridW; x += 22) {
      px(p, x, 0, 1, 46, QColor("#475569"), ox, oy);
    }
    px(p, 0, 23, kGridW, 1, QColor("#475569"), ox, oy);
    px(p, 0, 45, kGridW, 3, QColor("#334155"), ox, oy);
  } else if (wallId == QLatin1String("midnight_stars")) {
    px(p, 0, 0, kGridW, 48, QColor("#131B36"), ox, oy);
    for (int i = 0; i < 14; ++i) {
      const int sx = (i * 17 + 5) % kGridW;
      const int sy = (i * 11 + 3) % 40;
      px(p, sx, sy, 1, 1, ((i + f) % 3 == 0) ? QColor("#FEF08A") : QColor("#94A3B8"), ox, oy);
    }
    px(p, 0, 45, kGridW, 3, QColor("#0B1120"), ox, oy);
  } else if (wallId == QLatin1String("cyber_grid")) {
    px(p, 0, 0, kGridW, 48, QColor("#160C2B"), ox, oy);
    for (int x = 0; x < kGridW; x += 8) {
      px(p, x, 0, 1, 46, QColor(236, 72, 153, 45), ox, oy);
    }
    for (int y = 0; y < 46; y += 8) {
      px(p, 0, y, kGridW, 1, QColor(56, 189, 248, 45), ox, oy);
    }
    px(p, 0, 45, kGridW, 3, QColor("#38BDF8"), ox, oy);
  } else if (wallId == QLatin1String("gothic_stone")) {
    px(p, 0, 0, kGridW, 48, QColor("#475569"), ox, oy);
    for (int y = 0; y < 48; y += 6) {
      px(p, 0, y, kGridW, 1, QColor("#1E293B"), ox, oy);
      const int shift = ((y / 6) % 2) * 5;
      for (int x = shift; x < kGridW; x += 10) {
        px(p, x, y, 1, 6, QColor("#1E293B"), ox, oy);
      }
    }
  } else if (wallId == QLatin1String("shoji_wall")) {
    px(p, 0, 0, kGridW, 48, QColor("#F5EFE0"), ox, oy);
    for (int x = 0; x < kGridW; x += 11) {
      px(p, x, 0, 2, 46, QColor("#784421"), ox, oy);
      px(p, x + 5, 0, 1, 46, QColor("#9C6338"), ox, oy);
    }
    for (int y = 0; y < 46; y += 9) {
      px(p, 0, y, kGridW, 1, QColor("#9C6338"), ox, oy);
    }
    px(p, 0, 35, kGridW, 11, QColor("#8C542B"), ox, oy); // lower cedar kickplate
    px(p, 0, 35, kGridW, 1, QColor("#A86E42"), ox, oy);
    px(p, 0, 45, kGridW, 3, QColor("#5C3317"), ox, oy);
  } else if (wallId == QLatin1String("cabin_planks")) {
    // Ship cabin horizontal oak hull planking with brass rivets
    px(p, 0, 0, kGridW, 48, QColor("#6B3E26"), ox, oy);
    for (int y = 0; y < 46; y += 6) {
      px(p, 0, y, kGridW, 1, QColor("#4A2711"), ox, oy);
      px(p, 0, y + 1, kGridW, 1, QColor("#7E4D30"), ox, oy);
      const int shift = ((y / 6) % 2) * 10;
      for (int x = shift + 4; x < kGridW; x += 20) {
        px(p, x, y, 1, 6, QColor("#4A2711"), ox, oy);
        px(p, x + 2, y + 3, 1, 1, QColor("#F59E0B"), ox, oy); // brass rivet
      }
    }
    px(p, 0, 44, kGridW, 4, QColor("#3B1F0E"), ox, oy);
    px(p, 0, 44, kGridW, 1, QColor("#D97706"), ox, oy); // brass trim rail
  } else if (wallId == QLatin1String("metallic_cabin")) {
    // Space Station riveted titanium bulkhead panels with cyan LED strip & hazard rail
    px(p, 0, 0, kGridW, 48, QColor("#334155"), ox, oy);
    for (int x = 0; x < kGridW; x += 22) {
      px(p, x, 0, 1, 45, QColor("#1E293B"), ox, oy);
      px(p, x + 1, 0, 1, 45, QColor("#475569"), ox, oy);
      px(p, x + 3, 4, 1, 1, QColor("#94A3B8"), ox, oy);
      px(p, x + 3, 40, 1, 1, QColor("#94A3B8"), ox, oy);
    }
    px(p, 0, 22, kGridW, 1, QColor("#1E293B"), ox, oy);
    px(p, 0, 44, kGridW, 4, QColor("#1E293B"), ox, oy);
    px(p, 0, 44, kGridW, 1, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#0EA5E9"), ox, oy);
  } else if (wallId == QLatin1String("laser_grid_wall")) {
    // Retro 80s Synthwave ultraviolet twilight sky + glowing magenta horizon & laser grid
    px(p, 0, 0, kGridW, 18, QColor("#120624"), ox, oy);
    px(p, 0, 18, kGridW, 14, QColor("#240B3B"), ox, oy);
    px(p, 0, 32, kGridW, 16, QColor("#3B0D4F"), ox, oy);
    for (int y = 8; y < 46; y += 8) {
      px(p, 0, y, kGridW, 1, QColor(236, 72, 153, 75), ox, oy);
    }
    for (int x = 6; x < kGridW; x += 12) {
      px(p, x, 0, 1, 46, QColor(34, 211, 238, 55), ox, oy);
    }
    px(p, 0, 45, kGridW, 3, QColor("#180628"), ox, oy);
    px(p, 0, 45, kGridW, 1, (f % 2 == 0) ? QColor("#EC4899") : QColor("#22D3EE"), ox, oy);
  }
}

// Draws optional full-width room floor (y = 48..64)
void drawFloor(QPainter& p, const QString& floorId, int f, int ox, int oy) {
  if (floorId == QLatin1String("none") || floorId.isEmpty()) return;

  if (floorId == QLatin1String("oak_planks")) {
    px(p, 0, 48, kGridW, 16, QColor("#9C7A5B"), ox, oy);
    for (int y = 48; y < 64; y += 4) {
      px(p, 0, y, kGridW, 1, QColor("#7A5C40"), ox, oy);
      const int shift = ((y / 4) % 2) * 7;
      for (int x = shift; x < kGridW; x += 14) {
        px(p, x, y, 1, 4, QColor("#7A5C40"), ox, oy);
      }
    }
  } else if (floorId == QLatin1String("dark_walnut_floor")) {
    px(p, 0, 48, kGridW, 16, QColor("#4A3224"), ox, oy);
    for (int y = 48; y < 64; y += 4) {
      px(p, 0, y, kGridW, 1, QColor("#2D1C12"), ox, oy);
    }
  } else if (floorId == QLatin1String("checker_tile")) {
    for (int y = 48; y < 64; y += 4) {
      for (int x = 0; x < kGridW; x += 4) {
        const bool light = (((x / 4) + (y / 4)) % 2 == 0);
        px(p, x, y, 4, 4, light ? QColor("#E2E8F0") : QColor("#334155"), ox, oy);
      }
    }
  } else if (floorId == QLatin1String("cozy_rug")) {
    px(p, 0, 48, kGridW, 16, QColor("#8C6D53"), ox, oy);
    box(p, 14, 51, 60, 11, QColor("#B45309"), ox, oy, QColor("#FEF3C7"));
    px(p, 17, 53, 54, 7, QColor("#92400E"), ox, oy);
    px(p, 20, 55, 48, 3, QColor("#FDE68A"), ox, oy);
  } else if (floorId == QLatin1String("slate_tile")) {
    px(p, 0, 48, kGridW, 16, QColor("#475569"), ox, oy);
    for (int y = 48; y < 64; y += 5) px(p, 0, y, kGridW, 1, QColor("#334155"), ox, oy);
    for (int x = 0; x < kGridW; x += 10) px(p, x, 48, 1, 16, QColor("#334155"), ox, oy);
  } else if (floorId == QLatin1String("tatami_mat")) {
    px(p, 0, 48, kGridW, 16, QColor("#C7B98B"), ox, oy);
    px(p, 0, 48, kGridW, 2, QColor("#14532D"), ox, oy);
    px(p, 0, 62, kGridW, 2, QColor("#14532D"), ox, oy);
    px(p, 43, 48, 2, 16, QColor("#14532D"), ox, oy);
  } else if (floorId == QLatin1String("terracotta_tile")) {
    px(p, 0, 48, kGridW, 16, QColor("#C26D4A"), ox, oy);
    for (int y = 48; y < 64; y += 4) px(p, 0, y, kGridW, 1, QColor("#9A4E31"), ox, oy);
    for (int x = 0; x < kGridW; x += 8) px(p, x, 48, 1, 16, QColor("#9A4E31"), ox, oy);
  } else if (floorId == QLatin1String("plush_carpet")) {
    px(p, 0, 48, kGridW, 16, QColor("#1E293B"), ox, oy);
    for (int y = 50; y < 63; y += 3) {
      for (int x = 2; x < kGridW; x += 6) {
        px(p, x, y, 2, 1, QColor("#334155"), ox, oy);
      }
    }
  } else if (floorId == QLatin1String("cyber_floor")) {
    px(p, 0, 48, kGridW, 16, QColor("#090D16"), ox, oy);
    for (int y = 49; y < 64; y += 4) px(p, 0, y, kGridW, 1, QColor(56, 189, 248, 95), ox, oy);
    for (int x = 4; x < kGridW; x += 10) px(p, x, 48, 1, 16, QColor(168, 85, 247, 95), ox, oy);
    px(p, 0, 48, kGridW, 1, (f % 2 == 0) ? QColor("#38BDF8") : QColor("#EC4899"), ox, oy);
  } else if (floorId == QLatin1String("cobblestone")) {
    px(p, 0, 48, kGridW, 16, QColor("#52525B"), ox, oy);
    for (int y = 48; y < 64; y += 4) {
      px(p, 0, y, kGridW, 1, QColor("#27272A"), ox, oy);
      const int shift = ((y / 4) % 2) * 4;
      for (int x = shift; x < kGridW; x += 8) {
        px(p, x, y, 1, 4, QColor("#27272A"), ox, oy);
      }
    }
  } else if (floorId == QLatin1String("herringbone_parquet")) {
    px(p, 0, 48, kGridW, 16, QColor("#B08253"), ox, oy);
    for (int y = 48; y < 64; y += 2) {
      for (int x = 0; x < kGridW; x += 8) {
        const int diag = ((y - 48) / 2) % 4;
        px(p, x + diag, y, 4, 2, QColor("#966A3E"), ox, oy);
        px(p, x + ((diag + 4) % 8), y, 2, 1, QColor("#C69A6B"), ox, oy);
      }
    }
    px(p, 0, 48, kGridW, 1, QColor("#7A522C"), ox, oy);
  } else if (floorId == QLatin1String("teak_deck")) {
    // Caulked golden-brown maritime teak ship deck planks
    px(p, 0, 48, kGridW, 16, QColor("#A16207"), ox, oy);
    for (int y = 48; y < 64; y += 4) {
      px(p, 0, y, kGridW, 1, QColor("#291A0C"), ox, oy); // dark tar caulking
      px(p, 0, y + 1, kGridW, 1, QColor("#CA8A04"), ox, oy); // sunlit teak grain
      const int shift = ((y / 4) % 2) * 9;
      for (int x = shift; x < kGridW; x += 18) {
        px(p, x, y, 1, 4, QColor("#291A0C"), ox, oy);
      }
    }
  } else if (floorId == QLatin1String("station_grating")) {
    // Industrial steel deck grating with subtle cyan sub-floor glow
    px(p, 0, 48, kGridW, 16, QColor("#1E293B"), ox, oy);
    for (int y = 48; y < 64; y += 3) {
      px(p, 0, y, kGridW, 1, QColor("#475569"), ox, oy);
    }
    for (int x = 0; x < kGridW; x += 4) {
      px(p, x, 48, 1, 16, QColor("#334155"), ox, oy);
    }
    px(p, 0, 48, kGridW, 1, QColor("#38BDF8"), ox, oy);
  } else if (floorId == QLatin1String("laser_grid_floor")) {
    // Synthwave glossy purple floor with pulsing pink/cyan neon grid
    px(p, 0, 48, kGridW, 16, QColor("#120520"), ox, oy);
    for (int y = 49; y < 64; y += 4) {
      px(p, 0, y, kGridW, 1, QColor(236, 72, 153, 130), ox, oy);
    }
    for (int x = 4; x < kGridW; x += 9) {
      px(p, x, 48, 1, 16, QColor(34, 211, 238, 110), ox, oy);
    }
    px(p, 0, 48, kGridW, 1, (f % 2 == 0) ? QColor("#22D3EE") : QColor("#EC4899"), ox, oy);
  }
}

// Draws wall clock styles mounted beside the window / bookshelf (x = 24..38, y = 2..21)
void drawClockHands(QPainter& p, int cx, int cy, int hourLen, int minLen,
                    const QColor& hourColor, const QColor& minColor,
                    const keytap::ClockHands& h, int ox, int oy) {
  static constexpr int kDx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  static constexpr int kDy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
  auto drawHand = [&](int dir, int cardinalLen, const QColor& col) {
    const int d = ((dir % 8) + 8) % 8;
    const bool diag = (d % 2) != 0;
    // Scale diagonals down by 1px so diagonal reach matches cardinal reach and fits 7x7 dials
    const int len = diag ? qMax(1, cardinalLen - 1) : cardinalLen;
    for (int i = 1; i <= len; ++i) {
      px(p, cx + kDx[d] * i, cy + kDy[d] * i, 1, 1, col, ox, oy);
    }
  };
  drawHand(h.minuteDir, minLen, minColor);
  drawHand(h.hourDir, hourLen, hourColor);
  px(p, cx, cy, 1, 1, hourColor, ox, oy);
}

void drawWallClock(QPainter& p, const QString& clockId, int f, int ox, int oy) {
  if (clockId == QLatin1String("none") || clockId.isEmpty()) return;

  const QTime now = QTime::currentTime();
  const keytap::ClockHands hands = keytap::approxClockHands(now);
  if (clockId == QLatin1String("classic_round")) {
    // Classic white round analog wall clock with live 8-direction hour/minute hands
    box(p, 26, 5, 11, 11, QColor("#F8FAFC"), ox, oy);
    px(p, 31, 6, 1, 1, QColor("#64748B"), ox, oy);  // 12
    px(p, 35, 10, 1, 1, QColor("#64748B"), ox, oy); // 3
    px(p, 31, 14, 1, 1, QColor("#64748B"), ox, oy); // 6
    px(p, 27, 10, 1, 1, QColor("#64748B"), ox, oy); // 9
    drawClockHands(p, 31, 10, 2, 3, kOutline, QColor("#DC2626"), hands, ox, oy);
  } else if (clockId == QLatin1String("digital_led")) {
    // Sleek black digital LED wall clock with glowing red digits & blinking colon
    box(p, 24, 7, 15, 7, QColor("#0F172A"), ox, oy);
    px(p, 26, 9, 2, 3, QColor("#EF4444"), ox, oy);
    px(p, 29, 9, 2, 3, QColor("#EF4444"), ox, oy);
    if (f % 2 == 0) {
      px(p, 32, 9, 1, 1, QColor("#FCA5A5"), ox, oy); // blinking colon
      px(p, 32, 11, 1, 1, QColor("#FCA5A5"), ox, oy);
    }
    px(p, 34, 9, 3, 3, QColor("#EF4444"), ox, oy);
  } else if (clockId == QLatin1String("cuckoo_clock")) {
    // Cozy alpine wooden chalet clock with pitched roof, 7x7 dial & swinging brass pendulum
    px(p, 28, 2, 7, 2, QColor("#B45309"), ox, oy);  // roof peak
    px(p, 25, 4, 13, 2, QColor("#92400E"), ox, oy); // roof eaves
    box(p, 26, 6, 11, 12, QColor("#78350F"), ox, oy); // chalet body
    px(p, 30, 7, 3, 2, QColor("#FDE047"), ox, oy);  // cuckoo window
    px(p, 28, 9, 7, 7, QColor("#FEF3C7"), ox, oy);  // 7x7 dial
    drawClockHands(p, 31, 12, 2, 3, kOutline, QColor("#DC2626"), hands, ox, oy);
    // Swinging brass pendulum
    const int pShift = (f == 1) ? -1 : ((f == 3) ? 1 : 0);
    px(p, 31 + pShift, 18, 1, 2, QColor("#D97706"), ox, oy);
    px(p, 30 + pShift, 20, 3, 2, QColor("#FACC15"), ox, oy);
  } else if (clockId == QLatin1String("neon_ring")) {
    // Glowing cyan/magenta minimalist neon wall clock
    const QColor ring = (f % 2 == 0) ? QColor("#38BDF8") : QColor("#EC4899");
    box(p, 26, 5, 11, 11, QColor("#0F172A"), ox, oy, ring);
    drawClockHands(p, 31, 10, 2, 3, QColor("#38BDF8"), QColor("#EC4899"), hands, ox, oy);
  } else if (clockId == QLatin1String("cat_pendulum")) {
    // Retro Kit-Cat black wall clock with 7x7 dial and wagging tail pendulum
    px(p, 27, 2, 2, 2, QColor("#18181B"), ox, oy); // left ear
    px(p, 34, 2, 2, 2, QColor("#18181B"), ox, oy); // right ear
    box(p, 27, 4, 9, 5, QColor("#18181B"), ox, oy); // head
    px(p, 29, 6, 1, 1, QColor("#FACC15"), ox, oy);  // yellow cat eyes
    px(p, 33, 6, 1, 1, QColor("#FACC15"), ox, oy);
    box(p, 26, 9, 11, 9, QColor("#18181B"), ox, oy); // body dial
    px(p, 28, 10, 7, 7, QColor("#F8FAFC"), ox, oy);  // 7x7 white clock face
    drawClockHands(p, 31, 13, 2, 3, kOutline, QColor("#DC2626"), hands, ox, oy);
    // Animated wagging cat-tail pendulum
    const int tailX = (f == 1) ? 29 : ((f == 3) ? 32 : 30);
    px(p, tailX, 18, 2, 4, QColor("#18181B"), ox, oy);
  } else if (clockId == QLatin1String("ships_wheel_clock")) {
    // Wooden ship's helm wheel framing a brass nautical clock with 7x7 parchment dial
    px(p, 30, 3, 3, 15, QColor("#78350F"), ox, oy); // vertical spokes
    px(p, 24, 9, 15, 3, QColor("#78350F"), ox, oy); // horizontal spokes
    px(p, 25, 4, 2, 2, QColor("#92400E"), ox, oy);  // diagonal spokes
    px(p, 36, 4, 2, 2, QColor("#92400E"), ox, oy);
    px(p, 25, 15, 2, 2, QColor("#92400E"), ox, oy);
    px(p, 36, 15, 2, 2, QColor("#92400E"), ox, oy);
    box(p, 26, 5, 11, 11, QColor("#D97706"), ox, oy); // brass rim
    px(p, 28, 7, 7, 7, QColor("#FEF3C7"), ox, oy);    // 7x7 parchment dial
    drawClockHands(p, 31, 10, 2, 3, kOutline, QColor("#DC2626"), hands, ox, oy);
  } else if (clockId == QLatin1String("orbital_clock")) {
    // Space Station titanium housing with glowing cyan mission elapsed time digits
    box(p, 24, 6, 15, 8, QColor("#334155"), ox, oy);
    px(p, 25, 7, 13, 6, QColor("#020617"), ox, oy);
    px(p, 26, 9, 2, 3, QColor("#38BDF8"), ox, oy);
    px(p, 29, 9, 2, 3, QColor("#38BDF8"), ox, oy);
    if (f % 2 == 0) {
      px(p, 32, 9, 1, 1, QColor("#7DD3FC"), ox, oy);
      px(p, 32, 11, 1, 1, QColor("#7DD3FC"), ox, oy);
    }
    px(p, 34, 9, 3, 3, QColor("#22D3EE"), ox, oy);
  } else if (clockId == QLatin1String("synth_clock")) {
    // Glowing 80s synthwave sunset circular wall clock
    box(p, 26, 5, 11, 11, QColor("#1E1B4B"), ox, oy, QColor("#EC4899"));
    px(p, 28, 7, 7, 3, QColor("#FACC15"), ox, oy);
    px(p, 28, 10, 7, 2, QColor("#F97316"), ox, oy);
    px(p, 28, 12, 7, 2, QColor("#EC4899"), ox, oy);
    drawClockHands(p, 31, 10, 2, 3, QColor("#1E1B4B"), QColor("#22D3EE"), hands, ox, oy);
  }
}

void drawWindowWeather(QPainter& p, const QString& weatherMode, int f, int ox, int oy) {
  QString mode = weatherMode;
  if (mode == QLatin1String("auto")) {
    const int m = QDate::currentDate().month();
    mode = (m == 12 || m == 1 || m == 2) ? QStringLiteral("snow") : QStringLiteral("clear");
  }
  if (mode == QLatin1String("rain")) {
    for (int i = 0; i < 6; ++i) {
      const int rx = 5 + ((i * 3 + f) % 14);
      const int ry = 9 + ((i * 5 + f * 4) % 24);
      px(p, rx, ry, 1, 3, QColor(147, 197, 253, 180), ox, oy);
    }
  } else if (mode == QLatin1String("snow")) {
    for (int i = 0; i < 7; ++i) {
      const int sx = 5 + ((i * 3 + (f % 2)) % 14);
      const int sy = 9 + ((i * 4 + f * 3) % 25);
      px(p, sx, sy, 2, 2, QColor(248, 250, 252, 210), ox, oy);
    }
  }
}

void drawSideBackground(QPainter& p, const QString& bgId, const QString& weather, int f, int ox, int oy) {
  if (bgId == QLatin1String("none") || bgId.isEmpty()) {
    return;
  }

  if (bgId == QLatin1String("live_window")) {
    const int h = QTime::currentTime().hour();
    if (h >= 20 || h < 5) {
      drawSideBackground(p, QStringLiteral("city_window"), weather, f, ox, oy);
      return;
    } else if (h >= 8 && h < 17) {
      drawSideBackground(p, QStringLiteral("day_window"), weather, f, ox, oy);
      return;
    }
    const bool isSunrise = (h >= 5 && h < 8);
    box(p, 2, 6, 20, 32, QColor("#475569"), ox, oy);
    px(p, 4, 8, 16, 10, isSunrise ? QColor("#6366F1") : QColor("#4C1D95"), ox, oy);
    px(p, 4, 18, 16, 8, isSunrise ? QColor("#F472B6") : QColor("#EC4899"), ox, oy);
    px(p, 4, 26, 16, 10, isSunrise ? QColor("#FDBA74") : QColor("#F97316"), ox, oy);
    px(p, 9, 25, 6, 5, QColor("#FDE047"), ox, oy);
    px(p, 4, 30, 16, 6, QColor("#1E293B"), ox, oy);
    drawWindowWeather(p, weather, f, ox, oy);
    px(p, 11, 8, 2, 28, QColor("#475569"), ox, oy);
    px(p, 4, 21, 16, 2, QColor("#475569"), ox, oy);
    box(p, 1, 37, 22, 3, QColor("#64748B"), ox, oy);
    return;
  }

  if (bgId == QLatin1String("city_window")) {
    box(p, 2, 6, 20, 32, QColor("#334155"), ox, oy);
    px(p, 4, 8, 16, 28, QColor("#0B1120"), ox, oy);
    px(p, 4, 18, 16, 18, QColor("#111C33"), ox, oy); // horizon glow
    // Crescent moon
    px(p, 15, 10, 3, 4, QColor("#FEF08A"), ox, oy);
    px(p, 14, 11, 2, 2, QColor("#FEF08A"), ox, oy);
    px(p, 16, 11, 2, 2, QColor("#0B1120"), ox, oy);
    // Twinkling stars
    px(p, 6, 10, 1, 1, (f % 2 == 0) ? QColor("#F8FAFC") : QColor("#64748B"), ox, oy);
    px(p, 10, 12, 1, 1, (f % 2 == 1) ? QColor("#F8FAFC") : QColor("#64748B"), ox, oy);
    px(p, 7, 15, 1, 1, QColor("#94A3B8"), ox, oy);
    // City skyline buildings
    px(p, 4, 24, 5, 12, QColor("#1E293B"), ox, oy);
    px(p, 9, 20, 6, 16, QColor("#172033"), ox, oy);
    px(p, 15, 25, 5, 11, QColor("#1E293B"), ox, oy);
    // Lit apartment windows
    px(p, 5, 26, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 7, 29, 1, 1, QColor("#38BDF8"), ox, oy);
    px(p, 10, 22, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 12, 22, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 11, 26, 1, 1, QColor("#38BDF8"), ox, oy);
    px(p, 13, 30, 1, 1, QColor("#FACC15"), ox, oy);
    px(p, 17, 27, 1, 1, (f == 2) ? QColor("#FACC15") : QColor("#94A3B8"), ox, oy);
    px(p, 16, 31, 1, 1, QColor("#FACC15"), ox, oy);
    drawWindowWeather(p, weather, f, ox, oy);
    // Window crossbars & sill
    px(p, 11, 8, 2, 28, QColor("#334155"), ox, oy);
    px(p, 4, 21, 16, 2, QColor("#334155"), ox, oy);
    box(p, 1, 37, 22, 3, QColor("#64748B"), ox, oy);
  } else if (bgId == QLatin1String("day_window")) {
    box(p, 2, 6, 20, 32, QColor("#CBD5E1"), ox, oy);
    px(p, 4, 8, 16, 12, QColor("#38BDF8"), ox, oy);
    px(p, 4, 20, 16, 10, QColor("#7DD3FC"), ox, oy);
    // Sun
    px(p, 15, 10, 3, 3, QColor("#FDE047"), ox, oy);
    px(p, 16, 9, 1, 5, QColor(253, 224, 71, 140), ox, oy);
    px(p, 14, 11, 5, 1, QColor(253, 224, 71, 140), ox, oy);
    // Fluffy drifting cloud
    const int cx = 5 + (f % 3);
    px(p, cx, 14, 6, 2, QColor("#FFFFFF"), ox, oy);
    px(p, cx + 1, 13, 4, 1, QColor("#FFFFFF"), ox, oy);
    // Rolling green hills
    px(p, 4, 30, 16, 6, QColor("#4ADE80"), ox, oy);
    px(p, 4, 32, 9, 4, QColor("#22C55E"), ox, oy);
    px(p, 12, 31, 8, 5, QColor("#16A34A"), ox, oy);
    drawWindowWeather(p, weather, f, ox, oy);
    // Crossbars & sill
    px(p, 11, 8, 2, 28, QColor("#E2E8F0"), ox, oy);
    px(p, 4, 21, 16, 2, QColor("#E2E8F0"), ox, oy);
    box(p, 1, 37, 22, 3, QColor("#94A3B8"), ox, oy);
  } else if (bgId == QLatin1String("rainy_mountain")) {
    // Cozy wood-framed alpine window with misty snow-capped peaks & gentle rain
    box(p, 2, 6, 20, 32, QColor("#5C4033"), ox, oy);
    px(p, 4, 8, 16, 12, QColor("#475569"), ox, oy);  // misty storm sky
    px(p, 4, 20, 16, 16, QColor("#64748B"), ox, oy); // low valley mist
    // Distant alpine mountain peaks
    px(p, 5, 22, 8, 14, QColor("#334155"), ox, oy);
    px(p, 7, 18, 4, 4, QColor("#334155"), ox, oy);
    px(p, 8, 17, 2, 2, QColor("#E2E8F0"), ox, oy);   // snow peak 1
    px(p, 12, 20, 8, 16, QColor("#1E293B"), ox, oy);
    px(p, 14, 15, 4, 5, QColor("#1E293B"), ox, oy);
    px(p, 15, 14, 2, 3, QColor("#F8FAFC"), ox, oy);  // snow peak 2
    // Evergreen pine treeline
    px(p, 4, 31, 16, 5, QColor("#14532D"), ox, oy);
    px(p, 6, 29, 3, 3, QColor("#166534"), ox, oy);
    px(p, 14, 30, 4, 2, QColor("#166534"), ox, oy);
    // Animated gentle rain streaks
    for (int i = 0; i < 7; ++i) {
      const int rx = 5 + ((i * 3 + f) % 14);
      const int ry = 9 + ((i * 5 + f * 4) % 24);
      px(p, rx, ry, 1, 3, QColor(147, 197, 253, 190), ox, oy);
    }
    // Wooden crossbars & sill
    px(p, 11, 8, 2, 28, QColor("#5C4033"), ox, oy);
    px(p, 4, 21, 16, 2, QColor("#5C4033"), ox, oy);
    box(p, 1, 37, 22, 3, QColor("#78523E"), ox, oy);
  } else if (bgId == QLatin1String("bookshelf")) {
    box(p, 2, 6, 20, 52, QColor("#6B4423"), ox, oy);
    // 4 recessed shelves
    for (int s = 0; s < 4; ++s) {
      px(p, 4, 9 + s * 12, 16, 10, QColor("#3B2314"), ox, oy);
      px(p, 4, 19 + s * 12, 16, 2, QColor("#855830"), ox, oy);
    }
    // Shelf 1 books
    px(p, 5, 11, 3, 8, QColor("#EF4444"), ox, oy);
    px(p, 6, 12, 1, 6, QColor("#FCA5A5"), ox, oy);
    px(p, 8, 12, 2, 7, QColor("#3B82F6"), ox, oy);
    px(p, 10, 10, 3, 9, QColor("#10B981"), ox, oy);
    px(p, 14, 13, 2, 6, QColor("#F59E0B"), ox, oy);
    px(p, 16, 11, 3, 8, QColor("#8B5CF6"), ox, oy);
    // Shelf 2 books + small plant
    px(p, 5, 22, 3, 9, QColor("#06B6D4"), ox, oy);
    px(p, 8, 24, 3, 7, QColor("#EC4899"), ox, oy);
    px(p, 12, 23, 2, 8, QColor("#EAB308"), ox, oy);
    px(p, 16, 27, 3, 4, QColor("#C26D4A"), ox, oy); // tiny pot
    px(p, 16, 25, 3, 2, QColor("#22C55E"), ox, oy);
    // Shelf 3 books + globe
    px(p, 5, 35, 3, 8, QColor("#6366F1"), ox, oy);
    px(p, 8, 36, 2, 7, QColor("#14B8A6"), ox, oy);
    px(p, 10, 34, 3, 9, QColor("#F97316"), ox, oy);
    px(p, 15, 36, 4, 4, QColor("#38BDF8"), ox, oy); // globe
    px(p, 16, 37, 2, 2, QColor("#4ADE80"), ox, oy);
    px(p, 16, 40, 2, 3, QColor("#94A3B8"), ox, oy);
    // Shelf 4 stacked books
    px(p, 5, 51, 9, 2, QColor("#DC2626"), ox, oy);
    px(p, 6, 53, 9, 2, QColor("#2563EB"), ox, oy);
  } else if (bgId == QLatin1String("string_lights")) {
    px(p, 2, 5, 20, 2, QColor("#334155"), ox, oy);
    for (int col = 0; col < 3; ++col) {
      const int sx = 5 + col * 6;
      px(p, sx, 7, 1, 36, QColor(71, 85, 105, 130), ox, oy);
      for (int row = 0; row < 4; ++row) {
        const int sy = 11 + row * 8;
        const bool bright = ((col + row + f) % 2 == 0);
        px(p, sx - 2, sy - 1, 5, 4, bright ? QColor(253, 224, 71, 50) : QColor(245, 158, 11, 25), ox, oy);
        px(p, sx - 1, sy, 3, 2, bright ? QColor("#FEF08A") : QColor("#F59E0B"), ox, oy);
        px(p, sx, sy, 1, 1, QColor("#FFFFFF"), ox, oy);
      }
    }
  } else if (bgId == QLatin1String("neon_studio")) {
    box(p, 2, 6, 20, 50, QColor("#0F172A"), ox, oy);
    for (int r = 0; r < 4; ++r) {
      for (int c = 0; c < 2; ++c) {
        px(p, 5 + c * 8, 10 + r * 11, 6, 8, QColor("#1E293B"), ox, oy);
        px(p, 6 + c * 8, 11 + r * 11, 4, 6, QColor("#263348"), ox, oy);
      }
    }
    const QColor bar = (f % 2 == 0) ? QColor("#EC4899") : QColor("#38BDF8");
    const QColor bar2 = (f % 2 == 0) ? QColor("#38BDF8") : QColor("#A855F7");
    px(p, 3, 7, 1, 48, bar, ox, oy);
    px(p, 20, 7, 1, 48, bar2, ox, oy);
    px(p, 4, 7, 16, 1, bar, ox, oy);
  } else if (bgId == QLatin1String("aquarium")) {
    // Illuminated fish tank on wooden stand
    box(p, 2, 37, 20, 21, QColor("#334155"), ox, oy); // stand cabinet
    px(p, 4, 40, 16, 15, QColor("#1E293B"), ox, oy);
    box(p, 2, 12, 20, 26, QColor("#0284C7"), ox, oy); // water tank
    px(p, 4, 14, 16, 20, QColor("#0369A1"), ox, oy);
    px(p, 4, 33, 16, 3, QColor("#EAB308"), ox, oy);   // sandy bottom
    // Swaying green seaweed
    px(p, 6 + (f % 2), 25, 2, 8, QColor("#22C55E"), ox, oy);
    px(p, 16 - (f % 2), 27, 2, 6, QColor("#16A34A"), ox, oy);
    // Swimming orange goldfish + cyan tetra
    const int fx = 6 + ((f * 2) % 9);
    px(p, fx, 20, 4, 2, QColor("#F97316"), ox, oy);
    px(p, fx - 1, 20, 1, 2, QColor("#FACC15"), ox, oy);
    const int tx = 15 - ((f * 2) % 8);
    px(p, tx, 27, 3, 2, QColor("#38BDF8"), ox, oy);
    // Rising bubbles
    px(p, 9, 24 - (f * 3) % 10, 1, 1, QColor("#E0F2FE"), ox, oy);
    px(p, 14, 28 - ((f + 2) * 3) % 10, 1, 1, QColor("#E0F2FE"), ox, oy);
  } else if (bgId == QLatin1String("fireplace")) {
    // Cozy brick fireplace with crackling pixel fire
    box(p, 2, 14, 20, 44, QColor("#7F1D1D"), ox, oy);
    // Brick pattern
    for (int r = 0; r < 6; ++r) {
      px(p, 3, 16 + r * 4, 18, 1, QColor("#450A0A"), ox, oy);
    }
    box(p, 1, 14, 22, 4, QColor("#5C4033"), ox, oy); // wood mantel
    px(p, 5, 11, 3, 3, QColor("#F8FAFC"), ox, oy);   // mantel candle
    px(p, 6, 9, 1, 2, (f % 2 == 0) ? QColor("#FDE047") : QColor("#F97316"), ox, oy);
    // Hearth opening
    box(p, 5, 36, 14, 20, QColor("#18181B"), ox, oy);
    // Animated crackling flames
    const int fh = (f % 2 == 0) ? 10 : 8;
    px(p, 8, 55 - fh, 8, fh, QColor("#EA580C"), ox, oy);
    px(p, 9, 55 - fh + 2, 6, fh - 2, QColor("#F97316"), ox, oy);
    px(p, 10, 55 - fh + 4, 4, fh - 4, QColor("#FDE047"), ox, oy);
    px(p, 11 + (f % 2), 43, 1, 2, QColor("#FACC15"), ox, oy); // spark
  } else if (bgId == QLatin1String("arcade_cabinet")) {
    // Standing retro arcade cabinet
    box(p, 3, 8, 18, 50, QColor("#312E81"), ox, oy);
    box(p, 5, 10, 14, 5, QColor("#EC4899"), ox, oy); // glowing marquee
    px(p, 7, 12, 10, 1, QColor("#FEF08A"), ox, oy);
    box(p, 5, 17, 14, 14, QColor("#020617"), ox, oy); // arcade CRT
    // Animated space invader pixels inside arcade screen
    px(p, 7 + (f % 3) * 2, 20, 3, 2, QColor("#22C55E"), ox, oy);
    px(p, 11, 27 - (f % 3) * 2, 1, 2, QColor("#FACC15"), ox, oy);
    px(p, 10, 28, 3, 1, QColor("#38BDF8"), ox, oy);
    // Joystick & buttons deck
    box(p, 4, 32, 16, 4, QColor("#1E1B4B"), ox, oy);
    px(p, 7, 30, 2, 2, QColor("#EF4444"), ox, oy); // red joystick ball
    px(p, 12, 33, 2, 1, QColor("#FACC15"), ox, oy);
    px(p, 15, 33, 2, 1, QColor("#38BDF8"), ox, oy);
    // Coin door
    box(p, 8, 42, 8, 10, QColor("#1E293B"), ox, oy);
    px(p, 10, 45, 2, 2, QColor("#EF4444"), ox, oy);
  } else if (bgId == QLatin1String("plant_wall")) {
    // 3 floating wooden plant shelves with trailing ivy & ferns
    for (int s = 0; s < 3; ++s) {
      const int sy = 16 + s * 15;
      box(p, 2, sy, 20, 3, QColor("#8C6D53"), ox, oy);
      // Left potted fern
      box(p, 4, sy - 5, 5, 5, QColor("#C26D4A"), ox, oy);
      px(p, 3, sy - 9, 7, 4, QColor("#15803D"), ox, oy);
      px(p, 5, sy - 11, 3, 4, QColor("#22C55E"), ox, oy);
      // Right trailing ivy pot
      box(p, 14, sy - 5, 5, 5, QColor("#E2E8F0"), ox, oy);
      px(p, 13, sy - 8, 7, 3, QColor("#16A34A"), ox, oy);
      px(p, 18, sy + 2, 2, 7 + (f % 2), QColor("#4ADE80"), ox, oy); // hanging vine
    }
  } else if (bgId == QLatin1String("vinyl_corner")) {
    // Tall hi-fi speaker + retro wood turntable cabinet with spinning vinyl
    box(p, 2, 34, 20, 24, QColor("#78350F"), ox, oy); // record cabinet
    // Record spines stored in lower shelf
    px(p, 4, 46, 2, 10, QColor("#EF4444"), ox, oy);
    px(p, 6, 46, 2, 10, QColor("#38BDF8"), ox, oy);
    px(p, 8, 46, 2, 10, QColor("#FACC15"), ox, oy);
    px(p, 10, 46, 2, 10, QColor("#A855F7"), ox, oy);
    px(p, 12, 46, 2, 10, QColor("#22C55E"), ox, oy);
    // Turntable platter & spinning black vinyl
    box(p, 3, 29, 18, 6, QColor("#92400E"), ox, oy);
    px(p, 5, 30, 12, 3, QColor("#18181B"), ox, oy);
    px(p, 10, 31, 2, 1, QColor("#EF4444"), ox, oy); // red label
    px(p, 6 + (f % 3) * 3, 30, 2, 1, QColor("#64748B"), ox, oy); // spin sheen
    px(p, 17, 28, 2, 4, QColor("#CBD5E1"), ox, oy); // tonearm
    // Wall-mounted hi-fi speaker above turntable with pulsing woofer
    box(p, 4, 8, 16, 19, QColor("#1E293B"), ox, oy);
    const int pulse = (f % 2 == 0) ? 1 : 0;
    box(p, 7, 10, 10, 5, QColor("#334155"), ox, oy); // tweeter
    px(p, 11, 12, 2, 1, QColor("#F59E0B"), ox, oy);
    box(p, 6 - pulse, 16 - pulse, 12 + pulse * 2, 9 + pulse * 2, QColor("#0F172A"), ox, oy); // pulsing woofer
    px(p, 10, 19, 4, 3, QColor("#F59E0B"), ox, oy);
  } else if (bgId == QLatin1String("hero_rooftop")) {
    // Gotham-style night rooftop with glowing yellow sky spotlight beam!
    box(p, 2, 6, 20, 34, QColor("#1E293B"), ox, oy);
    px(p, 4, 8, 16, 30, QColor("#090D16"), ox, oy);
    // Diagonal golden spotlight beam cutting up across the clouds
    for (int i = 0; i < 12; ++i) {
      px(p, 15 - i, 32 - i * 2, 3 + (i / 3), 2, QColor(250, 204, 21, 55), ox, oy);
    }
    px(p, 6, 10, 5, 5, (f % 2 == 0) ? QColor("#FEF08A") : QColor("#FACC15"), ox, oy); // signal circle
    px(p, 7, 12, 3, 1, QColor("#090D16"), ox, oy);                                     // emblem silhouette
    // Gothic city spires
    px(p, 4, 26, 4, 12, QColor("#1E293B"), ox, oy);
    px(p, 9, 22, 5, 16, QColor("#172033"), ox, oy);
    px(p, 15, 28, 5, 10, QColor("#1E293B"), ox, oy);
    px(p, 11, 25, 1, 1, QColor("#38BDF8"), ox, oy);
    px(p, 11, 29, 1, 1, QColor("#FACC15"), ox, oy);
  } else if (bgId == QLatin1String("castle_tower")) {
    // Stone castle arch window overlooking floating purple magic lanterns
    box(p, 2, 6, 20, 34, QColor("#64748B"), ox, oy);
    px(p, 4, 8, 16, 30, QColor("#1E1B4B"), ox, oy);
    px(p, 4, 8, 2, 2, QColor("#64748B"), ox, oy);  // rounded arch corners
    px(p, 18, 8, 2, 2, QColor("#64748B"), ox, oy);
    // Misty twilight mountains
    px(p, 4, 28, 9, 10, QColor("#312E81"), ox, oy);
    px(p, 11, 25, 9, 13, QColor("#4338CA"), ox, oy);
    // Floating glowing arcane lanterns
    px(p, 7, 14 + (f % 2), 2, 3, QColor("#FACC15"), ox, oy);
    px(p, 14, 18 - (f % 2), 2, 3, QColor("#C084FC"), ox, oy);
    px(p, 11, 11 + ((f + 1) % 2), 1, 2, QColor("#38BDF8"), ox, oy);
  } else if (bgId == QLatin1String("haunted_graveyard")) {
    // Gothic window with huge crimson blood moon, flying bats & crooked tree
    box(p, 2, 6, 20, 34, QColor("#292524"), ox, oy);
    px(p, 4, 8, 16, 30, QColor("#18080A"), ox, oy);
    // Huge blood moon
    px(p, 7, 10, 10, 10, QColor("#991B1B"), ox, oy);
    px(p, 8, 11, 8, 8, QColor("#DC2626"), ox, oy);
    px(p, 10, 12, 3, 2, QColor("#EF4444"), ox, oy);
    // Animated flying bats
    const int bx = 5 + (f % 3) * 3;
    px(p, bx, 14 + (f % 2), 3, 1, kOutline, ox, oy);
    px(p, bx + 1, 15 + (f % 2), 1, 1, kOutline, ox, oy);
    // Crooked haunted tree & tombstone
    px(p, 5, 24, 2, 14, QColor("#09090B"), ox, oy);
    px(p, 7, 26, 4, 1, QColor("#09090B"), ox, oy);
    px(p, 14, 31, 4, 7, QColor("#44403C"), ox, oy); // tombstone
  } else if (bgId == QLatin1String("ship_porthole")) {
    // Riveted brass ship porthole overlooking rolling ocean waves, sunset sky & distant sail
    box(p, 2, 10, 20, 20, QColor("#B45309"), ox, oy); // brass ring
    px(p, 3, 11, 18, 18, QColor("#D97706"), ox, oy);
    // Brass bolts
    px(p, 4, 12, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 19, 12, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 4, 27, 1, 1, QColor("#FEF08A"), ox, oy);
    px(p, 19, 27, 1, 1, QColor("#FEF08A"), ox, oy);
    // Glass interior: warm sunset sky + ocean
    px(p, 5, 13, 14, 7, QColor("#F97316"), ox, oy);
    px(p, 5, 13, 14, 3, QColor("#0284C7"), ox, oy);
    px(p, 14, 15, 3, 3, QColor("#FDE047"), ox, oy); // setting sun
    // Distant pirate ship silhouette
    const int shipX = 7 + (f % 2);
    px(p, shipX, 18, 5, 2, QColor("#1E293B"), ox, oy);
    px(p, shipX + 2, 15, 1, 3, QColor("#1E293B"), ox, oy);
    px(p, shipX + 1, 16, 3, 2, QColor("#F8FAFC"), ox, oy);
    // Animated rolling ocean waves
    px(p, 5, 20, 14, 7, QColor("#0369A1"), ox, oy);
    px(p, 5 + (f % 3), 21, 5, 1, QColor("#38BDF8"), ox, oy);
    px(p, 11 - (f % 3), 23, 6, 1, QColor("#7DD3FC"), ox, oy);
    px(p, 6 + ((f + 1) % 3), 25, 5, 1, QColor("#38BDF8"), ox, oy);
  } else if (bgId == QLatin1String("mars_porthole")) {
    // Space Station steel airlock porthole overlooking the red planet Mars & twinkling stars
    box(p, 2, 9, 20, 22, QColor("#64748B"), ox, oy);
    px(p, 3, 10, 18, 20, QColor("#94A3B8"), ox, oy);
    px(p, 5, 12, 14, 16, QColor("#020617"), ox, oy); // deep space
    // Twinkling stars
    px(p, 6, 14, 1, 1, (f % 2 == 0) ? QColor("#FFFFFF") : QColor("#38BDF8"), ox, oy);
    px(p, 16, 13, 1, 1, QColor("#F8FAFC"), ox, oy);
    px(p, 7, 24, 1, 1, (f % 2 == 1) ? QColor("#FFFFFF") : QColor("#94A3B8"), ox, oy);
    // Red Planet Mars with polar ice cap & surface bands
    px(p, 8, 15, 9, 9, QColor("#C2410C"), ox, oy);
    px(p, 9, 16, 7, 7, QColor("#EA580C"), ox, oy);
    px(p, 10, 15, 4, 1, QColor("#F8FAFC"), ox, oy); // polar ice cap
    px(p, 10, 19, 5, 2, QColor("#9A3412"), ox, oy); // canyon band
    px(p, 15, 16, 2, 2, QColor("#FDBA74"), ox, oy); // sunlit rim
  } else if (bgId == QLatin1String("printer_workbench")) {
    // Sturdy workbench table with an animated 3D printer
    box(p, 1, 36, 22, 3, QColor("#8C6D53"), ox, oy);
    px(p, 3, 39, 2, 19, QColor("#5C4534"), ox, oy);
    px(p, 19, 39, 2, 19, QColor("#5C4534"), ox, oy);
    // Filament spools on lower shelf
    px(p, 3, 47, 18, 1, QColor("#5C4534"), ox, oy);
    box(p, 5, 48, 5, 5, QColor("#F97316"), ox, oy);
    box(p, 12, 48, 5, 5, QColor("#22C55E"), ox, oy);
    // Printer uprights + top bar
    px(p, 3, 12, 2, 24, QColor("#334155"), ox, oy);
    px(p, 19, 12, 2, 24, QColor("#334155"), ox, oy);
    px(p, 3, 12, 18, 2, QColor("#334155"), ox, oy);
    // Base + LCD
    box(p, 3, 33, 18, 3, QColor("#475569"), ox, oy);
    px(p, 15, 34, 4, 1, QColor("#38BDF8"), ox, oy);
    // Print bed + growing print
    px(p, 5, 31, 14, 2, QColor("#64748B"), ox, oy);
    const int h = 2 + f;
    const int gantryY = 29 - h;
    const int nx = 6 + (f * 3) % 10;
    px(p, 10, 31 - h, 4, h, QColor("#F97316"), ox, oy);
    // Gantry, head, hot tip
    px(p, 5, gantryY, 14, 1, QColor("#94A3B8"), ox, oy);
    box(p, nx, gantryY - 2, 4, 4, QColor("#E2E8F0"), ox, oy);
    px(p, nx + 1, gantryY + 2, 2, 1, QColor("#EF4444"), ox, oy);
    // Spool on top
    box(p, 9, 7, 6, 5, QColor("#F97316"), ox, oy);
    px(p, 11, 9, 2, 1, QColor("#1E293B"), ox, oy);
  }
}

// ---------------------------------------------------------------------------

} // namespace keytap::sprite
