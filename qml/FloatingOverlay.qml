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

    LayerShell.Window.margins {
        bottom: engine.widgetMarginBottom
        right: engine.widgetMarginRight
    }

    flags: Qt.FramelessWindowHint | (engine.widgetLocked ? Qt.WindowTransparentForInput : 0)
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
        color: engine.hideCardBackground
            ? "transparent"
            : Qt.rgba(
                Kirigami.Theme.backgroundColor.r,
                Kirigami.Theme.backgroundColor.g,
                Kirigami.Theme.backgroundColor.b,
                engine.widgetOpacity
            )
        border.width: engine.hideCardBackground ? 0 : overlayRoot.s
        border.color: engine.celebrating
            ? "#FACC15"
            : (engine.speedTier === "overdrive"
                ? "#F67400"
                : Qt.rgba(
                    Kirigami.Theme.textColor.r,
                    Kirigami.Theme.textColor.g,
                    Kirigami.Theme.textColor.b,
                    0.20
                ))

        // Double-click anywhere on the widget to open the Companion / Settings window
        TapHandler {
            enabled: !engine.widgetLocked
            onDoubleTapped: engine.requestShowCompanion()
            onSingleTapped: function(eventPoint) {
                // Clicking the lower floor zone pets the floor mascot!
                if (eventPoint.position.y >= card.height * 0.55) {
                    engine.petMascot()
                }
            }
        }

        // Smooth drag anywhere on the Wayland viewport without stealing keyboard focus
        DragHandler {
            id: dragHandler
            enabled: !engine.widgetLocked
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

            // Celebratory milestone banner
            Rectangle {
                visible: engine.celebrating
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: celebText.implicitWidth + 12 * overlayRoot.s
                implicitHeight: celebText.implicitHeight + 4 * overlayRoot.s
                radius: 6 * overlayRoot.s
                color: "#FACC15"

                Text {
                    id: celebText
                    anchors.centerIn: parent
                    text: "★ " + engine.celebrationMessage
                    color: "#0F172A"
                    font.pixelSize: 9 * overlayRoot.s
                    font.bold: true
                }
            }

            // Crisp 88x64 pixel-art character with room background, desktop, mascot, and props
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

                // Floating hearts when petting the floor mascot
                Text {
                    visible: engine.mascotHappy
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 18 * overlayRoot.s
                    text: "♥  ♥"
                    color: "#EC4899"
                    font.pixelSize: 12 * overlayRoot.s
                    font.bold: true

                    SequentialAnimation on anchors.bottomMargin {
                        running: engine.mascotHappy
                        loops: Animation.Infinite
                        NumberAnimation { from: 16 * overlayRoot.s; to: 28 * overlayRoot.s; duration: 600 }
                        NumberAnimation { from: 28 * overlayRoot.s; to: 16 * overlayRoot.s; duration: 600 }
                    }
                }

                // Pixel confetti burst during celebrations
                Repeater {
                    model: engine.celebrating ? 8 : 0
                    delegate: Rectangle {
                        required property int index
                        width: 4 * overlayRoot.s
                        height: 4 * overlayRoot.s
                        radius: 1
                        color: ["#FACC15", "#38BDF8", "#EC4899", "#22C55E", "#F97316", "#A855F7", "#F43F5E", "#14B8A6"][index % 8]
                        x: (12 + index * 15) * overlayRoot.s
                        y: (8 + (index % 3) * 14) * overlayRoot.s

                        SequentialAnimation on y {
                            running: engine.celebrating
                            loops: Animation.Infinite
                            NumberAnimation { to: (68 + (index % 2) * 12) * overlayRoot.s; duration: 900 + index * 110 }
                            NumberAnimation { to: 6 * overlayRoot.s; duration: 0 }
                        }
                    }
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

            // Active Pomodoro countdown pill
            Rectangle {
                visible: engine.pomodoroRunning
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: pomoText.implicitWidth + 10 * overlayRoot.s
                implicitHeight: pomoText.implicitHeight + 4 * overlayRoot.s
                radius: 6 * overlayRoot.s
                color: engine.pomodoroOnBreak ? "#16A34A" : "#DC2626"

                Text {
                    id: pomoText
                    anchors.centerIn: parent
                    text: (engine.pomodoroOnBreak ? "☕ " : "⏱ ") + engine.pomodoroTimeText
                    color: "#FFFFFF"
                    font.family: "JetBrains Mono"
                    font.pixelSize: 9 * overlayRoot.s
                    font.bold: true
                }
            }
        }
    }
}
