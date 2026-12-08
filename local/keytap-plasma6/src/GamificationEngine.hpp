#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QTimer>

class GamificationEngine : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(quint64 totalKeystrokes READ totalKeystrokes NOTIFY statsChanged)
    Q_PROPERTY(quint64 todayKeystrokes READ todayKeystrokes NOTIFY statsChanged)
    Q_PROPERTY(double rollingKpm READ rollingKpm NOTIFY activityChanged)
    Q_PROPERTY(QString speedTier READ speedTier NOTIFY activityChanged)
    Q_PROPERTY(QString speedTierLabel READ speedTierLabel NOTIFY activityChanged)
    Q_PROPERTY(int speedTierRow READ speedTierRow NOTIFY activityChanged)
    Q_PROPERTY(double animationFps READ animationFps NOTIFY activityChanged)

    Q_PROPERTY(quint64 xp READ xp NOTIFY statsChanged)
    Q_PROPERTY(int level READ level NOTIFY statsChanged)
    Q_PROPERTY(QString rankTitle READ rankTitle NOTIFY statsChanged)
    Q_PROPERTY(int comboCount READ comboCount NOTIFY activityChanged)
    Q_PROPERTY(double comboMultiplier READ comboMultiplier NOTIFY activityChanged)
    Q_PROPERTY(int currentStreakDays READ currentStreakDays NOTIFY statsChanged)
    Q_PROPERTY(int dailyGoal READ dailyGoal WRITE setDailyGoal NOTIFY configChanged)

    Q_PROPERTY(bool overlayVisible READ overlayVisible WRITE setOverlayVisible NOTIFY overlayChanged)
    Q_PROPERTY(int widgetMarginRight READ widgetMarginRight NOTIFY overlayChanged)
    Q_PROPERTY(int widgetMarginBottom READ widgetMarginBottom NOTIFY overlayChanged)

public:
    // Live-synced thresholds from KeyTap Studio
    static constexpr double kSteadyKpm = 10.0;
    static constexpr double kFlowKpm = 150.0;
    static constexpr double kOverdriveKpm = 280.0;
    static constexpr int kComboDecayMs = 2600;
    static constexpr int kDefaultDailyGoal = 5000;

    explicit GamificationEngine(QObject* parent = nullptr);

    quint64 totalKeystrokes() const noexcept { return m_totalKeystrokes; }
    quint64 todayKeystrokes() const noexcept { return m_todayKeystrokes; }
    double rollingKpm() const noexcept { return m_rollingKpm; }
    QString speedTier() const;
    QString speedTierLabel() const;
    int speedTierRow() const noexcept;
    double animationFps() const noexcept;

    quint64 xp() const noexcept { return m_xp; }
    int level() const noexcept;
    QString rankTitle() const;
    int comboCount() const noexcept { return m_comboCount; }
    double comboMultiplier() const noexcept;
    int currentStreakDays() const noexcept { return m_currentStreakDays; }
    int dailyGoal() const noexcept { return m_dailyGoal; }
    void setDailyGoal(int goal);

    bool overlayVisible() const noexcept { return m_overlayVisible; }
    void setOverlayVisible(bool visible);
    int widgetMarginRight() const noexcept { return m_marginRight; }
    int widgetMarginBottom() const noexcept { return m_marginBottom; }

    Q_INVOKABLE void setWidgetMargins(int rightPx, int bottomPx);
    Q_INVOKABLE void saveWidgetPosition();
    Q_INVOKABLE void requestShowCompanion() { Q_EMIT companionRequested(); }

public Q_SLOTS:
    void onKeyPulseBatch(quint32 deltaCount, double rollingKpm);

Q_SIGNALS:
    void statsChanged();
    void activityChanged();
    void configChanged();
    void overlayChanged();
    void companionRequested();

private:
    void loadFromKConfig();
    void persistStats();

    quint64 m_totalKeystrokes = 0;
    quint64 m_todayKeystrokes = 0;
    quint64 m_xp = 0;
    double m_rollingKpm = 0.0;
    int m_comboCount = 0;
    int m_currentStreakDays = 0;
    int m_dailyGoal = kDefaultDailyGoal;

    bool m_overlayVisible = true;
    int m_marginRight = 28;
    int m_marginBottom = 56;
    QTimer m_comboDecayTimer;
};
