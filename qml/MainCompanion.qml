import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kquickcontrols as KQControls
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

      // 0. Special Theme Packs & Saved Presets Tab
      Component {
        id: tabPacksComponent
        ColumnLayout {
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
      }

      // 1. Characters Tab
      Component {
        id: tabCharactersComponent
        GridLayout {
          columns: 2
          columnSpacing: Kirigami.Units.mediumSpacing
          rowSpacing: Kirigami.Units.mediumSpacing

          Repeater {
            model: engine.charactersModel
            delegate: Rectangle {
              required property var modelData
              Layout.fillWidth: true
              implicitHeight: charRow.implicitHeight + 20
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
                id: charRow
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
                  onClicked: engine.selectCharacter(modelData.id)
                }
              }
            }
          }
        }
      }

      // 2. Desktops, Monitors & Screen Animations Tab
      Component {
        id: tabDesktopsComponent
        ColumnLayout {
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
      }

      // 3. Outfits & Colors Tab
      Component {
        id: tabOutfitsComponent
        ColumnLayout {
          spacing: Kirigami.Units.largeSpacing

          QQC2.Label { text: i18n("Outfit Color Override"); font.bold: true }

          Flow {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
              model: engine.colorSwatchesModel
              delegate: QQC2.Button {
                required property var modelData
                checkable: true
                checked: modelData.equipped
                onClicked: engine.selectColor(modelData.hex)
                contentItem: RowLayout {
                  spacing: 6
                  Rectangle {
                    width: 14
                    height: 14
                    radius: 7
                    color: modelData.hex === "" ? Kirigami.Theme.backgroundColor : modelData.hex
                    border.width: 1
                    border.color: Kirigami.Theme.textColor
                  }
                  QQC2.Label { text: modelData.name; font.pointSize: 9 }
                }
              }
            }
          }

          QQC2.Label { text: i18n("Outfits"); font.bold: true }

          GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Kirigami.Units.mediumSpacing
            rowSpacing: Kirigami.Units.mediumSpacing

            Repeater {
              model: engine.outfitsModel
              delegate: Rectangle {
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: outfitRow.implicitHeight + 20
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
                  id: outfitRow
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
                      text: modelData.unlocked ? i18n("Unlocked") : i18n("Unlock: %1", modelData.unlockLabel)
                      font.pointSize: 8
                      opacity: 0.7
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
        }
      }

      // 4. Everyday Accessories Tab
      Component {
        id: tabAccessoriesComponent
        GridLayout {
          columns: 2
          columnSpacing: Kirigami.Units.mediumSpacing
          rowSpacing: Kirigami.Units.mediumSpacing

          Repeater {
            model: engine.everydayAccessoriesModel
            delegate: Rectangle {
              required property var modelData
              Layout.fillWidth: true
              implicitHeight: accRow.implicitHeight + 20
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
                id: accRow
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

      // 5. Floor Mascots Tab
      Component {
        id: tabMascotsComponent
        GridLayout {
          columns: 2
          columnSpacing: Kirigami.Units.mediumSpacing
          rowSpacing: Kirigami.Units.mediumSpacing

          Repeater {
            model: engine.mascotsModel
            delegate: Rectangle {
              required property var modelData
              Layout.fillWidth: true
              implicitHeight: mascotRow.implicitHeight + 20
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
                id: mascotRow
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
                  onClicked: engine.selectMascot(modelData.id)
                }
              }
            }
          }
        }
      }

      // 6. Room Backgrounds Tab (with Window Weather selector)
      Component {
        id: tabRoomDecorComponent
        ColumnLayout {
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
      }

      // 7. Holidays Tab (Seasonal Outfits + Holiday Hats & Props)
      Component {
        id: tabHolidaysComponent
        ColumnLayout {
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
      }

      // 8. Achievements Tab
      Component {
        id: tabAchievementsComponent
        ColumnLayout {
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
      }

      // 9. Statistics Tab (Hourly, Daily, Weekly, Monthly, Yearly + Heatmap + Export)
      Component {
        id: tabStatsComponent
        ColumnLayout {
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
      }

      // 10. Settings & Desktop Ergonomics Tab
      Component {
        id: tabSettingsComponent
        Kirigami.FormLayout {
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
      }
    }
}
