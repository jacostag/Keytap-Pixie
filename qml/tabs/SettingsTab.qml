import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kquickcontrols as KQControls
import org.kde.keytap

Kirigami.FormLayout {
  required property GamificationEngine engine

  Layout.fillWidth: true

  Kirigami.Separator {
    Kirigami.FormData.isSection: true
    Kirigami.FormData.label: i18n("Overlay & Position")
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Large Widget (2×):")
    checked: engine.widgetScale === 2
    onToggled: engine.widgetScale = checked ? 2 : 1
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Lock Position (Click-Through):")
    checked: engine.widgetLocked
    onToggled: engine.widgetLocked = checked
  }

  QQC2.ComboBox {
    Kirigami.FormData.label: i18n("Target Monitor:")
    Layout.minimumWidth: 220
    model: engine.availableScreens
    currentIndex: Math.max(0, engine.availableScreens.indexOf(engine.targetScreenName))
    displayText: currentText === "" ? i18n("Active / Primary Monitor") : currentText
    delegate: QQC2.ItemDelegate {
      width: parent ? parent.width : 180
      text: modelData === "" ? i18n("Active / Primary Monitor") : modelData
    }
    onActivated: function(index) {
      engine.targetScreenName = engine.availableScreens[index]
    }
  }

  RowLayout {
    Kirigami.FormData.label: i18n("Quick Corner Snap:")
    spacing: 6
    QQC2.Button {
      text: i18n("TL")
      onClicked: engine.snapToCorner("top-left", Screen.width, Screen.height, 152 * engine.widgetScale, 172 * engine.widgetScale)
    }
    QQC2.Button {
      text: i18n("TR")
      onClicked: engine.snapToCorner("top-right", Screen.width, Screen.height, 152 * engine.widgetScale, 172 * engine.widgetScale)
    }
    QQC2.Button {
      text: i18n("BL")
      onClicked: engine.snapToCorner("bottom-left", Screen.width, Screen.height, 152 * engine.widgetScale, 172 * engine.widgetScale)
    }
    QQC2.Button {
      text: i18n("BR")
      onClicked: engine.snapToCorner("bottom-right", Screen.width, Screen.height, 152 * engine.widgetScale, 172 * engine.widgetScale)
    }
    QQC2.Button {
      text: i18n("Reset")
      icon.name: "edit-undo"
      onClicked: engine.resetWidgetPosition()
    }
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Auto-Hide in Fullscreen / Games:")
    checked: engine.autoHideFullscreen
    onToggled: engine.autoHideFullscreen = checked
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Hide Card Background (Floating Desk Only):")
    checked: engine.hideCardBackground
    onToggled: engine.hideCardBackground = checked
  }

  Kirigami.Separator {
    Kirigami.FormData.isSection: true
    Kirigami.FormData.label: i18n("Colors & Labels")
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Show Keytaps Counter:")
    checked: engine.showKeystrokes
    onToggled: engine.showKeystrokes = checked
  }

  Flow {
    Kirigami.FormData.label: i18n("Counter Label Color:")
    Layout.fillWidth: true
    spacing: 6
    Repeater {
      model: ["", "#FFFFFF", "#3DAEE9", "#FACC15", "#4ADE80", "#F472B6", "#C084FC", "#FB923C", "#1E293B"]
      delegate: Rectangle {
        required property string modelData
        width: 22
        height: 22
        radius: 11
        color: modelData === "" ? Kirigami.Theme.textColor : modelData
        border.width: engine.counterColorHex.toUpperCase() === modelData.toUpperCase() ? 2 : 1
        border.color: engine.counterColorHex.toUpperCase() === modelData.toUpperCase()
          ? Kirigami.Theme.highlightColor
          : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.35)
        QQC2.Label {
          visible: parent.modelData === ""
          anchors.centerIn: parent
          text: "A"
          font.pixelSize: 10
          font.bold: true
          color: Kirigami.Theme.backgroundColor
        }
        MouseArea {
          anchors.fill: parent
          cursorShape: Qt.PointingHandCursor
          onClicked: engine.counterColorHex = parent.modelData
        }
        QQC2.ToolTip.visible: counterSwatchHover.hovered
        QQC2.ToolTip.text: modelData === "" ? i18n("Theme Default") : modelData
        HoverHandler { id: counterSwatchHover }
      }
    }
    QQC2.TextField {
      implicitWidth: 92
      placeholderText: "#RRGGBB"
      text: engine.counterColorHex
      font.family: "JetBrains Mono"
      onTextEdited: {
        const v = text.trim()
        if (v === "" || /^#[0-9A-Fa-f]{6}$/.test(v)) {
          engine.counterColorHex = v
        }
      }
    }
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Show Status Label:")
    checked: engine.showStatus
    onToggled: engine.showStatus = checked
  }

  Flow {
    Kirigami.FormData.label: i18n("Status Label Color:")
    Layout.fillWidth: true
    spacing: 6
    Repeater {
      model: ["", "#FFFFFF", "#3DAEE9", "#FACC15", "#4ADE80", "#F472B6", "#C084FC", "#FB923C", "#1E293B"]
      delegate: Rectangle {
        required property string modelData
        width: 22
        height: 22
        radius: 11
        color: modelData === "" ? Kirigami.Theme.disabledTextColor : modelData
        border.width: engine.statusColorHex.toUpperCase() === modelData.toUpperCase() ? 2 : 1
        border.color: engine.statusColorHex.toUpperCase() === modelData.toUpperCase()
          ? Kirigami.Theme.highlightColor
          : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.35)
        QQC2.Label {
          visible: parent.modelData === ""
          anchors.centerIn: parent
          text: "A"
          font.pixelSize: 10
          font.bold: true
          color: Kirigami.Theme.backgroundColor
        }
        MouseArea {
          anchors.fill: parent
          cursorShape: Qt.PointingHandCursor
          onClicked: engine.statusColorHex = parent.modelData
        }
        QQC2.ToolTip.visible: statusSwatchHover.hovered
        QQC2.ToolTip.text: modelData === "" ? i18n("Theme Default") : modelData
        HoverHandler { id: statusSwatchHover }
      }
    }
    QQC2.TextField {
      implicitWidth: 92
      placeholderText: "#RRGGBB"
      text: engine.statusColorHex
      font.family: "JetBrains Mono"
      onTextEdited: {
        const v = text.trim()
        if (v === "" || /^#[0-9A-Fa-f]{6}$/.test(v)) {
          engine.statusColorHex = v
        }
      }
    }
  }

  Kirigami.Separator {
    Kirigami.FormData.isSection: true
    Kirigami.FormData.label: i18n("Behavior & Focus")
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Mascot Roaming (Walk Side-to-Side):")
    checked: engine.mascotRoaming
    onToggled: engine.mascotRoaming = checked
  }

  RowLayout {
    Kirigami.FormData.label: i18n("Card Opacity:")
    spacing: 10
    QQC2.Slider {
      from: 0.15
      to: 1.0
      stepSize: 0.05
      value: engine.widgetOpacity
      enabled: !engine.hideCardBackground
      onMoved: engine.widgetOpacity = value
    }
    QQC2.Label {
      text: Math.round(engine.widgetOpacity * 100) + "%"
      font.family: "JetBrains Mono"
    }
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Coffee Steam Animation:")
    checked: engine.showCoffeeSteam
    onToggled: engine.showCoffeeSteam = checked
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Desktop Notifications:")
    checked: engine.notificationsEnabled
    onToggled: engine.notificationsEnabled = checked
  }

  RowLayout {
    Kirigami.FormData.label: i18n("Randomize Look Each Day:")
    spacing: 10
    QQC2.Switch {
      checked: engine.dailyRandomize
      onToggled: engine.dailyRandomize = checked
    }
    QQC2.Button {
      text: i18n("Randomize Now")
      icon.name: "roll"
      onClicked: engine.randomizeSelection()
    }
  }

  QQC2.Switch {
    Kirigami.FormData.label: i18n("Start on Plasma Login:")
    checked: engine.autostartEnabled
    onToggled: engine.autostartEnabled = checked
  }

  Kirigami.Separator {
    Kirigami.FormData.isSection: true
    Kirigami.FormData.label: i18n("Shortcuts & Updates")
  }

  KQControls.KeySequenceItem {
    Kirigami.FormData.label: i18n("Show/Hide Widget Shortcut:")
    keySequence: engine.toggleWidgetShortcut
    modifierlessAllowed: false
    checkForConflictsAgainst: KQControls.ShortcutType.StandardShortcuts
    onKeySequenceModified: engine.toggleWidgetShortcut = keySequence
  }

  KQControls.KeySequenceItem {
    Kirigami.FormData.label: i18n("Start/Pause Pomodoro Shortcut:")
    keySequence: engine.pomodoroShortcut
    modifierlessAllowed: false
    checkForConflictsAgainst: KQControls.ShortcutType.StandardShortcuts
    onKeySequenceModified: engine.pomodoroShortcut = keySequence
  }

  ColumnLayout {
    Kirigami.FormData.label: i18n("Updates:")
    Layout.fillWidth: true
    spacing: Kirigami.Units.smallSpacing

    RowLayout {
      spacing: 10
      QQC2.Label {
        text: i18n("v%1", engine.appVersion)
        font.family: "JetBrains Mono"
        opacity: 0.8
      }
      QQC2.Button {
        text: engine.updateChecking ? i18n("Checking…") : i18n("Check Now")
        icon.name: "view-refresh"
        enabled: !engine.updateChecking
        onClicked: engine.checkForUpdates()
      }
      QQC2.Button {
        visible: engine.updateAvailable && engine.latestReleaseUrl !== ""
        text: i18n("Go to v%1 Release", engine.latestReleaseVersion)
        icon.name: "internet-web-browser"
        highlighted: true
        onClicked: Qt.openUrlExternally(engine.latestReleaseUrl)
      }
    }

    Kirigami.InlineMessage {
      Layout.fillWidth: true
      visible: engine.updateMessageVisible && engine.updateMessage !== ""
      type: engine.updateMessageType === "positive"
        ? Kirigami.MessageType.Positive
        : (engine.updateMessageType === "error"
            ? Kirigami.MessageType.Error
            : Kirigami.MessageType.Information)
      text: engine.updateMessage
      showCloseButton: true
      onVisibleChanged: {
        if (!visible && engine.updateMessageVisible) {
          engine.dismissUpdateMessage()
        }
      }
    }
  }
}
