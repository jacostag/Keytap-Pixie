import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell
import org.kde.keytap

Window {
    id: overlayRoot

    required property GamificationEngine engine

    // Plasma 6.8 Wayland layer-shell configuration
    LayerShell.Window.scope: "keytap-floating-widget"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorRight

    // Persisted screen-edge offsets updated on pointer drag
    LayerShell.Window.margins {
        bottom: engine.widgetMarginBottom
        right: engine.widgetMarginRight
    }

    flags: Qt.FramelessWindowHint
    color: "transparent"

    width: card.implicitWidth
    height: card.implicitHeight
    visible: engine.overlayVisible

    Rectangle {
        id: card
        implicitWidth: 128
        implicitHeight: contentCol.implicitHeight + 16
        radius: 10
        color: Qt.rgba(
            Kirigami.Theme.backgroundColor.r,
            Kirigami.Theme.backgroundColor.g,
            Kirigami.Theme.backgroundColor.b,
            0.90
        )
        border.width: 1
        border.color: engine.speedTier === "overdrive"
            ? "#F67400"
            : Qt.rgba(
                Kirigami.Theme.textColor.r,
                Kirigami.Theme.textColor.g,
                Kirigami.Theme.textColor.b,
                0.20
            )

        // Double-click anywhere on the widget to open the Companion / Settings window
        TapHandler {
            onDoubleTapped: engine.requestShowCompanion()
        }

        // Smooth drag anywhere on the Wayland viewport without stealing keyboard focus
        DragHandler {
            id: dragHandler
            target: null
            property point startMargins
            onActiveChanged: {
                if (active) {
                    startMargins = Qt.point(engine.widgetMarginRight, engine.widgetMarginBottom)
                } else {
                    engine.saveWidgetPosition()
                }
            }
            onTranslationChanged: {
                if (active) {
                    engine.setWidgetMargins(
                        Math.max(8, Math.round(startMargins.x - translation.x)),
                        Math.max(8, Math.round(startMargins.y - translation.y))
                    )
                }
            }
        }

        ColumnLayout {
            id: contentCol
            anchors.centerIn: parent
            spacing: 4

            // Crisp 32x32 pixel-art minimalist office worker with steaming coffee
            Item {
                Layout.alignment: Qt.AlignHCenter
                width: 96
                height: 96

                AnimatedSprite {
                    id: workerSprite
                    anchors.fill: parent
                    source: "qrc:/qt/qml/org/kde/keytap/assets/office_worker_sheet.png"
                    frameWidth: 64
                    frameHeight: 64
                    frameCount: 4
                    // Row index maps cleanly to speed tier (0=idle, 1=steady, 2=flow, 3=overdrive)
                    frameY: engine.speedTierRow * 64
                    frameRate: engine.animationFps
                    smooth: false
                    interpolate: false
                    running: true
                }
            }

            // Always-visible tabular keystroke counter
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: engine.todayKeystrokes.toLocaleString(Qt.locale(), 'f', 0)
                color: Kirigami.Theme.textColor
                font.family: "JetBrains Mono"
                font.pixelSize: 13
                font.weight: Font.DemiBold
                font.features: ({ "tnum": 1 })
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: engine.speedTierLabel + (engine.comboMultiplier > 1.0
                    ? " · " + engine.comboMultiplier.toFixed(1) + "x"
                    : "")
                color: Kirigami.Theme.disabledTextColor
                font.pixelSize: 10
            }
        }
    }
}
