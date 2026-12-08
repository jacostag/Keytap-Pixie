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

  pageStack.initialPage: Kirigami.ScrollablePage {
    title: i18n("Desk Companion")

    actions: [
      Kirigami.Action {
        text: engine.overlayVisible ? i18n("Hide Widget") : i18n("Show Widget")
        icon.name: engine.overlayVisible ? "view-hidden" : "view-visible"
        onTriggered: engine.overlayVisible = !engine.overlayVisible
      }
    ]

    ColumnLayout {
      spacing: Kirigami.Units.largeSpacing

      // Top Live Preview + Summary Metrics
      RowLayout {
        Layout.fillWidth: true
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
            source: "image://keytap/sheet?" + engine.spriteRevision
            frameWidth: 264
            frameHeight: 192
            frameCount: 4
            frameY: engine.speedTierRow * 192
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
            spacing: Kirigami.Units.largeSpacing

            QQC2.Label { text: i18n("Daily target:") }
            QQC2.SpinBox {
              from: 500
              to: 50000
              stepSize: 500
              value: engine.dailyGoal
              onValueModified: engine.dailyGoal = value
            }
            QQC2.CheckBox {
              text: i18n("Coffee steam")
              checked: engine.showCoffeeSteam
              onToggled: engine.showCoffeeSteam = checked
            }
            QQC2.CheckBox {
              text: i18n("Large Widget (2×)")
              checked: engine.widgetScale === 2
              onToggled: engine.widgetScale = checked ? 2 : 1
            }
            QQC2.CheckBox {
              text: i18n("Preview all unlocks")
              checked: engine.previewAllUnlocks
              onToggled: engine.previewAllUnlocks = checked
            }
          }
        }
      }

      Kirigami.Separator { Layout.fillWidth: true }

      // Customization Tabs
      QQC2.TabBar {
        id: customTabs
        Layout.fillWidth: true

        QQC2.TabButton { text: i18n("Characters") }
        QQC2.TabButton { text: i18n("Desktops") }
        QQC2.TabButton { text: i18n("Outfits & Colors") }
        QQC2.TabButton { text: i18n("Accessories") }
        QQC2.TabButton { text: i18n("Mascots") }
        QQC2.TabButton { text: i18n("Backgrounds") }
        QQC2.TabButton { text: i18n("Holidays") }
        QQC2.TabButton { text: i18n("Statistics") }
      }

      StackLayout {
        Layout.fillWidth: true
        currentIndex: customTabs.currentIndex

        // 1. Characters Tab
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

        // 2. Desktops Tab
        GridLayout {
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

        // 3. Outfits & Colors Tab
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

        // 4. Everyday Accessories Tab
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

        // 5. Floor Mascots Tab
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

        // 6. Room Backgrounds Tab
        GridLayout {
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

        // 7. Holidays Tab (Seasonal Outfits + Holiday Hats & Props)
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

        // 8. Statistics Tab (Hourly, Daily, Weekly, Monthly, Yearly Counts & Scores)
        ColumnLayout {
          id: statsTab
          property int selectedPeriod: 1 // 0=Hourly, 1=Daily, 2=Weekly, 3=Monthly, 4=Yearly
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
        }
      }
    }
  }
}
