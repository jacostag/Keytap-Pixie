#pragma once

#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QString>

namespace keytap {

inline int deskOffsetX(bool hasSideBackground) {
  return hasSideBackground ? 24 : 12;
}

constexpr int kMugRestX = 13;
constexpr int kMugRestY = 33;

inline QRect mugHitRect(bool hasSideBackground) {
  return QRect(11 + deskOffsetX(hasSideBackground), 30, 10, 10);
}

inline QRect monitorHitRect(bool hasSideBackground, const QString& monitorId) {
  const int off = deskOffsetX(hasSideBackground);
  if (monitorId == QLatin1String("ultrawide")) {
    return QRect(35 + off, 18, 24, 17);
  }
  return QRect(37 + off, 16, 20, 20);
}

inline QRect chestHitRect(bool hasSideBackground) {
  return QRect(3 + deskOffsetX(hasSideBackground), 28, 13, 12);
}

struct SceneHitInput {
  bool hasSideBackground;
  bool hasMug;
  QString monitorId;
};

inline bool containsHalfOpen(const QRect& r, double gx, double gy) {
  return gx >= r.x() && gx < r.x() + r.width()
      && gy >= r.y() && gy < r.y() + r.height();
}

inline QString hitTestScene(double gx, double gy, const SceneHitInput& in) {
  if (in.hasMug && containsHalfOpen(mugHitRect(in.hasSideBackground), gx, gy)) {
    return QStringLiteral("mug");
  }
  if (containsHalfOpen(monitorHitRect(in.hasSideBackground, in.monitorId), gx, gy)) {
    return QStringLiteral("monitor");
  }
  if (containsHalfOpen(chestHitRect(in.hasSideBackground), gx, gy)) {
    return QStringLiteral("chest");
  }
  if (gy >= 44.0) {
    return QStringLiteral("mascot");
  }
  return QString();
}

} // namespace keytap
