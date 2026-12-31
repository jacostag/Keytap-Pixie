// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "GamificationEngine.hpp"

#include <KSharedConfig>
#include <kconfig_version.h>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QJsonObject>
#include <QMap>
#include <QStandardPaths>
#include <QString>

namespace keytap::detail {

inline void syncConfig(const KSharedConfig::Ptr& cfg) {
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
  cfg->syncNow();
#else
  cfg->sync();
#endif
}

struct RankEntry {
  int level;
  quint64 minXp;
  const char* title;
};

inline constexpr RankEntry kRanks[] = {
  {1, 0, "Desk Intern"},
  {2, 250, "Junior Clerk"},
  {3, 900, "Keyboard Regular"},
  {4, 2400, "Flow Specialist"},
  {5, 5500, "Systems Crafter"},
  {6, 11000, "Senior Typist"},
  {7, 20000, "Principal Engineer"},
  {8, 35000, "Kernel Architect"},
};

inline QString formatUnlockRequirement(quint64 minKeys, const char* holidayLabel) {
  if (minKeys == 0) {
    return QStringLiteral("Starter");
  }
  const QString keysText = QStringLiteral("%1 keys").arg(minKeys);
  if (holidayLabel && holidayLabel[0] != '\0') {
    return QStringLiteral("%1 or %2").arg(QString::fromUtf8(holidayLabel), keysText);
  }
  return keysText;
}

inline QString currentHourKey(const QDateTime& dt) { return dt.toString(QStringLiteral("yyyy-MM-dd'T'HH")); }
inline QString currentDayKey(const QDate& d) { return d.toString(Qt::ISODate); }
inline QString currentWeekKey(const QDate& d) {
  int isoYear = d.year();
  const int week = d.weekNumber(&isoYear);
  return QStringLiteral("%1-W%2").arg(isoYear).arg(week, 2, 10, QLatin1Char('0'));
}
inline QString currentMonthKey(const QDate& d) { return d.toString(QStringLiteral("yyyy-MM")); }
inline QString currentYearKey(const QDate& d) { return QString::number(d.year()); }

inline QString historyFilePath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/stats_history.json");
}

inline QString presetsFilePath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/saved_presets.json");
}

inline QString autostartFilePath() {
  const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
  return cfgDir + QStringLiteral("/autostart/org.kde.keytap.desktop");
}

inline QJsonObject mapToJson(const QMap<QString, PeriodBucket>& map) {
  QJsonObject obj;
  for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
    QJsonObject entry;
    entry.insert(QStringLiteral("keys"), static_cast<qint64>(it.value().keys));
    entry.insert(QStringLiteral("xp"), static_cast<qint64>(it.value().xp));
    obj.insert(it.key(), entry);
  }
  return obj;
}

inline void jsonToMap(const QJsonObject& obj, QMap<QString, PeriodBucket>& map) {
  map.clear();
  for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
    const QJsonObject entry = it.value().toObject();
    PeriodBucket b;
    b.keys = static_cast<quint64>(qMax<qint64>(0, entry.value(QStringLiteral("keys")).toInteger()));
    b.xp = static_cast<quint64>(qMax<qint64>(0, entry.value(QStringLiteral("xp")).toInteger()));
    map.insert(it.key(), b);
  }
}

inline void pruneMap(QMap<QString, PeriodBucket>& map, int maxEntries) {
  while (map.size() > maxEntries) {
    map.erase(map.begin());
  }
}

} // namespace keytap::detail
