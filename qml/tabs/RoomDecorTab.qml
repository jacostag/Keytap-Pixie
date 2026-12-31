import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  spacing: Kirigami.Units.mediumSpacing

  RowLayout {
    Layout.fillWidth: true
    spacing: 8
    QQC2.Label { text: i18n("Window Weather:"); font.bold: true }
    Repeater {
      model: [
        { id: "auto", label: i18n("Auto") },
        { id: "clear", label: i18n("Clear") },
        { id: "rain", label: i18n("Rain") },
        { id: "snow", label: i18n("Snow") }
      ]
      delegate: QQC2.Button {
        required property var modelData
        text: modelData.label
        checkable: true
        checked: engine.windowWeather === modelData.id
        onClicked: engine.windowWeather = modelData.id
      }
    }
  }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.backgroundsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: bgRow.implicitHeight + 20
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
          id: bgRow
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
            onClicked: engine.selectBackground(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Wall Clocks (Beside Window / Bookshelf)"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.wallClocksModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: wcRow.implicitHeight + 20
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
          id: wcRow
          anchors.fill: parent
          anchors.margins: 10
          spacing: 10

          Rectangle {
            width: 24
            height: 24
            radius: 12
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
            onClicked: engine.selectWallClock(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Room Walls"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.wallsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: wallRow.implicitHeight + 20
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
          id: wallRow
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
            onClicked: engine.selectWall(modelData.id)
          }
        }
      }
    }
  }

  QQC2.Label { text: i18n("Room Floors"); font.bold: true }

  GridLayout {
    Layout.fillWidth: true
    columns: 2
    columnSpacing: Kirigami.Units.mediumSpacing
    rowSpacing: Kirigami.Units.mediumSpacing

    Repeater {
      model: engine.floorsModel
      delegate: Rectangle {
        required property var modelData
        Layout.fillWidth: true
        implicitHeight: floorRow.implicitHeight + 20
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
          id: floorRow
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
            onClicked: engine.selectFloor(modelData.id)
          }
        }
      }
    }
  }
}
