#pragma once

#include <QImage>
#include <QQuickImageProvider>

class GamificationEngine;

class SpriteSheetProvider : public QQuickImageProvider {
public:
  explicit SpriteSheetProvider(GamificationEngine* engine);

  QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

private:
  GamificationEngine* m_engine = nullptr;
};
