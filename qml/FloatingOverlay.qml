import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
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

        // Right-click context menu on the overlay (subtle Kirigami style, KDE accent border)
        QQC2.Menu {
            id: overlayMenu
            z: 100
            popupType: QQC2.Popup.Window
            readonly property color accentColor: Kirigami.Theme.highlightColor
            implicitWidth: 196
            padding: 4

            background: Rectangle {
                radius: 8
                color: activePalette.window
                border.width: 1
                border.color: Qt.rgba(overlayMenu.accentColor.r, overlayMenu.accentColor.g, overlayMenu.accentColor.b, 0.7)
            }

            component StatusMenuItem: QQC2.MenuItem {
                id: item
                background: Rectangle {
                    radius: 5
                    color: item.highlighted
                        ? Qt.rgba(overlayMenu.accentColor.r, overlayMenu.accentColor.g, overlayMenu.accentColor.b, 0.20)
                        : "transparent"
                }
                contentItem: RowLayout {
                    spacing: 8
                    Kirigami.Icon {
                        source: item.icon.name
                        Layout.preferredWidth: 14
                        Layout.preferredHeight: 14
                        color: item.checked ? overlayMenu.accentColor : activePalette.windowText
                    }
                    Text {
                        text: item.text
                        color: activePalette.windowText
                        font: item.font
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                    Text {
                        visible: item.checkable && item.checked
                        text: "✓"
                        color: overlayMenu.accentColor
                        font.bold: true
                    }
                }
            }

            StatusMenuItem {
                icon.name: engine.pomodoroRunning ? "media-playback-pause" : "chronometer"
                text: engine.pomodoroRunning
                    ? (engine.pomodoroOnBreak ? qsTr("Pause Break (%1)").arg(engine.pomodoroTimeText) : qsTr("Pause Pomodoro (%1)").arg(engine.pomodoroTimeText))
                    : qsTr("Start Pomodoro")
                onTriggered: engine.togglePomodoro()
            }
            StatusMenuItem {
                icon.name: engine.dndPaused ? "notifications" : "notifications-disabled"
                text: engine.dndPaused ? qsTr("Resume (Turn off DND)") : qsTr("Do Not Disturb")
                checkable: true
                checked: engine.dndPaused
                onTriggered: engine.dndPaused = !engine.dndPaused
            }
            StatusMenuItem {
                icon.name: engine.widgetLocked ? "object-unlocked" : "object-locked"
                text: qsTr("Lock Position")
                checkable: true
                checked: engine.widgetLocked
                onTriggered: engine.widgetLocked = !engine.widgetLocked
            }
            StatusMenuItem {
                icon.name: "view-hidden"
                text: qsTr("Hide Widget")
                onTriggered: engine.overlayVisible = false
            }
            StatusMenuItem {
                icon.name: "configure"
                text: qsTr("Open Companion…")
                onTriggered: engine.requestShowCompanion()
            }
        }

        // Smooth frame-synced Wayland LayerShell drag + mascot pet + double-click settings
        MouseArea {
            id: dragArea
            anchors.fill: parent
            enabled: !engine.widgetLocked
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            cursorShape: pressed
                ? Qt.ClosedHandCursor
                : (hoveredZone !== "" ? Qt.PointingHandCursor : Qt.OpenHandCursor)

            property point pressLocalPos: Qt.point(0, 0)
            property bool didDrag: false
            property bool awaitingFrame: false
            property string hoveredZone: ""

            function hitTestAt(cardX, cardY) {
                const pt = sceneItem.mapFromItem(card, cardX, cardY)
                if (roamingMascot.visible
                        && pt.x >= roamingMascot.x && pt.x <= roamingMascot.x + roamingMascot.width
                        && pt.y >= roamingMascot.y && pt.y <= roamingMascot.y + roamingMascot.height) {
                    return "mascot"
                }
                const unit = sceneItem.width / 88
                return engine.hitTestScene(pt.x / unit, pt.y / unit)
            }

            QQC2.ToolTip {
                visible: dragArea.containsMouse && !dragArea.pressed && dragArea.hoveredZone !== ""
                delay: 300
                padding: 4 * overlayRoot.s
                background: Rectangle {
                    color: Qt.rgba(activePalette.window.r, activePalette.window.g, activePalette.window.b, 0.9)
                    radius: 10 * overlayRoot.s
                    border.width: 1
                    border.color: Qt.rgba(0.98, 0.80, 0.08, 0.6)
                }
                contentItem: Text {
                    text: "★"
                    color: "#FACC15"
                    font.pixelSize: 11 * overlayRoot.s
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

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
                if (mouse.button === Qt.RightButton) {
                    const menuW = overlayMenu.implicitWidth
                    const menuH = overlayMenu.implicitHeight > 0 ? overlayMenu.implicitHeight : 180
                    const maxMenuX = card.width + engine.widgetMarginRight - menuW - 4
                    const menuX = Math.min(mouse.x + 8, maxMenuX)
                    overlayMenu.popup(card, menuX, -menuH - 4)
                    return
                }
                pressLocalPos = Qt.point(mouse.x, mouse.y)
                didDrag = false
                awaitingFrame = false
                frameFallbackTimer.stop()
            }

            onPositionChanged: function(mouse) {
                if (!pressed) {
                    hoveredZone = hitTestAt(mouse.x, mouse.y)
                    return
                }
                if (awaitingFrame) {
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
                if (mouse.button === Qt.RightButton) {
                    return
                }
                awaitingFrame = false
                frameFallbackTimer.stop()
                if (didDrag) {
                    engine.saveWidgetPosition()
                } else {
                    const zone = hitTestAt(mouse.x, mouse.y)
                    if (zone === "mascot") {
                        engine.petMascot()
                    } else if (zone !== "") {
                        engine.interactDeskProp(zone)
                    }
                }
            }

            onExited: hoveredZone = ""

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

                // State-reactive roaming mascot (cats roam along top of the desk; floor mascots roam the floor; Fish in Globe stays stationary on desk)
                Item {
                    id: roamingMascot
                    visible: engine.mascotRoaming && engine.mascotCanRoam
                    readonly property real unit: sceneItem.width / 88
                    readonly property bool hasSideBg: engine.equippedBackgroundId !== "" && engine.equippedBackgroundId !== "none"
                    readonly property real deskMinX: (hasSideBg ? 26 : 14) * unit - 10 * overlayRoot.s
                    readonly property real deskMaxX: Math.min(sceneItem.width - width - 2 * overlayRoot.s, (hasSideBg ? 84 : 72) * unit - width + 10 * overlayRoot.s)
                    readonly property real minX: engine.mascotOnDesktop ? Math.max(0, deskMinX) : 2 * overlayRoot.s
                    readonly property real maxX: engine.mascotOnDesktop ? Math.max(minX + 8 * overlayRoot.s, deskMaxX) : 82 * overlayRoot.s
                    readonly property bool isSnoozing: engine.speedTierRow === 6
                    readonly property int walkDuration: engine.speedTierRow === 3 ? 1700
                        : (engine.speedTierRow === 2 ? 2500
                        : (engine.speedTierRow === 1 ? 3300 : 4400))
                    readonly property int pauseDuration: engine.speedTierRow === 3 ? 350
                        : (engine.speedTierRow === 2 ? 750 : 1400)
                    readonly property double roamFps: isSnoozing ? 2.0
                        : (engine.speedTierRow === 3 ? 9.5
                        : (engine.speedTierRow === 2 ? 7.0
                        : (engine.speedTierRow === 1 ? 5.5 : 4.0)))
                    width: 48 * overlayRoot.s
                    height: 30 * overlayRoot.s
                    y: engine.mascotOnDesktop
                        ? Math.round(41.5 * unit - height)
                        : (parent.height - height - 2 * overlayRoot.s)
                    x: minX
                    property bool facingRight: true

                    transform: Scale {
                        origin.x: roamingMascot.width / 2
                        xScale: roamingMascot.facingRight ? -1 : 1
                    }

                    AnimatedSprite {
                        anchors.fill: parent
                        source: roamingMascot.visible
                            ? ("image://keytap/mascot/" + engine.speedTierRow + "?" + engine.spriteRevision)
                            : ""
                        frameWidth: 96
                        frameHeight: 60
                        frameCount: 4
                        frameRate: roamingMascot.roamFps
                        smooth: false
                        interpolate: false
                        running: roamingMascot.visible
                    }

                    SequentialAnimation {
                        running: roamingMascot.visible && !roamingMascot.isSnoozing
                        loops: Animation.Infinite
                        ScriptAction { script: roamingMascot.facingRight = true }
                        PauseAnimation { duration: roamingMascot.pauseDuration }
                        NumberAnimation {
                            target: roamingMascot
                            property: "x"
                            from: roamingMascot.minX
                            to: roamingMascot.maxX
                            duration: roamingMascot.walkDuration
                            easing.type: Easing.InOutSine
                        }
                        ScriptAction { script: roamingMascot.facingRight = false }
                        PauseAnimation { duration: roamingMascot.pauseDuration }
                        NumberAnimation {
                            target: roamingMascot
                            property: "x"
                            from: roamingMascot.maxX
                            to: roamingMascot.minX
                            duration: roamingMascot.walkDuration
                            easing.type: Easing.InOutSine
                        }
                    }
                }

                // Floating hearts when petting the mascot (tracks roaming, desktop cats/fishbowl, or floor mascots)
                Text {
                    id: mascotHearts
                    visible: engine.mascotHappy
                    readonly property real unit: sceneItem.width / 88
                    readonly property real baseY: roamingMascot.visible
                        ? Math.max(6 * overlayRoot.s, roamingMascot.y + 4 * overlayRoot.s - height)
                        : (engine.mascotRect.width > 0
                            ? Math.max(6 * overlayRoot.s, engine.mascotRect.y * unit - height + 2 * overlayRoot.s)
                            : (sceneItem.height - 28 * overlayRoot.s))
                    property real floatOffset: 0
                    onVisibleChanged: if (!visible) floatOffset = 0
                    x: Math.max(0, Math.min(
                        sceneItem.width - width,
                        roamingMascot.visible
                            ? (roamingMascot.x + (roamingMascot.width - width) / 2)
                            : (engine.mascotRect.width > 0
                                ? ((engine.mascotRect.x + engine.mascotRect.width / 2) * unit - width / 2)
                                : ((parent.width - width) / 2))
                    ))
                    y: Math.max(0, baseY - floatOffset)
                    text: "♥  ♥"
                    color: "#EC4899"
                    font.pixelSize: 12 * overlayRoot.s
                    font.bold: true

                    SequentialAnimation on floatOffset {
                        running: mascotHearts.visible
                        loops: Animation.Infinite
                        NumberAnimation { from: 0; to: 10 * overlayRoot.s; duration: 600 }
                        NumberAnimation { from: 10 * overlayRoot.s; to: 0; duration: 600 }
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

        // Small fade-in quick-action hover pill (Pomodoro / DND / Settings)
        Row {
            id: hoverPill
            z: 10
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 4 * overlayRoot.s
            spacing: 2 * overlayRoot.s
            visible: !engine.widgetLocked
            opacity: (dragArea.containsMouse || pillHover.hovered) ? 0.92 : 0.0
            Behavior on opacity { NumberAnimation { duration: 140 } }
            HoverHandler { id: pillHover }

            Repeater {
                model: [
                    { iconName: engine.pomodoroRunning ? "media-playback-pause" : "chronometer", act: "pomo" },
                    { iconName: engine.dndPaused ? "notifications" : "notifications-disabled",   act: "dnd" },
                    { iconName: "configure",                                                     act: "settings" }
                ]
                delegate: Rectangle {
                    required property var modelData
                    width: 16 * overlayRoot.s
                    height: 16 * overlayRoot.s
                    radius: 8 * overlayRoot.s
                    color: Qt.rgba(activePalette.window.r, activePalette.window.g, activePalette.window.b, 0.85)
                    border.width: 1
                    border.color: Qt.rgba(activePalette.windowText.r, activePalette.windowText.g, activePalette.windowText.b, 0.25)

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 10 * overlayRoot.s
                        height: 10 * overlayRoot.s
                        source: modelData.iconName
                        color: activePalette.windowText
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (modelData.act === "pomo") engine.togglePomodoro()
                            else if (modelData.act === "dnd") engine.dndPaused = !engine.dndPaused
                            else engine.requestShowCompanion()
                        }
                    }
                }
            }
        }
    }
}
