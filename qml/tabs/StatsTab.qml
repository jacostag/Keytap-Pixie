import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  id: statsTab
  property int selectedPeriod: 1
  property string exportStatus: ""
  spacing: Kirigami.Units.largeSpacing

  // Summary Cards Row
  GridLayout {
    Layout.fillWidth: true
    columns: 5
    columnSpacing: Kirigami.Units.smallSpacing

    Repeater {
      model: [
        { title: i18n("This Hour"), keys: engine.thisHourKeystrokes, xp: engine.thisHourXp },
        { title: i18n("Today"), keys: engine.todayKeystrokes, xp: engine.todayXp },
        { title: i18n("This Week"), keys: engine.thisWeekKeystrokes, xp: engine.thisWeekXp },
        { title: i18n("This Month"), keys: engine.thisMonthKeystrokes, xp: engine.thisMonthXp },
        { title: i18n("This Year"), keys: engine.thisYearKeystrokes, xp: engine.thisYearXp }
      ]
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: summaryCol.implicitHeight + 16
        radius: 8
        color: Kirigami.Theme.alternateBackgroundColor
        border.width: 1
        border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.14)

        ColumnLayout {
          id: summaryCol
          anchors.fill: parent
          anchors.margins: 8
          spacing: 2

          QQC2.Label { text: modelData.title; opacity: 0.7; font.pointSize: 8 }
          QQC2.Label {
            text: modelData.keys.toLocaleString(Qt.locale(), 'f', 0)
            font.family: "JetBrains Mono"
            font.pointSize: 13
            font.bold: true
          }
          QQC2.Label {
            text: i18n("%1 XP", modelData.xp.toLocaleString(Qt.locale(), 'f', 0))
            font.family: "JetBrains Mono"
            font.pointSize: 8
            color: Kirigami.Theme.highlightColor
          }
        }
      }
    }
  }

  // Records + Period Switcher
  RowLayout {
    Layout.fillWidth: true
    spacing: Kirigami.Units.smallSpacing

    QQC2.Button {
      text: i18n("Hourly")
      checkable: true
      checked: statsTab.selectedPeriod === 0
      onClicked: statsTab.selectedPeriod = 0
    }
    QQC2.Button {
      text: i18n("Daily")
      checkable: true
      checked: statsTab.selectedPeriod === 1
      onClicked: statsTab.selectedPeriod = 1
    }
    QQC2.Button {
      text: i18n("Weekly")
      checkable: true
      checked: statsTab.selectedPeriod === 2
      onClicked: statsTab.selectedPeriod = 2
    }
    QQC2.Button {
      text: i18n("Monthly")
      checkable: true
      checked: statsTab.selectedPeriod === 3
      onClicked: statsTab.selectedPeriod = 3
    }
    QQC2.Button {
      text: i18n("Yearly")
      checkable: true
      checked: statsTab.selectedPeriod === 4
      onClicked: statsTab.selectedPeriod = 4
    }

    Item { Layout.fillWidth: true }

    QQC2.Label {
      text: i18n("Peak: %1 KPM · Best Combo: %2 · Streak: %3d",
        Math.round(engine.peakKpm), engine.bestCombo, engine.currentStreakDays)
      font.family: "JetBrains Mono"
      font.pointSize: 9
      opacity: 0.75
    }
  }

  // Breakdown Bars
  ColumnLayout {
    Layout.fillWidth: true
    spacing: 6

    Repeater {
      model: statsTab.selectedPeriod === 0 ? engine.hourlyStatsModel
        : (statsTab.selectedPeriod === 1 ? engine.dailyStatsModel
        : (statsTab.selectedPeriod === 2 ? engine.weeklyStatsModel
        : (statsTab.selectedPeriod === 3 ? engine.monthlyStatsModel
        : engine.yearlyStatsModel)))

      delegate: RowLayout {
        required property var modelData
        Layout.fillWidth: true
        spacing: 10

        QQC2.Label {
          Layout.preferredWidth: 78
          text: modelData.label
          font.family: "JetBrains Mono"
          font.pointSize: 9
          opacity: 0.8
        }

        Rectangle {
          Layout.fillWidth: true
          height: 16
          radius: 4
          color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.08)

          Rectangle {
            width: Math.max(modelData.keys > 0 ? 4 : 0, parent.width * modelData.ratio)
            height: parent.height
            radius: 4
            color: Kirigami.Theme.highlightColor
          }
        }

        QQC2.Label {
          Layout.preferredWidth: 82
          horizontalAlignment: Text.AlignRight
          text: modelData.keys.toLocaleString(Qt.locale(), 'f', 0) + " keys"
          font.family: "JetBrains Mono"
          font.pointSize: 9
        }

        QQC2.Label {
          Layout.preferredWidth: 74
          horizontalAlignment: Text.AlignRight
          text: modelData.xp.toLocaleString(Qt.locale(), 'f', 0) + " XP"
          font.family: "JetBrains Mono"
          font.pointSize: 9
          color: Kirigami.Theme.highlightColor
        }
      }
    }
  }

  Kirigami.Separator { Layout.fillWidth: true }

  // 20-Week GitHub-Style Activity Heatmap + Export Controls
  RowLayout {
    Layout.fillWidth: true
    QQC2.Label { text: i18n("Activity Heatmap (Last 20 Weeks)"); font.bold: true }
    Item { Layout.fillWidth: true }
    QQC2.Button {
      text: i18n("Export CSV")
      icon.name: "document-export"
      onClicked: {
        var p = engine.exportStatsCsv()
        statsTab.exportStatus = p !== "" ? i18n("Saved to %1", p) : i18n("Export failed")
      }
    }
    QQC2.Button {
      text: i18n("Export JSON")
      icon.name: "document-export"
      onClicked: {
        var p = engine.exportStatsJson()
        statsTab.exportStatus = p !== "" ? i18n("Saved to %1", p) : i18n("Export failed")
      }
    }
  }

  QQC2.Label {
    visible: statsTab.exportStatus !== ""
    text: statsTab.exportStatus
    font.pointSize: 8
    color: Kirigami.Theme.positiveTextColor
  }

  GridLayout {
    columns: 20
    columnSpacing: 3
    rowSpacing: 3

    Repeater {
      model: engine.heatmapModel
      delegate: Rectangle {
        required property var modelData
        width: 14
        height: 14
        radius: 3
        color: modelData.level === 0
          ? Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.08)
          : (modelData.level === 1 ? "#15803D"
          : (modelData.level === 2 ? "#16A34A"
          : (modelData.level === 3 ? "#22C55E" : "#4ADE80")))
        QQC2.ToolTip.visible: hoverHandler.hovered
        QQC2.ToolTip.text: modelData.date + ": " + modelData.keys + " keys"
        HoverHandler { id: hoverHandler }
      }
    }
  }
}
