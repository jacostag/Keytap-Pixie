#pragma once

#include <QRect>
#include <QString>
#include <QStringList>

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
  if (monitorId == QLatin1String("crt")) {
    return QRect(37 + off, 16, 20, 20);
  }
  return QRect(38 + off, 17, 17, 18);
}

inline bool isWeatherWindowBackground(const QString& backgroundId) {
  return backgroundId == QLatin1String("live_window")
      || backgroundId == QLatin1String("city_window")
      || backgroundId == QLatin1String("day_window");
}

inline bool isCatMascot(const QString& mascotId) {
  return mascotId == QLatin1String("floor_cat")
      || mascotId == QLatin1String("calico_cat")
      || mascotId == QLatin1String("orange_cat")
      || mascotId == QLatin1String("neon_cat");
}

inline bool isDesktopMascot(const QString& mascotId) {
  return isCatMascot(mascotId) || mascotId == QLatin1String("fish_bowl");
}

inline bool mascotCanRoam(const QString& mascotId) {
  return !mascotId.isEmpty()
      && mascotId != QLatin1String("none")
      && mascotId != QLatin1String("fish_bowl");
}

inline QRect desktopMascotHitRect(bool hasSideBackground, const QString& mascotId) {
  const int off = deskOffsetX(hasSideBackground);
  if (isCatMascot(mascotId)) {
    return QRect(43 + off, 27, 19, 15);
  }
  if (mascotId == QLatin1String("fish_bowl")) {
    return QRect(46 + off, 29, 12, 13);
  }
  return QRect();
}

inline QRect wallClockHitRect(const QString& wallClockId) {
  if (wallClockId.isEmpty() || wallClockId == QLatin1String("none")) {
    return QRect();
  }
  if (wallClockId == QLatin1String("classic_round")
      || wallClockId == QLatin1String("neon_ring")
      || wallClockId == QLatin1String("synth_clock")) {
    return QRect(26, 5, 11, 11);
  }
  if (wallClockId == QLatin1String("digital_led")) {
    return QRect(24, 7, 15, 7);
  }
  if (wallClockId == QLatin1String("cuckoo_clock")) {
    return QRect(25, 2, 13, 20);
  }
  if (wallClockId == QLatin1String("cat_pendulum")) {
    return QRect(26, 2, 11, 20);
  }
  if (wallClockId == QLatin1String("ships_wheel_clock")) {
    return QRect(24, 3, 15, 15);
  }
  if (wallClockId == QLatin1String("orbital_clock")) {
    return QRect(24, 6, 15, 8);
  }
  return QRect(25, 5, 13, 12);
}

inline QRect sideBackgroundHitRect(const QString& backgroundId) {
  if (backgroundId.isEmpty() || backgroundId == QLatin1String("none")) {
    return QRect();
  }
  if (backgroundId == QLatin1String("live_window")
      || backgroundId == QLatin1String("city_window")
      || backgroundId == QLatin1String("day_window")
      || backgroundId == QLatin1String("rainy_mountain")) {
    return QRect(1, 6, 22, 34);
  }
  if (backgroundId == QLatin1String("bookshelf")) {
    return QRect(2, 6, 20, 52);
  }
  if (backgroundId == QLatin1String("string_lights")) {
    return QRect(2, 5, 20, 38);
  }
  if (backgroundId == QLatin1String("neon_studio")) {
    return QRect(2, 6, 20, 50);
  }
  if (backgroundId == QLatin1String("aquarium")) {
    return QRect(2, 12, 20, 46);
  }
  if (backgroundId == QLatin1String("fireplace")) {
    return QRect(1, 9, 22, 49);
  }
  if (backgroundId == QLatin1String("arcade_cabinet")) {
    return QRect(3, 8, 18, 50);
  }
  if (backgroundId == QLatin1String("plant_wall")) {
    return QRect(2, 5, 20, 50);
  }
  if (backgroundId == QLatin1String("vinyl_corner")) {
    return QRect(2, 8, 20, 50);
  }
  if (backgroundId == QLatin1String("hero_rooftop")
      || backgroundId == QLatin1String("castle_tower")
      || backgroundId == QLatin1String("haunted_graveyard")) {
    return QRect(2, 6, 20, 34);
  }
  if (backgroundId == QLatin1String("ship_porthole")) {
    return QRect(2, 10, 20, 20);
  }
  if (backgroundId == QLatin1String("mars_porthole")) {
    return QRect(2, 9, 20, 22);
  }
  if (backgroundId == QLatin1String("printer_workbench")) {
    return QRect(1, 7, 22, 51);
  }
  return QRect(2, 6, 20, 34);
}

