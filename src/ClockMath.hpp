#pragma once

#include <QString>
#include <QTime>

namespace keytap {

struct ClockHands {
  int hourDir;    // 0: 12, 1: 1:30, 2: 3, 3: 4:30, 4: 6, 5: 7:30, 6: 9, 7: 10:30
  int minuteDir;  // 0: :00, 1: :07.5, 2: :15, 3: :22.5, 4: :30, 5: :37.5, 6: :45, 7: :52.5
};

inline ClockHands approxClockHands(const QTime& t) {
  const int m = t.minute();
  const int h = t.hour() % 12;
  const int minuteDir = ((m * 4 + 15) / 30) % 8;
  const int hourDir = ((h * 60 + m + 45) / 90) % 8;
  return {hourDir, minuteDir};
}

inline int clockKey(const ClockHands& h) {
  return h.hourDir * 8 + h.minuteDir;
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
