import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import ArchTitan.Media 1.0
import ArchTitan.TitanUI

Window {
    id: root
    title: "titan-media-controls"
    width: 460
    height: 220
    color: "transparent"
    visible: false

    property bool isOpen: false
    readonly property bool hasPlayer: Mpris && Mpris.hasMedia
    readonly property color accent: TitanTheme.accent
    readonly property real p: (Mpris && Mpris.length > 0) ? Math.max(0, Math.min(1, Mpris.progress)) : 0

    function openPanel() { root.visible = true; root.isOpen = true; root.requestActivate(); focusItem.forceActiveFocus() }
    function closePanel() { root.isOpen = false; root.visible = false }
    function togglePanel() { if (root.visible) closePanel(); else openPanel() }

    Item {
        id: focusItem
        anchors.fill: parent
        focus: true
        Keys.onEscapePressed: root.closePanel()
        Keys.onSpacePressed: if (Mpris) Mpris.playPause()
        Keys.onLeftPressed: if (Mpris && Mpris.length > 0) Mpris.seek(Math.max(0, root.p - 0.05))
        Keys.onRightPressed: if (Mpris && Mpris.length > 0) Mpris.seek(Math.min(1, root.p + 0.05))
    }

    // Surface
    Rectangle {
        id: panel
        anchors.fill: parent
        anchors.margins: 6
        radius: 22
        color: TitanTheme.alphaColor(TitanTheme.bg0, (typeof AppearanceSettings !== "undefined" && AppearanceSettings.glassmorphism !== false) ? 0.94 : 0.98)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.08)
        clip: true

        // Ambient art tint (subtle, supports recognition without noise).
        Image {
            anchors.fill: parent
            source: (Mpris && Mpris.artUrl) ? Mpris.artUrl : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
            opacity: 0.10
            visible: status === Image.Ready && root.hasPlayer
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1,1,1,0.03) }
                GradientStop { position: 1.0; color: Qt.rgba(0,0,0,0.10) }
            }
        }

        // ── No player (clear empty state) ─────────────────────────────────
        ColumnLayout {
            anchors.centerIn: parent
            visible: !root.hasPlayer
            spacing: 8

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "󰝚"
                font.family: "Symbols Nerd Font"
                font.pixelSize: 34
                color: TitanTheme.textLow
                opacity: 0.55
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "No media playing"
                font.family: "Inter, sans-serif"
                font.pixelSize: 16
                font.weight: Font.DemiBold
                color: TitanTheme.textHigh
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Play something to see controls here"
                font.family: "Inter, sans-serif"
                font.pixelSize: 11
                color: TitanTheme.textLow
            }
        }

        // ── Player layout (hierarchy: art -> title/artist -> progress -> controls)
        RowLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 16
            visible: root.hasPlayer

            // Album art (primary visual anchor)
            Rectangle {
                Layout.preferredWidth: 148
                Layout.preferredHeight: 148
                Layout.alignment: Qt.AlignVCenter
                radius: 16
                color: Qt.rgba(1, 1, 1, 0.05)
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.06)
                clip: true

                Image {
                    id: art
                    anchors.fill: parent
                    source: Mpris ? Mpris.artUrl : ""
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: false
                    smooth: true
                    visible: status === Image.Ready
                }
                Rectangle {
                    anchors.fill: parent
                    visible: art.visible
                    gradient: Gradient {
                        GradientStop { position: 0.6; color: "transparent" }
                        GradientStop { position: 1.0; color: Qt.rgba(0,0,0,0.25) }
                    }
                }
                Text {
                    anchors.centerIn: parent
                    visible: !art.visible
                    text: "󰎈"
                    font.family: "Symbols Nerd Font"
                    font.pixelSize: 42
                    color: TitanTheme.textLow
                    opacity: 0.55
                }
            }

            // Right side
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Source label (secondary)
                Text {
                    Layout.fillWidth: true
                    text: (Mpris && Mpris.playerName) ? Mpris.playerName : "Now playing"
                    font.family: "Inter, sans-serif"
                    font.pixelSize: 10
                    font.weight: Font.Medium
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    color: TitanTheme.textLow
                    elide: Text.ElideRight
                }

                Item { Layout.preferredHeight: 6 }

                // Title (primary)
                Text {
                    Layout.fillWidth: true
                    text: Mpris ? (Mpris.title || "Unknown title") : ""
                    font.family: "Inter, sans-serif"
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    color: TitanTheme.textHigh
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }
                Item { Layout.preferredHeight: 2 }
                // Artist (secondary)
                Text {
                    Layout.fillWidth: true
                    text: Mpris ? (Mpris.artist || "Unknown artist") : ""
                    font.family: "Inter, sans-serif"
                    font.pixelSize: 12
                    color: TitanTheme.textMid
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }

                Item { Layout.fillHeight: true; Layout.minimumHeight: 10 }

                // Progress (clear affordance: thicker track, larger hit target)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Item {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 16

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            height: 5
                            radius: 3
                            color: Qt.rgba(1, 1, 1, 0.10)

                            Rectangle {
                                width: parent.width * root.p
                                height: parent.height
                                radius: 3
                                color: root.accent
                                Behavior on width { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                            }

                            // Thumb (feedback)
                            Rectangle {
                                width: 10; height: 10; radius: 5
                                x: Math.max(0, Math.min(parent.width - width, parent.width * root.p - width / 2))
                                anchors.verticalCenter: parent.verticalCenter
                                color: root.accent
                                visible: seekArea.containsMouse || seekArea.pressed
                            }
                        }

                        MouseArea {
                            id: seekArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: (mouse) => { if (Mpris && Mpris.length > 0) Mpris.seek(Math.max(0, Math.min(1, mouse.x / width))) }
                            onPositionChanged: (mouse) => { if (pressed && Mpris && Mpris.length > 0) Mpris.seek(Math.max(0, Math.min(1, mouse.x / width))) }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: Mpris ? Mpris.positionText : "0:00"
                            font.family: "JetBrainsMono Nerd Font, monospace"
                            font.pixelSize: 10
                            color: TitanTheme.textLow
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: Mpris ? Mpris.lengthText : "0:00"
                            font.family: "JetBrainsMono Nerd Font, monospace"
                            font.pixelSize: 10
                            color: TitanTheme.textLow
                        }
                    }
                }

                Item { Layout.preferredHeight: 6 }

                // Subtle animated visualizer (gives "live" feedback when playing).
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 18
                    opacity: (Mpris && Mpris.isPlaying) ? 0.85 : 0.20
                    Behavior on opacity { NumberAnimation { duration: 200 } }

                    Row {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        spacing: 3
                        Repeater {
                            model: 32
                            delegate: Rectangle {
                                width: 3
                                radius: 1.5
                                height: 3
                                color: root.accent

                                SequentialAnimation on height {
                                    running: root.visible
                                    loops: Animation.Infinite
                                    NumberAnimation { to: (Mpris && Mpris.isPlaying) ? (4 + ((index * 7) % 12)) : (2 + (index % 2)); duration: 220 + (index % 7) * 35; easing.type: Easing.InOutSine }
                                    NumberAnimation { to: (Mpris && Mpris.isPlaying) ? (3 + ((index * 3) % 7))  : 2; duration: 200 + (index % 5) * 40; easing.type: Easing.InOutSine }
                                    NumberAnimation { to: (Mpris && Mpris.isPlaying) ? (5 + ((index * 5) % 11)) : (2 + ((index+1) % 2)); duration: 240 + (index % 6) * 30; easing.type: Easing.InOutSine }
                                }
                            }
                        }
                    }
                }

                Item { Layout.preferredHeight: 6 }

                // Transport controls (grouped, consistent size, clear primary action)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    // Shuffle (secondary)
                    ControlIcon {
                        icon: "󰒟"
                        active: Mpris && Mpris.shuffle
                        onClicked: if (Mpris) Mpris.toggleShuffle()
                    }

                    Item { Layout.fillWidth: true }

                    ControlIcon { icon: "󰒮"; size: 20; onClicked: if (Mpris) Mpris.previous() }

                    // Primary action
                    Rectangle {
                        width: 44; height: 44; radius: 22
                        color: playArea.containsMouse
                               ? Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.24)
                               : Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.14)
                        border.width: 1
                        border.color: Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.30)
                        scale: playArea.pressed ? 0.96 : 1.0
                        Behavior on color { ColorAnimation { duration: 100 } }
                        Behavior on scale { NumberAnimation { duration: 80 } }

                        Text {
                            anchors.centerIn: parent
                            anchors.horizontalCenterOffset: (Mpris && Mpris.isPlaying) ? 0 : 1
                            text: (Mpris && Mpris.isPlaying) ? "󰏤" : "󰐊"
                            font.family: "Symbols Nerd Font"
                            font.pixelSize: 20
                            color: root.accent
                        }
                        MouseArea { id: playArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: if (Mpris) Mpris.playPause() }
                    }

                    ControlIcon { icon: "󰒭"; size: 20; onClicked: if (Mpris) Mpris.next() }

                    Item { Layout.fillWidth: true }

                    // Loop (secondary)
                    ControlIcon {
                        icon: (Mpris && Mpris.loopStatus === "Track") ? "󰑘" : "󰑖"
                        active: Mpris && Mpris.loopStatus !== "None"
                        onClicked: if (Mpris) Mpris.cycleLoop()
                    }
                }
            }
        }
    }

    // Reusable small control button (consistent hit target / feedback).
    component ControlIcon: Rectangle {
        id: ctrl
        property string icon: ""
        property bool active: false
        property int size: 16
        signal clicked()
        width: 34; height: 34; radius: 10
        color: ma.containsMouse ? Qt.rgba(1,1,1,0.08) : "transparent"
        Behavior on color { ColorAnimation { duration: 100 } }

        Text {
            anchors.centerIn: parent
            text: ctrl.icon
            font.family: "Symbols Nerd Font"
            font.pixelSize: ctrl.size
            color: ctrl.active ? root.accent : (ma.containsMouse ? TitanTheme.textHigh : TitanTheme.textMid)
        }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.clicked() }
    }
}