inline QRect accessorySparkleRect(const QString& accessoryId, bool hasSideBackground) {
  const int off = deskOffsetX(hasSideBackground);
  if (accessoryId == QLatin1String("stpatricks_set"))    return QRect(51 + off, 28, 7, 12);
  if (accessoryId == QLatin1String("easter_set"))        return QRect(6 + off, 31, 9, 9);
  if (accessoryId == QLatin1String("summer_set"))        return QRect(16 + off, 27, 5, 13);
  if (accessoryId == QLatin1String("valentine_set"))     return QRect(47 + off, 28, 5, 12);
  if (accessoryId == QLatin1String("witch_set"))         return QRect(51 + off, 31, 8, 9);
  if (accessoryId == QLatin1String("retro_boombox"))     return QRect(5 + off, 30, 13, 10);
  if (accessoryId == QLatin1String("holo_planet"))       return QRect(6 + off, 28, 10, 12);
  if (accessoryId == QLatin1String("treasure_chest"))    return QRect(6 + off, 30, 10, 10);
  if (accessoryId == QLatin1String("bubbling_cauldron")) return QRect(6 + off, 28, 9, 12);
  if (accessoryId == QLatin1String("crystal_ball"))      return QRect(7 + off, 30, 7, 10);
  if (accessoryId == QLatin1String("hero_beacon"))       return QRect(8 + off, 29, 6, 11);
  if (accessoryId == QLatin1String("mini_globe"))        return QRect(45 + off, 29, 8, 11);
  if (accessoryId == QLatin1String("desk_printer"))      return QRect(54 + off, 31, 8, 11);
  if (accessoryId == QLatin1String("pomodoro_clock"))    return QRect(52 + off, 34, 7, 6);
  if (accessoryId == QLatin1String("rubber_duck"))       return QRect(21 + off, 32, 8, 8);
  if (accessoryId == QLatin1String("headphones_stand"))  return QRect(10 + off, 29, 8, 11);
  if (accessoryId == QLatin1String("snack_bowl"))        return QRect(9 + off, 33, 7, 7);
  if (accessoryId == QLatin1String("studio_mic"))        return QRect(15 + off, 23, 7, 6);
  if (accessoryId == QLatin1String("smartphone"))        return QRect(19 + off, 33, 5, 7);
  if (accessoryId == QLatin1String("succulent"))         return QRect(5 + off, 29, 7, 11);
  if (accessoryId == QLatin1String("dual_monitor"))      return QRect(52 + off, 13, 10, 27);
  if (accessoryId == QLatin1String("santa_set"))         return QRect(3 + off, 19, 12, 21);
  if (accessoryId == QLatin1String("desk_lamp"))         return QRect(11 + off, 17, 8, 6);
  return QRect();
}

// Allow two overlapping desk accessories only when the smaller one covers < half of the larger one's area.
inline bool accessoriesConflict(const QString& a, const QString& b) {
  if (a == b) return false;
  const QRect ra = accessorySparkleRect(a, false);
  const QRect rb = accessorySparkleRect(b, false);
  const QRect overlap = ra.intersected(rb);
  if (overlap.isEmpty()) return false;
  const int areaA = ra.width() * ra.height();
  const int areaB = rb.width() * rb.height();
  const int bigArea = qMax(areaA, areaB);
  const int overlapArea = overlap.width() * overlap.height();
  return !(areaA != areaB && overlapArea * 2 < bigArea);
}

struct SceneHitInput {
  bool hasSideBackground = false;
  bool hasMug = false;
  QString monitorId;
  QStringList equippedAccessories;
  QString wallClockId;
  QString backgroundId;
  bool hasMascot = true;
  QString mascotId;
  bool mascotRoaming = false;
};

struct SceneHitResult {
  QString zone;
  QRect rect;
};

inline bool containsHalfOpen(const QRect& r, double gx, double gy) {
  return r.isValid()
      && gx >= r.x() && gx < r.x() + r.width()
      && gy >= r.y() && gy < r.y() + r.height();
}

inline bool hitTestAccessory(const QString& accessoryId, bool hasSideBackground, double gx, double gy) {
  const int off = deskOffsetX(hasSideBackground);
  if (accessoryId == QLatin1String("studio_mic")) {
    return containsHalfOpen(QRect(3 + off, 23, 4, 17), gx, gy)
        || containsHalfOpen(QRect(4 + off, 23, 18, 6), gx, gy);
  }
  if (accessoryId == QLatin1String("desk_lamp")) {
    return containsHalfOpen(QRect(3 + off, 17, 7, 23), gx, gy)
        || containsHalfOpen(QRect(6 + off, 17, 13, 6), gx, gy);
  }
  return containsHalfOpen(accessorySparkleRect(accessoryId, hasSideBackground), gx, gy);
}

