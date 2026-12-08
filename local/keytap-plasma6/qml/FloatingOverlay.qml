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

    readonly property int s: Math.max(1, engine.widgetScale)

    width: card.implicitWidth
    height: card.implicitHeight
    visible: engine.overlayVisible

    Rectangle {
        id: card
        implicitWidth: 152 * overlayRoot.s
        implicitHeight: contentCol.implicitHeight + 16 * overlayRoot.s
        radius: 10 * overlayRoot.s
        color: Qt.rgba(
            Kirigami.Theme.backgroundColor.r,
            Kirigami.Theme.backgroundColor.g,
            Kirigami.Theme.backgroundColor.b,
            0.90
        )
        border.width: overlayRoot.s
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
            spacing: 4 * overlayRoot.s

            // Crisp 32x32 pixel-art character with room background, desktop, mascot, and props
            Item {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 132 * overlayRoot.s
                Layout.preferredHeight: 96 * overlayRoot.s
                implicitWidth: 132 * overlayRoot.s
                implicitHeight: 96 * overlayRoot.s

                AnimatedSprite {
                    id: workerSprite
                    anchors.fill: parent
                    source: "image://keytap/sheet?" + engine.spriteRevision
                    frameWidth: 264
                    frameHeight: 192
                    frameCount: 4
                    frameY: engine.speedTierRow * 192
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
                font.pixelSize: 13 * overlayRoot.s
                font.weight: Font.DemiBold
                font.features: ({ "tnum": 1 })
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: engine.speedTierLabel + (engine.comboMultiplier > 1.0
                    ? " · " + engine.comboMultiplier.toFixed(1) + "x"
                    : "")
                color: Kirigami.Theme.disabledTextColor
                font.pixelSize: 10 * overlayRoot.s
            }
        }
    }
}
