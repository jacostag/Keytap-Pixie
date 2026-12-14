#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QUrl>
#include <QVersionNumber>

namespace keytap {

inline QString latestReleaseApiUrl() {
  return QStringLiteral("https://api.github.com/repos/jacostag/Keytap-Pixie/releases/latest");
}

inline QString latestReleaseWebUrl() {
  return QStringLiteral("https://github.com/jacostag/Keytap-Pixie/releases/latest");
}

inline QString normalizeVersion(const QString& raw) {
  QString s = raw.trimmed();
  if (s.startsWith(QLatin1Char('v')) || s.startsWith(QLatin1Char('V'))) {
    s.remove(0, 1);
  }
  return s;
}

inline int compareVersions(const QString& lhsRaw, const QString& rhsRaw) {
  const QString lhs = normalizeVersion(lhsRaw);
  const QString rhs = normalizeVersion(rhsRaw);

  const qsizetype lhsDash = lhs.indexOf(QLatin1Char('-'));
  const qsizetype rhsDash = rhs.indexOf(QLatin1Char('-'));
  const QString lhsCore = (lhsDash >= 0) ? lhs.left(lhsDash) : lhs;
  const QString rhsCore = (rhsDash >= 0) ? rhs.left(rhsDash) : rhs;
  const QString lhsPre = (lhsDash >= 0) ? lhs.mid(lhsDash + 1) : QString();
  const QString rhsPre = (rhsDash >= 0) ? rhs.mid(rhsDash + 1) : QString();

  const QVersionNumber vLhs = QVersionNumber::fromString(lhsCore).normalized();
  const QVersionNumber vRhs = QVersionNumber::fromString(rhsCore).normalized();
  const int cmp = QVersionNumber::compare(vLhs, vRhs);
  if (cmp != 0) {
    return cmp;
  }

  // Final release (no pre-release suffix) is newer than a pre-release of the same version
  if (lhsPre.isEmpty() != rhsPre.isEmpty()) {
    return lhsPre.isEmpty() ? 1 : -1;
  }
  return QString::compare(lhsPre, rhsPre, Qt::CaseInsensitive);
}

struct LatestReleaseInfo {
  bool valid = false;
  QString version;
  QString releaseUrl;
};

inline LatestReleaseInfo parseLatestReleaseJson(const QByteArray& payload) {
  LatestReleaseInfo info;
  const QJsonDocument doc = QJsonDocument::fromJson(payload);
  if (!doc.isObject()) {
    return info;
  }
  const QJsonObject obj = doc.object();
  const QString tag = normalizeVersion(obj.value(QStringLiteral("tag_name")).toString());
  if (tag.isEmpty()) {
    return info;
  }

  const QString rawUrl = obj.value(QStringLiteral("html_url")).toString().trimmed();
  const QUrl parsedUrl(rawUrl);
  const bool trustedUrl = parsedUrl.isValid()
      && parsedUrl.scheme() == QLatin1String("https")
      && parsedUrl.host().compare(QLatin1String("github.com"), Qt::CaseInsensitive) == 0;

  info.valid = true;
  info.version = tag;
  info.releaseUrl = trustedUrl ? parsedUrl.toString() : latestReleaseWebUrl();
  return info;
}

} // namespace keytap
