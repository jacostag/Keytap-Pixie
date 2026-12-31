// SPDX-License-Identifier: GPL-3.0-or-later
#include "GamificationEngine.hpp"
#include "SpriteSheetProvider.hpp"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSize>
#include <QTemporaryDir>

int main(int argc, char* argv[]) {
  Q_INIT_RESOURCE(icons);

  QTemporaryDir tempDir;
  if (!tempDir.isValid()) {
    qCritical("Failed to create temporary directory for smoke test");
    return 4;
  }
  qputenv("XDG_CONFIG_HOME", (tempDir.path() + QStringLiteral("/cfg")).toUtf8());
  qputenv("XDG_DATA_HOME", (tempDir.path() + QStringLiteral("/data")).toUtf8());

  if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
  }
  if (!qEnvironmentVariableIsSet("QT_QUICK_BACKEND")
      && !qEnvironmentVariableIsSet("QSG_RHI_BACKEND")) {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
  }

  QApplication app(argc, argv);
  KLocalizedString::setApplicationDomain(QByteArrayLiteral("keytap"));
  app.setApplicationName(QStringLiteral("keytap"));
#ifdef KEYTAP_VERSION
  app.setApplicationVersion(QStringLiteral(KEYTAP_VERSION));
#endif

  const QStringList bundledIcons = {
    QStringLiteral(":/icons/org.kde.keytap.svg"),
    QStringLiteral(":/icons/tray-enabled-dark.svg"),
    QStringLiteral(":/icons/tray-disabled-dark.svg"),
    QStringLiteral(":/icons/tray-enabled-light.svg"),
    QStringLiteral(":/icons/tray-disabled-light.svg"),
  };
  for (const QString& iconPath : bundledIcons) {
    if (!QFile::exists(iconPath) || QIcon(iconPath).pixmap(32, 32).isNull()) {
      qCritical("Missing or unreadable bundled icon resource: %s", qPrintable(iconPath));
      return 3;
    }
  }

  GamificationEngine engine;

  QQmlApplicationEngine qmlEngine;
  auto* spriteProvider = new SpriteSheetProvider(&engine);
  qmlEngine.addImageProvider(QStringLiteral("keytap"), spriteProvider);
  KLocalization::setupLocalizedContext(&qmlEngine);
  qmlEngine.setInitialProperties({{QStringLiteral("engine"), QVariant::fromValue(&engine)}});

  qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("MainCompanion"));
  if (qmlEngine.rootObjects().isEmpty()) {
    return 1;
  }

  qmlEngine.loadFromModule(QStringLiteral("org.kde.keytap"), QStringLiteral("FloatingOverlay"));
  if (qmlEngine.rootObjects().size() < 2) {
    return 1;
  }

  QSize sz;
  const QImage sheet = spriteProvider->requestImage(QStringLiteral("sheet"), &sz, QSize());
  const QImage row0 = spriteProvider->requestImage(QStringLiteral("row/0?1"), &sz, QSize());
  const QImage mascot = spriteProvider->requestImage(QStringLiteral("mascot"), &sz, QSize());
  const QImage mascotRow = spriteProvider->requestImage(QStringLiteral("mascot/3?1"), &sz, QSize());
  if (sheet.isNull() || row0.isNull() || mascot.isNull() || mascotRow.isNull()) {
    return 2;
  }

  return 0;
}
