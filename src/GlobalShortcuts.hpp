#pragma once

#include <QObject>

class GamificationEngine;
class QAction;

class GlobalShortcuts : public QObject {
  Q_OBJECT

public:
  explicit GlobalShortcuts(GamificationEngine* engine, QObject* parent = nullptr);

private:
  void applyFromEngine();

  GamificationEngine* m_engine = nullptr;
  QAction* m_toggleWidgetAction = nullptr;
  QAction* m_togglePomodoroAction = nullptr;
  bool m_syncing = false;
};
