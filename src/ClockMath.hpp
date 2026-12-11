#pragma once

#include <QString>
#include <QTime>

namespace keytap {

struct ClockHands {
  int hourQuad;    // 0: 12, 1: 3, 2: 6, 3: 9
  int minuteQuad;  // 0: :00, 1: :15, 2: :30, 3: :45
};

inline ClockHands approxClockHands(const QTime& t) {
  const int m = t.minute();
  const int h = t.hour() % 12;
  const int minuteQuad = ((m + 7) / 15) % 4;
  const int hourQuad = ((h * 60 + m + 90) / 180) % 4;
  return {hourQuad, minuteQuad};
}

inline int clockKey(const ClockHands& h) {
  return h.hourQuad * 4 + h.minuteQuad;
}

inline bool isAnalogWallClock(const QString& id) {
  return id == QLatin1String("classic_round")
      || id == QLatin1String("cuckoo_clock")
      || id == QLatin1String("neon_ring")
      || id == QLatin1String("cat_pendulum")
      || id == QLatin1String("ships_wheel_clock")
      || id == QLatin1String("synth_clock");
}

} // namespace keytap
