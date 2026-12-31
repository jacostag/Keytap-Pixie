import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  spacing: Kirigami.Units.largeSpacing

  QQC2.Label {
    text: i18n("Holiday clothes & accessories unlock automatically during their holiday month, or via keystrokes.")
    opacity: 0.75
    wrapMode: Text.WordWrap
    Layout.fillWidth: true
  }

  QQC2.Label { text: i18n("Holiday Outfits"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.holidayOutfitsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: hOutfitRow.implicitHeight + 20
        radius: 8
        color: modelData.equipped
          ? Qt.rgba(Kirigami.Theme.highlightColor.r, Kirigami.Theme.highlightColor.g, Kirigami.Theme.highlightColor.b, 0.16)
          : Kirigami.Theme.alternateBackgroundColor
        border.width: modelData.equipped ? 2 : 1
        border.color: modelData.equipped
          ? Kirigami.Theme.highlightColor
          : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.15)
        opacity: modelData.unlocked ? 1.0 : 0.60

        RowLayout {
          id: hOutfitRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 20
            height: 36
            radius: 4
            color: modelData.previewColor
            border.width: 2
            border.color: modelData.accentColor
          }
          ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            QQC2.Label { text: modelData.name; font.bold: true }
            QQC2.Label { text: modelData.description; opacity: 0.75; font.pointSize: 9; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            QQC2.Label {
              text: modelData.holidayActive ? i18n("In Season Now!") : modelData.unlockLabel
              font.pointSize: 8
              opacity: 0.8
            }
          }
          QQC2.Button {
            text: modelData.equipped ? i18n("Equipped") : (modelData.unlocked ? i18n("Equip") : i18n("Locked"))
            enabled: modelData.unlocked && !modelData.equipped
            onClicked: engine.selectOutfit(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Holiday Hats & Desk Props"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.holidayAccessoriesModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: hAccRow.implicitHeight + 20
        radius: 8
        color: modelData.equipped
          ? Qt.rgba(Kirigami.Theme.highlightColor.r, Kirigami.Theme.highlightColor.g, Kirigami.Theme.highlightColor.b, 0.16)
          : Kirigami.Theme.alternateBackgroundColor
        border.width: modelData.equipped ? 2 : 1
        border.color: modelData.equipped
          ? Kirigami.Theme.highlightColor
          : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.15)
        opacity: modelData.unlocked ? 1.0 : 0.60

        RowLayout {
          id: hAccRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 14
            height: 36
            radius: 4
            color: modelData.previewColor
          }
          ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            QQC2.Label { text: modelData.name; font.bold: true }
            QQC2.Label { text: modelData.description; opacity: 0.75; font.pointSize: 9; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            QQC2.Label {
              text: modelData.holidayActive ? i18n("In Season Now!") : modelData.unlockLabel
              font.pointSize: 8
              opacity: 0.8
            }
          }
          QQC2.Switch {
            checked: modelData.equipped
            enabled: modelData.unlocked
            onToggled: engine.toggleAccessory(modelData.id)
          }
        }
      }
    }
  }
}
