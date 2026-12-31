// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QPainter>
#include <QSet>
#include <QString>
#include <QtMath>

namespace keytap::sprite {

constexpr int kGridW = 88;     // 24px side-room area + 64px detailed desk scene
constexpr int kGridH = 64;
constexpr int kCellScale = 3;  // 264x192 per cell (exact 1:1 native pixels at 2x widget size)
constexpr int kRows = 8;       // 0:idle, 1:steady, 2:flow, 3:overdrive, 4:look, 5:stretch, 6:snooze, 7:wake

inline const QColor kOutline("#141821");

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

inline void px(QPainter& p, double x, double y, double w, double h, const QColor& color, int ox, int oy) {
  p.fillRect(
    qRound((x + ox) * kCellScale),
    qRound((y + oy) * kCellScale),
    qRound(w * kCellScale),
    qRound(h * kCellScale),
    color
  );
}

// Draws a filled rectangle with a crisp 1px dark outline
inline void box(QPainter& p, int x, int y, int w, int h, const QColor& fill, int ox, int oy, const QColor& border = kOutline) {
  px(p, x, y, w, h, border, ox, oy);
  if (w > 2 && h > 2) {
    px(p, x + 1, y + 1, w - 2, h - 2, fill, ox, oy);
  }
}

void drawWall(QPainter& p, const QString& wallId, int f, int ox, int oy);
void drawFloor(QPainter& p, const QString& floorId, int f, int ox, int oy);
void drawClockHands(QPainter& p, int cx, int cy, int hrLen, int minLen, const QColor& hrCol, const QColor& minCol, int ox, int oy);
void drawWallClock(QPainter& p, const QString& clockId, int f, int ox, int oy);
void drawWindowWeather(QPainter& p, const QString& mode, int f, int x, int y, int w, int h, int ox, int oy);
void drawSideBackground(QPainter& p, const QString& bgId, const QString& weather, int f, int ox, int oy);
void drawMascotStateCue(QPainter& p, int rowIdx, int f, int x, int y, int ox, int oy);
void drawMascot(QPainter& p, const QString& mascotId, int rowIdx, int f, int ox, int oy, bool roaming = false);
void drawWorkerFrame(QPainter& p, int rowIdx, int frame, const RenderConfig& cfg, int cellOx, int cellOy);

} // namespace keytap::sprite
