import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasma5support as Plasma5Support
import org.kde.kirigami as Kirigami

PlasmoidItem {
    id: root

    property int todayKeys: 0
    property int liveKpm: 0
    property string tierLabel: "Idle"
    property bool keytapRunning: false
    property bool dndPaused: false
    property string pomodoroStatus: "paused 25:00"

    preferredRepresentation: Plasmoid.formFactor === PlasmaCore.Types.Horizontal || Plasmoid.formFactor === PlasmaCore.Types.Vertical
        ? compactRepresentation
        : fullRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    function runDbus(method) {
        execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI." + method + " 2>/dev/null || true")
    }

    Plasma5Support.DataSource {
        id: execSource
        engine: "executable"
        connectedSources: []
        onNewData: function(sourceName, data) {
            const stdout = (data["stdout"] || "").trim()
            if (sourceName.indexOf("__poll__") !== -1) {
                const lines = stdout === "" ? [] : stdout.split("\n")
                if (lines.length >= 5) {
                    root.keytapRunning = true
                    const n = parseInt(lines[0], 10)
                    if (!isNaN(n)) root.todayKeys = n
                    const k = Math.round(parseFloat(lines[1]))
                    if (!isNaN(k)) root.liveKpm = k
                    root.tierLabel = lines[2] || "Idle"
                    root.dndPaused = (lines[3] === "true")
                    root.pomodoroStatus = lines[4] || "paused 25:00"
                } else {
                    root.keytapRunning = false
                }
            }
            disconnectSource(sourceName)
        }
    }

    Timer {
        interval: 2500
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            execSource.connectSource(
                "sh -c 'qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.todayKeystrokes && " +
                "qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.rollingKpm && " +
                "qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.speedTierLabel && " +
                "qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.dndPaused && " +
                "qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.pomodoroStatus' 2>/dev/null # __poll__"
            )
        }
    }

    compactRepresentation: MouseArea {
        Layout.minimumWidth: compactRow.implicitWidth + 12
        Layout.minimumHeight: Kirigami.Units.iconSizes.medium
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: function(mouse) {
            if (mouse.button === Qt.MiddleButton && root.keytapRunning) {
                root.runDbus("toggleOverlay")
            } else {
                root.expanded = !root.expanded
            }
        }

        RowLayout {
            id: compactRow
            anchors.centerIn: parent
            spacing: 6

            AnimatedSprite {
                width: 24
                height: 24
                source: Qt.resolvedUrl("../../assets/office_worker_sheet.png")
                frameWidth: 64
                frameHeight: 64
                frameCount: 4
                frameRate: root.liveKpm > 120 ? 9 : (root.liveKpm > 10 ? 5 : 2)
                smooth: false
                interpolate: false
                running: true
            }

            QQC2.Label {
                text: root.keytapRunning
                    ? root.todayKeys.toLocaleString(Qt.locale(), 'f', 0)
                    : "—"
                font.family: "JetBrains Mono"
                font.weight: Font.DemiBold
                font.pointSize: 9
            }
        }
    }

    fullRepresentation: Item {
        Layout.minimumWidth: 216
        Layout.minimumHeight: 236

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 6

            AnimatedSprite {
                Layout.alignment: Qt.AlignHCenter
                width: 88
                height: 88
                opacity: root.keytapRunning ? 1.0 : 0.45
                source: Qt.resolvedUrl("../../assets/office_worker_sheet.png")
                frameWidth: 64
                frameHeight: 64
                frameCount: 4
                frameRate: root.keytapRunning
                    ? (root.liveKpm > 120 ? 9 : (root.liveKpm > 10 ? 5 : 2))
                    : 1
                smooth: false
                interpolate: false
                running: true
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignHCenter
                text: root.keytapRunning
                    ? (root.todayKeys.toLocaleString(Qt.locale(), 'f', 0) + " keys")
                    : "Keytap not running"
                font.family: "JetBrains Mono"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignHCenter
                visible: root.keytapRunning
                text: root.liveKpm + " KPM · " + root.tierLabel + (root.dndPaused ? " · DND" : "")
                opacity: 0.75
                font.pixelSize: 10
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignHCenter
                visible: root.keytapRunning
                text: "Pomodoro: " + root.pomodoroStatus
                opacity: 0.75
                font.family: "JetBrains Mono"
                font.pixelSize: 10
            }

            QQC2.Button {
                Layout.alignment: Qt.AlignHCenter
                visible: !root.keytapRunning
                text: "Launch Keytap"
                icon.name: "system-run"
                onClicked: execSource.connectSource("nohup keytap-ui >/dev/null 2>&1 &")
            }

            GridLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: root.keytapRunning
                columns: 2
                columnSpacing: 6
                rowSpacing: 6

                QQC2.Button {
                    Layout.fillWidth: true
                    text: "Toggle"
                    icon.name: "view-visible"
                    onClicked: root.runDbus("toggleOverlay")
                }

                QQC2.Button {
                    Layout.fillWidth: true
                    text: root.dndPaused ? "DND On" : "DND Off"
                    icon.name: root.dndPaused ? "notifications-disabled" : "notifications"
                    checked: root.dndPaused
                    onClicked: root.runDbus("toggleDnd")
                }

                QQC2.Button {
                    Layout.fillWidth: true
                    text: "Pomodoro"
                    icon.name: "chronometer"
                    onClicked: root.runDbus("togglePomodoro")
                }

                QQC2.Button {
                    Layout.fillWidth: true
                    text: "Settings"
                    icon.name: "configure"
                    onClicked: root.runDbus("showCompanion")
                }
            }
        }
    }
}
