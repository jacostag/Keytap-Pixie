import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  spacing: Kirigami.Units.mediumSpacing

  QQC2.Label {
    text: i18n("Unlocked %1 / %2 Feats · Completed Pomodoros: %3",
      engine.unlockedAchievementsCount, engine.achievementsModel.length, engine.pomodoroCompleted)
    font.bold: true
  }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.achievementsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: achRow.implicitHeight + 20
        radius: 8
        color: modelData.unlocked
          ? Qt.rgba(Kirigami.Theme.highlightColor.r, Kirigami.Theme.highlightColor.g, Kirigami.Theme.highlightColor.b, 0.14)
          : Kirigami.Theme.alternateBackgroundColor
        border.width: modelData.unlocked ? 2 : 1
        border.color: modelData.unlocked
          ? modelData.badgeColor
          : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.15)
        opacity: modelData.unlocked ? 1.0 : 0.60

        RowLayout {
          id: achRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 28
            height: 28
            radius: 14
            color: modelData.unlocked ? modelData.badgeColor : Kirigami.Theme.disabledTextColor
            QQC2.Label {
              anchors.centerIn: parent
              text: modelData.unlocked ? "★" : "○"
              color: "#FFFFFF"
              font.bold: true
            }
          }
          ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            QQC2.Label { text: modelData.title; font.bold: true }
            QQC2.Label { text: modelData.description; opacity: 0.75; font.pointSize: 9; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            QQC2.Label {
              text: modelData.unlocked ? i18n("Unlocked!") : modelData.requirement
              font.pointSize: 8
              opacity: 0.8
            }
          }
        }
      }
    }
  }
}
