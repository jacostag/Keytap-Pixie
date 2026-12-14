import QtQuick
import QtQuick.Layouts
import org.kde.layershell as LayerShell
import org.kde.keytap

Window {
    id: overlayRoot

    required property GamificationEngine engine

    SystemPalette { id: activePalette; colorGroup: SystemPalette.Active }
    SystemPalette { id: disabledPalette; colorGroup: SystemPalette.Disabled }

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
    visible: engine.effectiveOverlayVisible

    Rectangle {
        id: card
        implicitWidth: 152 * overlayRoot.s
        implicitHeight: contentCol.implicitHeight + 16 * overlayRoot.s
        radius: 10 * overlayRoot.s
        color: engine.hideCardBackground
            ? "transparent"
            : Qt.rgba(
                activePalette.window.r,
                activePalette.window.g,
                activePalette.window.b,
                engine.widgetOpacity
            )
        border.width: engine.hideCardBackground ? 0 : overlayRoot.s
        border.color: engine.celebrating
            ? "#FACC15"
            : (engine.speedTier === "overdrive"
                ? "#F67400"
                : Qt.rgba(
                    activePalette.windowText.r,
                    activePalette.windowText.g,
                    activePalette.windowText.b,
                    0.20
                ))

        // Smooth frame-synced Wayland LayerShell drag + mascot pet + double-click settings
        MouseArea {
            id: dragArea
            anchors.fill: parent
            enabled: !engine.widgetLocked
            acceptedButtons: Qt.LeftButton
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor

            property point pressLocalPos: Qt.point(0, 0)
            property bool didDrag: false
            property bool awaitingFrame: false

            Timer {
                id: frameFallbackTimer
                interval: 24
                repeat: false
                onTriggered: dragArea.awaitingFrame = false
            }

            Connections {
                target: overlayRoot
                function onFrameSwapped() {
                    if (dragArea.awaitingFrame) {
                        dragArea.awaitingFrame = false
                        frameFallbackTimer.stop()
                    }
                }
            }

            onPressed: function(mouse) {
                pressLocalPos = Qt.point(mouse.x, mouse.y)
                didDrag = false
                awaitingFrame = false
                frameFallbackTimer.stop()
            }

            onPositionChanged: function(mouse) {
                if (!pressed || awaitingFrame) {
                    return
                }
                const dx = mouse.x - pressLocalPos.x
                const dy = mouse.y - pressLocalPos.y
                if (!didDrag && Math.abs(dx) < 3 && Math.abs(dy) < 3) {
                    return
                }
                didDrag = true

                const screenW = overlayRoot.screen ? overlayRoot.screen.width : Screen.width
                const screenH = overlayRoot.screen ? overlayRoot.screen.height : Screen.height
                const maxRight = Math.max(8, screenW - overlayRoot.width - 8)
                const maxBottom = Math.max(8, screenH - overlayRoot.height - 8)

                const nextRight = Math.max(8, Math.min(maxRight, Math.round(engine.widgetMarginRight - dx)))
                const nextBottom = Math.max(8, Math.min(maxBottom, Math.round(engine.widgetMarginBottom - dy)))

                if (nextRight !== engine.widgetMarginRight || nextBottom !== engine.widgetMarginBottom) {
                    awaitingFrame = true
                    frameFallbackTimer.restart()
                    engine.setWidgetMargins(nextRight, nextBottom)
                }
            }

            onReleased: function(mouse) {
                awaitingFrame = false
                frameFallbackTimer.stop()
                if (didDrag) {
                    engine.saveWidgetPosition()
                } else {
                    const pt = sceneItem.mapFromItem(card, mouse.x, mouse.y)
                    const unit = sceneItem.width / 88
                    const zone = engine.hitTestScene(pt.x / unit, pt.y / unit)
                    if (zone === "mascot") {
                        engine.petMascot()
                    } else if (zone !== "") {
                        engine.interactDeskProp(zone)
                    }
                }
            }

            onCanceled: {
                awaitingFrame = false
                frameFallbackTimer.stop()
                if (didDrag) {
                    engine.saveWidgetPosition()
                }
            }

            onDoubleClicked: {
                engine.requestShowCompanion()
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
                id: sceneItem
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 132 * overlayRoot.s
                Layout.preferredHeight: 96 * overlayRoot.s
                implicitWidth: 132 * overlayRoot.s
                implicitHeight: 96 * overlayRoot.s

                AnimatedSprite {
                    id: workerSprite
                    anchors.fill: parent
                    source: "image://keytap/row/" + engine.speedTierRow + "?" + engine.spriteRevision
                    frameWidth: 264
                    frameHeight: 192
                    frameCount: 4
                    frameY: 0
                    frameRate: engine.animationFps
                    smooth: false
                    interpolate: false
                    running: true
                }

                // Roaming floor mascot (smoothly walks from one side to the other when enabled)
                Item {
                    id: roamingMascot
                    visible: engine.mascotRoaming && engine.equippedMascotId !== "none"
                    width: 48 * overlayRoot.s
                    height: 30 * overlayRoot.s
                    y: parent.height - height - 2 * overlayRoot.s
                    x: 2 * overlayRoot.s
                    property bool facingRight: true

                    transform: Scale {
                        origin.x: roamingMascot.width / 2
                        xScale: roamingMascot.facingRight ? -1 : 1
                    }

                    AnimatedSprite {
                        anchors.fill: parent
                        source: roamingMascot.visible ? ("image://keytap/mascot?" + engine.spriteRevision) : ""
                        frameWidth: 96
                        frameHeight: 60
                        frameCount: 4
                        frameRate: 5
                        smooth: false
                        interpolate: false
                        running: roamingMascot.visible
                    }

                    SequentialAnimation {
                        running: roamingMascot.visible
                        loops: Animation.Infinite
                        ScriptAction { script: roamingMascot.facingRight = true }
                        PauseAnimation { duration: 1400 }
                        NumberAnimation {
                            target: roamingMascot
                            property: "x"
                            from: 2 * overlayRoot.s
                            to: 82 * overlayRoot.s
                            duration: 4200
                            easing.type: Easing.InOutSine
                        }
                        ScriptAction { script: roamingMascot.facingRight = false }
                        PauseAnimation { duration: 1400 }
                        NumberAnimation {
                            target: roamingMascot
                            property: "x"
                            from: 82 * overlayRoot.s
                            to: 2 * overlayRoot.s
                            duration: 4200
                            easing.type: Easing.InOutSine
                        }
                    }
                }

                // Floating hearts when petting the floor mascot
                Text {
                    visible: engine.mascotHappy
                    x: roamingMascot.visible
                        ? (roamingMascot.x + (roamingMascot.width - width) / 2)
                        : ((parent.width - width) / 2)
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

                // Floating steam burst when clicking the coffee mug
                Text {
                    visible: engine.steamBoostActive
                    x: (engine.mugRect.x + engine.mugRect.width / 2) * (sceneItem.width / 88) - width / 2
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 38 * overlayRoot.s
                    text: "♨"
                    color: "#E2E8F0"
                    font.pixelSize: 13 * overlayRoot.s
                    font.bold: true

                    SequentialAnimation on anchors.bottomMargin {
                        running: engine.steamBoostActive
                        loops: Animation.Infinite
                        NumberAnimation { from: 36 * overlayRoot.s; to: 52 * overlayRoot.s; duration: 700 }
                        NumberAnimation { from: 52 * overlayRoot.s; to: 36 * overlayRoot.s; duration: 0 }
                    }
                }

                // Floating sparkle centered directly on top of the clicked accessory or room item
                Text {
                    id: propSparkle
                    visible: engine.propSparkleActive && engine.propSparkleRect.width > 0
                    readonly property real unit: sceneItem.width / 88
                    readonly property real baseY: Math.max(
                        6 * overlayRoot.s,
                        engine.propSparkleRect.y * unit - height + 2 * overlayRoot.s
                    )
                    property real floatOffset: 0
                    onVisibleChanged: if (!visible) floatOffset = 0
                    x: Math.max(0, Math.min(
                        sceneItem.width - width,
                        (engine.propSparkleRect.x + engine.propSparkleRect.width / 2) * unit - width / 2
                    ))
                    y: Math.max(0, baseY - floatOffset)
                    text: "✦ ✧"
                    color: "#FACC15"
                    font.pixelSize: 11 * overlayRoot.s
                    font.bold: true

                    SequentialAnimation on floatOffset {
                        running: propSparkle.visible
                        loops: Animation.Infinite
                        NumberAnimation { from: 0; to: 8 * overlayRoot.s; duration: 600 }
                        NumberAnimation { from: 8 * overlayRoot.s; to: 0; duration: 600 }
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

            // Always-visible tabular keystroke counter (toggleable & color-customizable in Settings)
            Text {
                visible: engine.showKeystrokes
                Layout.alignment: Qt.AlignHCenter
                text: engine.todayKeystrokes.toLocaleString(Qt.locale(), 'f', 0)
                color: engine.counterColorHex !== "" ? engine.counterColorHex : activePalette.windowText
                font.family: "JetBrains Mono"
                font.pixelSize: 13 * overlayRoot.s
                font.weight: Font.DemiBold
                font.features: ({ "tnum": 1 })
            }

            Text {
                visible: engine.showStatus
                Layout.alignment: Qt.AlignHCenter
                text: engine.speedTierLabel + (engine.comboMultiplier > 1.0
                    ? " · " + engine.comboMultiplier.toFixed(1) + "x"
                    : "")
                color: engine.statusColorHex !== "" ? engine.statusColorHex : disabledPalette.windowText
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
