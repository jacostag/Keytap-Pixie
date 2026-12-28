import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasma5support as Plasma5Support
import org.kde.kirigami as Kirigami

PlasmoidItem {
    id: root

    property int liveKpm: 0
    property bool keytapRunning: false

    preferredRepresentation: compactRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    Plasma5Support.DataSource {
        id: execSource
        engine: "executable"
        connectedSources: []
        onNewData: function(sourceName, data) {
            if (sourceName.indexOf("__poll__") !== -1) {
                const k = parseFloat((data["stdout"] || "").trim())
                root.keytapRunning = !isNaN(k)
                if (!isNaN(k)) root.liveKpm = Math.round(k)
            }
            disconnectSource(sourceName)
        }
    }

    Timer {
        interval: 2500
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.rollingKpm 2>/dev/null # __poll__")
    }

    compactRepresentation: MouseArea {
        Layout.minimumWidth: Kirigami.Units.iconSizes.medium
        Layout.minimumHeight: Kirigami.Units.iconSizes.medium
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: function(mouse) {
            if (!root.keytapRunning) return
            const method = mouse.button === Qt.MiddleButton ? "showCompanion" : "toggleOverlay"
            execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI." + method + " 2>/dev/null || true")
        }

        AnimatedSprite {
            anchors.centerIn: parent
            width: Math.min(parent.width, parent.height)
            height: width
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

        QQC2.ToolTip.visible: containsMouse
        QQC2.ToolTip.text: root.keytapRunning
            ? i18n("%1 KPM (click: toggle widget, middle-click: settings)", root.liveKpm)
            : i18n("Keytap not running")
    }
}
