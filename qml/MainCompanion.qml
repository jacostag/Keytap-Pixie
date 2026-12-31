import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.keytap

Kirigami.ApplicationWindow {
  id: root
  title: i18n("Keytap Companion")
  width: 820
  height: 660
  visible: false

  required property GamificationEngine engine

  property int activeSection: 0 // 0=Customize, 1=Achievements, 2=Statistics, 3=Settings
  property int customizeTab: 0  // 0..7 inside Customize

  pageStack.initialPage: Kirigami.Page {
    title: i18n("Desk Companion")
    padding: 0
    background: Rectangle { color: Kirigami.Theme.backgroundColor }

    actions: [
      Kirigami.Action {
        text: engine.overlayVisible ? i18n("Hide Widget") : i18n("Show Widget")
        icon.name: engine.overlayVisible ? "view-hidden" : "view-visible"
        onTriggered: engine.overlayVisible = !engine.overlayVisible
      }
    ]

    RowLayout {
      anchors.fill: parent
      spacing: 0

      // Left Sidebar Navigation Rail
      Rectangle {
        Layout.preferredWidth: 164
        Layout.fillHeight: true
        color: Qt.rgba(Kirigami.Theme.alternateBackgroundColor.r,
                       Kirigami.Theme.alternateBackgroundColor.g,
                       Kirigami.Theme.alternateBackgroundColor.b, 0.45)

        ColumnLayout {
          anchors.fill: parent
          anchors.margins: Kirigami.Units.smallSpacing
          spacing: 4

          Repeater {
            model: [
              { label: i18n("Customize"),    icon: "applications-graphics" },
              { label: i18n("Feats"),        icon: "rating" },
              { label: i18n("Statistics"),   icon: "office-chart-bar" },
              { label: i18n("Settings"),     icon: "configure" }
            ]
            delegate: QQC2.ItemDelegate {
              required property var modelData
              required property int index
              Layout.fillWidth: true
              text: modelData.label
              icon.name: modelData.icon
              highlighted: root.activeSection === index
              background: Rectangle {
                radius: 6
                color: parent.highlighted
                  ? Kirigami.Theme.highlightColor
                  : (parent.hovered
                      ? Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.08)
                      : "transparent")
              }
              onClicked: root.activeSection = index
            }
          }

          Item { Layout.fillHeight: true }
        }

        Rectangle {
          anchors.right: parent.right
          anchors.top: parent.top
          anchors.bottom: parent.bottom
          width: 1
          color: Kirigami.Theme.disabledTextColor
          opacity: 0.2
        }
      }

      // Main Content Area
      ColumnLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Kirigami.Units.mediumSpacing

        ColumnLayout {
          id: topHeaderSection
          Layout.fillWidth: true
          visible: root.activeSection === 0 || engine.inputPermissionDenied || !engine.onboardingDismissed
          Layout.margins: Kirigami.Units.largeSpacing
          Layout.bottomMargin: 0
          spacing: Kirigami.Units.mediumSpacing

      // Keyboard Input Permission Banner (shown when /dev/input/event* is not readable)
      Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: engine.inputPermissionDenied
        type: Kirigami.MessageType.Warning
        text: i18n("Keyboard pulse tracking is inactive because your user cannot read /dev/input/event*. Run \"sudo usermod -aG input $USER\" and log out and back in once.")
        actions: [
          Kirigami.Action {
            text: i18n("Retry Detection")
            icon.name: "view-refresh"
            onTriggered: engine.requestRescanKeyboards()
          }
        ]
      }

      // First-Run Onboarding Tip (dismissible one-time card)
      Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: !engine.onboardingDismissed
        type: Kirigami.MessageType.Information
        showCloseButton: true
        text: i18n("Welcome to Keytap! Drag the floating widget anywhere on screen, click the mascot or desk props (monitor, mug, chest) to interact, or double-click the widget anytime to customize. 100% local & privacy-first — zero keycodes are ever stored.")
        actions: [
          Kirigami.Action {
            text: i18n("Got it")
            icon.name: "dialog-ok-apply"
            onTriggered: engine.dismissOnboarding()
          }
        ]
        onVisibleChanged: {
          if (!visible && !engine.onboardingDismissed) {
            engine.dismissOnboarding()
          }
        }
      }

      // Sticky Top Live Preview + Summary Metrics (shown in Customize only)
      RowLayout {
        Layout.fillWidth: true
        visible: root.activeSection === 0
        spacing: Kirigami.Units.largeSpacing

        Rectangle {
          Layout.preferredWidth: 156
          Layout.preferredHeight: 120
          radius: 12
          color: Qt.rgba(
            Kirigami.Theme.backgroundColor.r,
            Kirigami.Theme.backgroundColor.g,
            Kirigami.Theme.backgroundColor.b,
            0.95
          )
          border.width: 1
          border.color: Qt.rgba(
            Kirigami.Theme.textColor.r,
            Kirigami.Theme.textColor.g,
            Kirigami.Theme.textColor.b,
            0.20
          )

          AnimatedSprite {
            anchors.centerIn: parent
            width: 132
            height: 96
            source: "image://keytap/row/" + engine.speedTierRow + "?" + engine.spriteRevision
            frameWidth: 264
            frameHeight: 192
            frameCount: 4
            frameY: 0
            frameRate: engine.animationFps
            smooth: false
            interpolate: false
            running: root.visible
          }
        }

        ColumnLayout {
          Layout.fillWidth: true
          spacing: Kirigami.Units.smallSpacing

          GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: Kirigami.Units.largeSpacing

            ColumnLayout {
              QQC2.Label { text: i18n("Today"); opacity: 0.65; font.pointSize: 9 }
              QQC2.Label {
                text: engine.todayKeystrokes.toLocaleString(Qt.locale(), 'f', 0)
                font.family: "JetBrains Mono"
                font.pointSize: 14
                font.bold: true
              }
            }
            ColumnLayout {
              QQC2.Label { text: i18n("Total"); opacity: 0.65; font.pointSize: 9 }
              QQC2.Label {
                text: engine.totalKeystrokes.toLocaleString(Qt.locale(), 'f', 0)
                font.family: "JetBrains Mono"
                font.pointSize: 14
                font.bold: true
              }
            }
            ColumnLayout {
              QQC2.Label { text: i18n("Rank"); opacity: 0.65; font.pointSize: 9 }
              QQC2.Label {
                text: "Lv." + engine.level + " " + engine.rankTitle
                font.pointSize: 11
                font.bold: true
              }
            }
            ColumnLayout {
              QQC2.Label { text: i18n("Cadence"); opacity: 0.65; font.pointSize: 9 }
              QQC2.Label {
                text: Math.round(engine.rollingKpm) + " KPM · " + engine.speedTierLabel
                font.family: "JetBrains Mono"
                font.pointSize: 11
              }
            }
          }

          RowLayout {
            Layout.fillWidth: true
            QQC2.Label { text: i18n("Daily Goal"); font.bold: true }
            Item { Layout.fillWidth: true }
            QQC2.Label {
              text: engine.todayKeystrokes + " / " + engine.dailyGoal
              font.family: "JetBrains Mono"
              opacity: 0.75
            }
          }
          QQC2.ProgressBar {
            Layout.fillWidth: true
            from: 0
            to: Math.max(1, engine.dailyGoal)
            value: Math.min(engine.dailyGoal, engine.todayKeystrokes)
          }

          RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.mediumSpacing

            QQC2.Label { text: i18n("Daily target:") }
            QQC2.SpinBox {
              from: 500
              to: 50000
              stepSize: 500
              value: engine.dailyGoal
              onValueModified: engine.dailyGoal = value
            }
            QQC2.Button {
              text: engine.pomodoroRunning
                ? (engine.pomodoroOnBreak ? i18n("Break %1", engine.pomodoroTimeText) : i18n("Focus %1", engine.pomodoroTimeText))
                : i18n("Start Pomodoro")
              icon.name: engine.pomodoroRunning ? "media-playback-pause" : "chronometer"
              onClicked: engine.togglePomodoro()
            }
            QQC2.Button {
              text: i18n("Reset")
              visible: engine.pomodoroRunning || engine.pomodoroTimeText !== "25:00"
              onClicked: engine.resetPomodoro()
            }
            Item { Layout.fillWidth: true }
            QQC2.CheckBox {
              text: i18n("Preview all unlocks")
              checked: engine.previewAllUnlocks
              onToggled: engine.previewAllUnlocks = checked
            }
          }
        }
      }

      Kirigami.Separator {
        Layout.fillWidth: true
        visible: root.activeSection === 0
      }

      // Sub-pills inside Customize
      Flow {
        Layout.fillWidth: true
        visible: root.activeSection === 0
        spacing: 6

        Repeater {
          model: [
            i18n("Packs && Presets"),
            i18n("Characters"),
            i18n("Desktops"),
            i18n("Outfits && Colors"),
            i18n("Accessories"),
            i18n("Mascots"),
            i18n("Room && Decor"),
            i18n("Holidays")
          ]
          delegate: QQC2.Button {
            required property string modelData
            required property int index
            text: modelData
            checkable: true
            checked: root.customizeTab === index
            flat: !checked
            onClicked: root.customizeTab = index
          }
        }
      }
      }

      Kirigami.Separator {
        Layout.fillWidth: true
        visible: topHeaderSection.visible
      }

      // Scrollable Active Section Body
      QQC2.ScrollView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth
        clip: true

        Loader {
          id: activeTabLoader
          width: parent.width - Kirigami.Units.largeSpacing * 2
          x: Kirigami.Units.largeSpacing
          y: Kirigami.Units.smallSpacing
          sourceComponent: {
            if (root.activeSection === 1) return tabAchievementsComponent
            if (root.activeSection === 2) return tabStatsComponent
            if (root.activeSection === 3) return tabSettingsComponent
            switch (root.customizeTab) {
              case 0: return tabPacksComponent
              case 1: return tabCharactersComponent
              case 2: return tabDesktopsComponent
              case 3: return tabOutfitsComponent
              case 4: return tabAccessoriesComponent
              case 5: return tabMascotsComponent
              case 6: return tabRoomDecorComponent
              default: return tabHolidaysComponent
            }
          }
        }
      }
      }
    }


      Component { id: tabPacksComponent; PacksPresetsTab { engine: root.engine } }
      Component { id: tabCharactersComponent; CharactersTab { engine: root.engine } }
      Component { id: tabDesktopsComponent; DesktopsMonitorsTab { engine: root.engine } }
      Component { id: tabOutfitsComponent; OutfitsColorsTab { engine: root.engine } }
      Component { id: tabAccessoriesComponent; AccessoriesTab { engine: root.engine } }
      Component { id: tabMascotsComponent; MascotsTab { engine: root.engine } }
      Component { id: tabRoomDecorComponent; RoomDecorTab { engine: root.engine } }
      Component { id: tabHolidaysComponent; HolidaysTab { engine: root.engine } }
      Component { id: tabAchievementsComponent; FeatsTab { engine: root.engine } }
      Component { id: tabStatsComponent; StatsTab { engine: root.engine } }
      Component { id: tabSettingsComponent; SettingsTab { engine: root.engine } }
    }
}
