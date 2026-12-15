#include "GlobalShortcuts.hpp"
#include "GamificationEngine.hpp"

#include <KGlobalAccel>
#include <KLocalizedString>
#include <QAction>

GlobalShortcuts::GlobalShortcuts(GamificationEngine* engine, QObject* parent)
  : QObject(parent),
    m_engine(engine) {
  m_toggleWidgetAction = new QAction(i18n("Show / Hide Floating Widget"), this);
  m_toggleWidgetAction->setObjectName(QStringLiteral("toggle-floating-widget"));
  m_toggleWidgetAction->setProperty("componentDisplayName", QStringLiteral("Keytap"));

  m_togglePomodoroAction = new QAction(i18n("Start / Pause Pomodoro"), this);
  m_togglePomodoroAction->setObjectName(QStringLiteral("toggle-pomodoro"));
  m_togglePomodoroAction->setProperty("componentDisplayName", QStringLiteral("Keytap"));

  if (m_engine) {
    connect(m_toggleWidgetAction, &QAction::triggered, m_engine, &GamificationEngine::toggleOverlay);
    connect(m_togglePomodoroAction, &QAction::triggered, m_engine, &GamificationEngine::togglePomodoro);
    connect(m_engine, &GamificationEngine::shortcutsChanged, this, &GlobalShortcuts::applyFromEngine);
  }

  connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged,
          this, [this](QAction* action, const QKeySequence& seq) {
            if (m_syncing || !m_engine) return;
            m_syncing = true;
            if (action == m_toggleWidgetAction) {
              m_engine->setToggleWidgetShortcut(seq);
            } else if (action == m_togglePomodoroAction) {
              m_engine->setPomodoroShortcut(seq);
            }
            m_syncing = false;
          });

  applyFromEngine();
}

void GlobalShortcuts::applyFromEngine() {
  if (m_syncing || !m_engine) return;
  m_syncing = true;

  auto applyAction = [](QAction* action, const QKeySequence& seq, const auto& writeBack) {
    const QList<QKeySequence> list = seq.isEmpty() ? QList<QKeySequence>{} : QList<QKeySequence>{seq};
    if (!KGlobalAccel::self()->setShortcut(action, list, KGlobalAccel::NoAutoloading)) {
      const QList<QKeySequence> current = KGlobalAccel::self()->shortcut(action);
      writeBack(current.isEmpty() ? QKeySequence() : current.constFirst());
    }
  };

  applyAction(m_toggleWidgetAction, m_engine->toggleWidgetShortcut(), [this](const QKeySequence& actual) {
    m_engine->setToggleWidgetShortcut(actual);
  });
  applyAction(m_togglePomodoroAction, m_engine->pomodoroShortcut(), [this](const QKeySequence& actual) {
    m_engine->setPomodoroShortcut(actual);
  });

  m_syncing = false;
}
