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

    preferredRepresentation: Plasmoid.formFactor === PlasmaCore.Types.Horizontal || Plasmoid.formFactor === PlasmaCore.Types.Vertical
        ? compactRepresentation
        : fullRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    Plasma5Support.DataSource {
        id: execSource
        engine: "executable"
        connectedSources: []
        onNewData: function(sourceName, data) {
            const stdout = (data["stdout"] || "").trim()
            if (sourceName.indexOf("todayKeystrokes") !== -1 && stdout !== "") {
                const n = parseInt(stdout, 10)
                if (!isNaN(n)) root.todayKeys = n
            } else if (sourceName.indexOf("rollingKpm") !== -1 && stdout !== "") {
                const k = Math.round(parseFloat(stdout))
                if (!isNaN(k)) root.liveKpm = k
            } else if (sourceName.indexOf("speedTierLabel") !== -1 && stdout !== "") {
                root.tierLabel = stdout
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
            execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.todayKeystrokes 2>/dev/null || true")
            execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.rollingKpm 2>/dev/null || true")
            execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.speedTierLabel 2>/dev/null || true")
        }
    }

    compactRepresentation: MouseArea {
        Layout.minimumWidth: compactRow.implicitWidth + 12
        Layout.minimumHeight: Kirigami.Units.iconSizes.medium
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: function(mouse) {
            if (mouse.button === Qt.MiddleButton) {
                execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.toggleOverlay 2>/dev/null || true")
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
                text: root.todayKeys.toLocaleString(Qt.locale(), 'f', 0)
                font.family: "JetBrains Mono"
                font.weight: Font.DemiBold
                font.pointSize: 9
            }
        }
    }

    fullRepresentation: Item {
        Layout.minimumWidth: 196
        Layout.minimumHeight: 204

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 6

            AnimatedSprite {
                Layout.alignment: Qt.AlignHCenter
                width: 96
                height: 96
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
                Layout.alignment: Qt.AlignHCenter
                text: root.todayKeys.toLocaleString(Qt.locale(), 'f', 0) + " keys"
                font.family: "JetBrains Mono"
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignHCenter
                text: root.liveKpm + " KPM · " + root.tierLabel
                opacity: 0.75
                font.pixelSize: 10
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 6

                QQC2.Button {
                    text: "Toggle"
                    icon.name: "view-visible"
                    onClicked: execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.toggleOverlay 2>/dev/null || true")
                }

                QQC2.Button {
                    text: "Settings"
                    icon.name: "configure"
                    onClicked: execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.showCompanion 2>/dev/null || true")
                }
            }
        }
    }
}
