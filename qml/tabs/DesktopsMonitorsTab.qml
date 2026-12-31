import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  spacing: Kirigami.Units.largeSpacing

  RowLayout {
    Layout.fillWidth: true
    spacing: 8
    QQC2.Label { text: i18n("Desk Length:"); font.bold: true }
    Repeater {
      model: [
        { id: "short", label: i18n("Short Desk") },
        { id: "normal", label: i18n("Normal Desk") },
        { id: "long", label: i18n("Long Desk") }
      ]
      delegate: QQC2.Button {
        required property var modelData
        text: modelData.label
        checkable: true
        checked: engine.deskSize === modelData.id
        onClicked: engine.deskSize = modelData.id
      }
    }
  }

  QQC2.Label { text: i18n("Monitors"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.monitorsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: monRow.implicitHeight + 20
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
          id: monRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 24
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
              text: modelData.unlocked ? i18n("Unlocked") : i18n("Unlock: %1", modelData.unlockLabel)
              font.pointSize: 8
              opacity: 0.7
            }
          }
          QQC2.Button {
            text: modelData.equipped ? i18n("Equipped") : (modelData.unlocked ? i18n("Equip") : i18n("Locked"))
            enabled: modelData.unlocked && !modelData.equipped
            onClicked: engine.selectMonitor(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Screen Animation"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.screenAnimsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: scrRow.implicitHeight + 20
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
          id: scrRow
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
              text: modelData.unlocked ? i18n("Unlocked") : i18n("Unlock: %1", modelData.unlockLabel)
              font.pointSize: 8
              opacity: 0.7
            }
          }
          QQC2.Button {
            text: modelData.equipped ? i18n("Equipped") : (modelData.unlocked ? i18n("Equip") : i18n("Locked"))
            enabled: modelData.unlocked && !modelData.equipped
            onClicked: engine.selectScreenAnim(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Desktop Finishes"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.desktopsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: deskRow.implicitHeight + 20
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
          id: deskRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 24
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
              text: modelData.holidayActive
                ? i18n("Seasonal Active!")
                : (modelData.unlocked ? i18n("Unlocked") : i18n("Unlock: %1", modelData.unlockLabel))
              font.pointSize: 8
              opacity: 0.75
            }
          }
          QQC2.Button {
            text: modelData.equipped ? i18n("Equipped") : (modelData.unlocked ? i18n("Equip") : i18n("Locked"))
            enabled: modelData.unlocked && !modelData.equipped
            onClicked: engine.selectDesktop(modelData.id)
          }
        }
      }
    }
  }
}
