import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

ColumnLayout {
  required property GamificationEngine engine

  spacing: Kirigami.Units.largeSpacing

  // My Saved Presets
  QQC2.Label { text: i18n("My Saved Presets"); font.bold: true; font.pointSize: 11 }

  RowLayout {
    Layout.fillWidth: true
    spacing: 8

    QQC2.TextField {
      id: presetNameField
      Layout.fillWidth: true
      placeholderText: i18n("Name your current setup (e.g. Cozy Night, Matrix Desk)...")
      onAccepted: {
        engine.saveCurrentPreset(text)
        text = ""
      }
    }
    QQC2.Button {
      text: i18n("Save Current Look")
      icon.name: "document-save"
      onClicked: {
        engine.saveCurrentPreset(presetNameField.text)
        presetNameField.text = ""
      }
    }
  }

  QQC2.Label {
    visible: engine.savedPresetsModel.length === 0
    text: i18n("No saved presets yet. Customize your desk and click \"Save Current Look\" to save it here.")
    opacity: 0.65
    font.pointSize: 9
  }

  Repeater {
    model: engine.savedPresetsModel
    delegate: Rectangle {
      required property var modelData
      Layout.fillWidth: true
      implicitHeight: presetRow.implicitHeight + 20
      radius: 8
      color: Kirigami.Theme.alternateBackgroundColor
      border.width: 1
      border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.16)

      RowLayout {
        id: presetRow
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        ColumnLayout {
          Layout.fillWidth: true
          spacing: 2
          QQC2.Label { text: modelData.name; font.bold: true }
          QQC2.Label { text: modelData.summary; opacity: 0.7; font.pointSize: 8; font.family: "JetBrains Mono" }
        }
        QQC2.Button {
          text: i18n("Load")
          icon.name: "document-open"
          onClicked: engine.loadPreset(modelData.id)
        }
        QQC2.Button {
          text: i18n("Delete")
          icon.name: "edit-delete"
          onClicked: engine.deletePreset(modelData.id)
        }
      }
    }
  }

  Kirigami.Separator { Layout.fillWidth: true }

  QQC2.Label { text: i18n("Special Theme Packs"); font.bold: true; font.pointSize: 11 }
  QQC2.Label {
    text: i18n("Equip a full themed bundle (character, outfit, desktop, mascot, accessory, background & monitor animation) in one click, or mix & match pieces in the other tabs.")
    opacity: 0.75
    wrapMode: Text.WordWrap
    Layout.fillWidth: true
  }

  Repeater {
    model: engine.packsModel
    delegate: Rectangle {
      required property var modelData
      Layout.fillWidth: true
      implicitHeight: packRow.implicitHeight + 24
      radius: 10
      color: modelData.equipped
        ? Qt.rgba(Kirigami.Theme.highlightColor.r, Kirigami.Theme.highlightColor.g, Kirigami.Theme.highlightColor.b, 0.16)
        : Kirigami.Theme.alternateBackgroundColor
      border.width: modelData.equipped ? 2 : 1
      border.color: modelData.equipped ? modelData.accentColor : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.18)
      opacity: modelData.unlocked ? 1.0 : 0.65

      RowLayout {
        id: packRow
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        Rectangle {
          width: 10
          Layout.fillHeight: true
          radius: 5
          color: modelData.accentColor
        }

        ColumnLayout {
          Layout.fillWidth: true
          spacing: 4

          RowLayout {
            spacing: 8
            QQC2.Label { text: modelData.name; font.bold: true; font.pointSize: 12 }
            Rectangle {
              implicitWidth: badgeLbl.implicitWidth + 10
              implicitHeight: badgeLbl.implicitHeight + 4
              radius: 4
              color: modelData.accentColor
              QQC2.Label {
                id: badgeLbl
                anchors.centerIn: parent
                text: modelData.themeBadge
                color: "#FFFFFF"
                font.pointSize: 8
                font.bold: true
              }
            }
          }

          QQC2.Label {
            text: modelData.description
            opacity: 0.8
            font.pointSize: 9
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
          }

          QQC2.Label {
            text: modelData.unlocked ? i18n("Unlocked") : i18n("Unlock: %1", modelData.unlockLabel)
            font.pointSize: 8
            opacity: 0.7
          }
        }

        QQC2.Button {
          text: modelData.equipped ? i18n("Equipped") : (modelData.unlocked ? i18n("Equip Full Pack") : i18n("Locked"))
          icon.name: modelData.equipped ? "checkmark" : "starred-symbolic"
          enabled: modelData.unlocked
          onClicked: engine.equipPack(modelData.id)
        }
      }
    }
  }
}
