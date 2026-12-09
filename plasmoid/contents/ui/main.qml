import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.kirigami as Kirigami

PlasmoidItem {
    id: root

    preferredRepresentation: fullRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    fullRepresentation: Item {
        Layout.minimumWidth: 112
        Layout.minimumHeight: 132

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 4

            AnimatedSprite {
                Layout.alignment: Qt.AlignHCenter
                width: 96
                height: 96
                source: Qt.resolvedUrl("../../assets/office_worker_sheet.png")
                frameWidth: 64
                frameHeight: 64
                frameCount: 4
                frameRate: 5
                smooth: false
                interpolate: false
                running: true
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "0"
                color: Kirigami.Theme.textColor
                font.family: "JetBrains Mono"
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
        }
    }
}
