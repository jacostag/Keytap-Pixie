#include "SpriteSheetProvider.hpp"
#include "ClockMath.hpp"
#include "CustomizationCatalog.hpp"
#include "SceneLayout.hpp"
#include "GamificationEngine.hpp"

#include <QDate>
#include <QPainter>
#include <QSet>
#include <QTime>
#include <QtMath>

namespace {

constexpr int kGridW = 88;     // 24px side-room area + 64px detailed desk scene
constexpr int kGridH = 64;
constexpr int kCellScale = 3;  // 264x192 per cell (exact 1:1 native pixels at 2x widget size)
constexpr int kRows = 8;       // 0:idle, 1:steady, 2:flow, 3:overdrive, 4:look, 5:stretch, 6:snooze, 7:wake

const QColor kOutline("#141821");

struct RenderConfig {
  QString characterId;
  QString outfitId;
  QString desktopId;
  QString deskSize;
  QString monitorId;
  QString screenAnimId;
  QString mascotId;
  QString backgroundId;
  QString wallClockId;
  QString wallId;
  QString floorId;
  QString windowWeather;
  QSet<QString> accessories;
  QString customColorHex;
  bool showCoffeeSteam = true;
  bool deskLampOn = true;
  bool mascotRoaming = false;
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

// Draws a filled rectangle with a crisp 1px dark outline
void box(QPainter& p, int x, int y, int w, int h, const QColor& fill, int ox, int oy, const QColor& border = kOutline) {
  px(p, x, y, w, h, border, ox, oy);
  if (w > 2 && h > 2) {
    px(p, x + 1, y + 1, w - 2, h - 2, fill, ox, oy);
  }
}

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

void drawMascot(QPainter& p, const QString& mascotId, int rowIdx, int f, int ox, int oy, bool roaming = false) {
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

} // namespace

SpriteSheetProvider::SpriteSheetProvider(GamificationEngine* engine)
  : QQuickImageProvider(QQuickImageProvider::Image),
    m_engine(engine) {}

QImage SpriteSheetProvider::requestImage(const QString& id, QSize* size, const QSize& /*requestedSize*/) {
  if (id.startsWith(QLatin1String("mascot"))) {
    // Dedicated 4-frame state-reactive roaming mascot strip: "mascot/<0..7>?<rev>" or "mascot?<rev>"
    int row = 0;
    if (id.startsWith(QLatin1String("mascot/"))) {
      const int qIdx = id.indexOf(QLatin1Char('?'));
      const QString rowStr = (qIdx > 7) ? id.mid(7, qIdx - 7) : id.mid(7);
      bool ok = false;
      const int parsed = rowStr.toInt(&ok);
      if (ok && parsed >= 0 && parsed < kRows) {
        row = parsed;
      }
    }

    constexpr int kCellW = 32 * kCellScale; // 96
    constexpr int kCellH = 20 * kCellScale; // 60
    QImage strip(kCellW * 4, kCellH, QImage::Format_ARGB32_Premultiplied);
    strip.fill(Qt::transparent);

    const QString mascotId = m_engine ? m_engine->equippedMascotId() : QString();
    if (!mascotId.isEmpty() && mascotId != QLatin1String("none")) {
      QImage rawFrames[4];
      QRect unionRect;
      for (int f = 0; f < 4; ++f) {
        rawFrames[f] = QImage(64 * kCellScale, 64 * kCellScale, QImage::Format_ARGB32_Premultiplied);
        rawFrames[f].fill(Qt::transparent);
        QPainter rp(&rawFrames[f]);
        rp.setRenderHint(QPainter::Antialiasing, false);
        drawMascot(rp, mascotId, row, f, 0, 0, true);
        rp.end();

        // Find tight non-transparent bounding box
        int minX = rawFrames[f].width(), minY = rawFrames[f].height();
        int maxX = -1, maxY = -1;
        for (int y = 0; y < rawFrames[f].height(); ++y) {
          const auto* line = reinterpret_cast<const QRgb*>(rawFrames[f].constScanLine(y));
          for (int x = 0; x < rawFrames[f].width(); ++x) {
            if (qAlpha(line[x]) > 0) {
              if (x < minX) minX = x;
              if (x > maxX) maxX = x;
              if (y < minY) minY = y;
              if (y > maxY) maxY = y;
            }
          }
        }
        if (maxX >= minX && maxY >= minY) {
          const QRect r(minX, minY, maxX - minX + 1, maxY - minY + 1);
          unionRect = unionRect.isNull() ? r : unionRect.united(r);
        }
      }

      if (!unionRect.isNull()) {
        QPainter sp(&strip);
        sp.setRenderHint(QPainter::Antialiasing, false);
        sp.setRenderHint(QPainter::SmoothPixmapTransform, false);
        const int drawW = qMin(kCellW, unionRect.width());
        const int drawH = qMin(kCellH, unionRect.height());
        const int dstOffX = (kCellW - drawW) / 2;
        const int dstOffY = kCellH - drawH; // bottom-aligned on the floor
        for (int f = 0; f < 4; ++f) {
          sp.drawImage(
            QRect(f * kCellW + dstOffX, dstOffY, drawW, drawH),
            rawFrames[f],
            QRect(unionRect.x(), unionRect.y(), drawW, drawH)
          );
        }
      }
    }

    if (size) {
      *size = strip.size();
    }
    return strip;
  }

  RenderConfig cfg;
  if (m_engine) {
    cfg.characterId = m_engine->equippedCharacterId();
    cfg.outfitId = m_engine->equippedOutfitId();
    cfg.desktopId = m_engine->equippedDesktopId();
    cfg.deskSize = m_engine->deskSize();
    cfg.monitorId = m_engine->equippedMonitorId();
    cfg.screenAnimId = m_engine->equippedScreenAnimId();
    cfg.mascotId = m_engine->equippedMascotId();
    cfg.backgroundId = m_engine->equippedBackgroundId();
    cfg.wallClockId = m_engine->equippedWallClockId();
    cfg.wallId = m_engine->equippedWallId();
    cfg.floorId = m_engine->equippedFloorId();
    cfg.windowWeather = m_engine->windowWeather();
    const QStringList acc = m_engine->equippedAccessories();
    cfg.accessories = QSet<QString>(acc.begin(), acc.end());
    cfg.customColorHex = m_engine->customColorHex();
    cfg.showCoffeeSteam = m_engine->showCoffeeSteam();
    cfg.deskLampOn = m_engine->deskLampOn();
    cfg.mascotRoaming = m_engine->mascotRoaming();
  }

  constexpr int kSheetW = kGridW * 4 * kCellScale;       // 1056 (4 cols * 264)

  // Single-row on-demand strip ("row/<0..7>?<rev>"): 1056x192 (~0.8 MB vs 6.5 MB full sheet)
  if (id.startsWith(QLatin1String("row/"))) {
    const int qIdx = id.indexOf(QLatin1Char('?'));
    const QString rowStr = (qIdx > 4) ? id.mid(4, qIdx - 4) : id.mid(4);
    bool ok = false;
    int row = rowStr.toInt(&ok);
    if (!ok || row < 0 || row >= kRows) {
      row = 0;
    }

    constexpr int kRowH = kGridH * kCellScale;           // 192
    QImage strip(kSheetW, kRowH, QImage::Format_ARGB32_Premultiplied);
    strip.fill(Qt::transparent);

    QPainter painter(&strip);
    painter.setRenderHint(QPainter::Antialiasing, false);
    for (int col = 0; col < 4; ++col) {
      drawWorkerFrame(painter, row, col, cfg, col * kGridW, 0);
    }

    if (size) {
      *size = strip.size();
    }
    return strip;
  }

  constexpr int kSheetH = kGridH * kRows * kCellScale;   // 1536 (8 rows * 192)
  QImage sheet(kSheetW, kSheetH, QImage::Format_ARGB32_Premultiplied);
  sheet.fill(Qt::transparent);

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
