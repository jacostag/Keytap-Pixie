// SPDX-License-Identifier: GPL-3.0-or-later
#include "SpriteSheetProvider.hpp"
#include "GamificationEngine.hpp"
#include "sprite/SpriteRenderCommon.hpp"

#include <QPainter>
#include <QSet>

using namespace keytap::sprite;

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
