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
    property bool keytapRunning: false

    preferredRepresentation: compactRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    Plasma5Support.DataSource {
        id: execSource
        engine: "executable"
        connectedSources: []
        onNewData: function(sourceName, data) {
            if (sourceName.indexOf("__poll__") !== -1) {
                const n = parseInt((data["stdout"] || "").trim(), 10)
                root.keytapRunning = !isNaN(n)
                if (!isNaN(n)) root.todayKeys = n
            }
            disconnectSource(sourceName)
        }
    }

    Timer {
        interval: 2500
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI.todayKeystrokes 2>/dev/null # __poll__")
    }

    compactRepresentation: MouseArea {
        Layout.minimumWidth: label.implicitWidth + 12
        Layout.minimumHeight: Kirigami.Units.iconSizes.smallMedium
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: function(mouse) {
            if (!root.keytapRunning) return
            const method = mouse.button === Qt.MiddleButton ? "showCompanion" : "toggleOverlay"
            execSource.connectSource("qdbus6 org.kde.keytap.UI /UI org.kde.keytap.UI." + method + " 2>/dev/null || true")
        }

        QQC2.Label {
            id: label
            anchors.centerIn: parent
            text: root.keytapRunning ? root.todayKeys.toLocaleString(Qt.locale(), 'f', 0) : "—"
            font.family: "JetBrains Mono"
            font.weight: Font.DemiBold
            font.pointSize: 10
        }

        QQC2.ToolTip.visible: containsMouse
        QQC2.ToolTip.text: root.keytapRunning
            ? i18n("Today's strikes (click: toggle widget, middle-click: settings)")
            : i18n("Keytap not running")
    }
}