inline QRect scenePropRect(const QString& zone, const SceneHitInput& in) {
  if (zone == QLatin1String("mug")) {
    return mugHitRect(in.hasSideBackground);
  }
  if (zone == QLatin1String("monitor")) {
    return monitorHitRect(in.hasSideBackground, in.monitorId);
  }
  if (zone == QLatin1String("wall_clock")) {
    return wallClockHitRect(in.wallClockId);
  }
  if (zone == QLatin1String("background")) {
    return sideBackgroundHitRect(in.backgroundId);
  }
  return accessorySparkleRect(zone, in.hasSideBackground);
}

inline SceneHitResult hitTestSceneDetailed(double gx, double gy, const SceneHitInput& in) {
  // 0. Stationary desktop mascot (cats & fishbowl sit on top of the desk in foreground)
  if (in.hasMascot && isDesktopMascot(in.mascotId) && (!in.mascotRoaming || !mascotCanRoam(in.mascotId))) {
    const QRect deskMascot = desktopMascotHitRect(in.hasSideBackground, in.mascotId);
    if (containsHalfOpen(deskMascot, gx, gy)) {
      return {QStringLiteral("mascot"), deskMascot};
    }
  }

  // 1. Coffee Mug (highest priority — behavior preserved unchanged)
  if (in.hasMug) {
    const QRect mug = mugHitRect(in.hasSideBackground);
    if (containsHalfOpen(mug, gx, gy)) {
      return {QStringLiteral("mug"), mug};
    }
  }

  // 2. Foreground holiday & everyday accessories (reverse paint order: topmost wins)
  static const char* const kForegroundAccessories[] = {
    "stpatricks_set",
    "easter_set",
    "summer_set",
    "valentine_set",
    "witch_set",
    "retro_boombox",
    "holo_planet",
    "treasure_chest",
    "bubbling_cauldron",
    "crystal_ball",
    "hero_beacon",
    "mini_globe",
    "desk_printer",
    "pomodoro_clock",
    "rubber_duck",
    "headphones_stand",
    "snack_bowl",
    "studio_mic",
    "smartphone",
    "succulent",
  };
  for (const char* idRaw : kForegroundAccessories) {
    const QString id = QString::fromLatin1(idRaw);
    if (in.equippedAccessories.contains(id) && hitTestAccessory(id, in.hasSideBackground, gx, gy)) {
      return {id, accessorySparkleRect(id, in.hasSideBackground)};
    }
  }

  // 3. Main Computer Monitor
  const QRect mon = monitorHitRect(in.hasSideBackground, in.monitorId);
  if (containsHalfOpen(mon, gx, gy)) {
    return {QStringLiteral("monitor"), mon};
  }

  // 4. Secondary Vertical Monitor (painted behind main monitor)
  const QString dualId = QStringLiteral("dual_monitor");
  if (in.equippedAccessories.contains(dualId) && hitTestAccessory(dualId, in.hasSideBackground, gx, gy)) {
    return {dualId, accessorySparkleRect(dualId, in.hasSideBackground)};
  }

  // 5. Back-left desk accessories (reverse paint order)
  static const char* const kBackAccessories[] = {
    "santa_set",
    "desk_lamp",
  };
  for (const char* idRaw : kBackAccessories) {
    const QString id = QString::fromLatin1(idRaw);
    if (in.equippedAccessories.contains(id) && hitTestAccessory(id, in.hasSideBackground, gx, gy)) {
      return {id, accessorySparkleRect(id, in.hasSideBackground)};
    }
  }

  // 6. Wall Clock
  const QRect clock = wallClockHitRect(in.wallClockId);
  if (containsHalfOpen(clock, gx, gy)) {
    return {QStringLiteral("wall_clock"), clock};
  }

  // 7. Side Room Background (only when equipped)
  if (in.hasSideBackground) {
    const QRect bg = sideBackgroundHitRect(in.backgroundId);
    if (containsHalfOpen(bg, gx, gy)) {
      return {QStringLiteral("background"), bg};
    }
  }

  // 8. Floor Mascot (stationary floor mascots, or roaming floor mascot fallback)
  if (in.hasMascot && !isDesktopMascot(in.mascotId) && gy >= 44.0) {
    return {QStringLiteral("mascot"), QRect()};
  }

  return {QString(), QRect()};
}

inline QString hitTestScene(double gx, double gy, const SceneHitInput& in) {
  return hitTestSceneDetailed(gx, gy, in).zone;
}

} // namespace keytap
