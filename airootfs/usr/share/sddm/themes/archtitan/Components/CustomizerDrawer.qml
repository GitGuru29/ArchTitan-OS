import QtQuick
import QtQuick.Controls

Rectangle {
    id: drawerRoot
    width: 360
    height: 480
    radius: 16
    color: tdlMantle
    border.width: 1
    border.color: tdlSurface0
    clip: true

    property string currentRingMode: "music"
    property color currentAccent: "#FFFFFF"
    property bool is24HourClock: true
    property bool simulateMusic: false

    // ── TDL 3.0 tokens — ArchTitan Signature (Obsidian-Indigo + Electric Violet)
    // SDDM is pre-login, so the shipped flagship palette is inlined here;
    // colour-lint keeps these on-palette with every other surface.
    readonly property color tdlCrust   : "#0B0A18"
    readonly property color tdlMantle  : "#111022"
    readonly property color tdlBase    : "#16142B"
    readonly property color tdlSurface0: "#221F3E"
    readonly property color tdlTextHigh: "#F5F3FF"
    readonly property color tdlTextMid : "#C4B5FD"
    readonly property color tdlTextLow : "#94A3B8"
    readonly property color tdlAccent  : "#8555F5"

    signal ringModeChanged(string mode)
    signal accentColorChanged(color col)
    signal clockFormatChanged(bool is24h)
    signal simulateMusicToggled(bool active)
    signal closeRequested()

    Column {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 18

        // Header
        Item {
            width: parent.width
            height: 20

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "CUSTOMIZE SDDM"
                color: tdlTextHigh
                font.pixelSize: 13
                font.weight: Font.Bold
                font.letterSpacing: 2
                font.family: "JetBrainsMono Nerd Font"
            }

            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "✕"
                color: tdlTextLow
                font.pixelSize: 15
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: drawerRoot.closeRequested()
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: tdlSurface0 }

        // 1. Ring Lighting Mode
        Column {
            width: parent.width
            spacing: 8

            Text {
                text: "RING LIGHTING EFFECT"
                color: tdlTextLow
                font.pixelSize: 10
                font.weight: Font.DemiBold
                font.letterSpacing: 1.5
                font.family: "JetBrainsMono Nerd Font"
            }

            Grid {
                columns: 2
                spacing: 6
                width: parent.width

                ModeButton {
                    text: "Music RGB (Auto)"
                    modeKey: "music"
                    selected: drawerRoot.currentRingMode === "music"
                    onSelectedTriggered: drawerRoot.ringModeChanged("music")
                }
                ModeButton {
                    text: "Always RGB"
                    modeKey: "rgb"
                    selected: drawerRoot.currentRingMode === "rgb"
                    onSelectedTriggered: drawerRoot.ringModeChanged("rgb")
                }
                ModeButton {
                    text: "Solid White"
                    modeKey: "monochrome"
                    selected: drawerRoot.currentRingMode === "monochrome"
                    onSelectedTriggered: drawerRoot.ringModeChanged("monochrome")
                }
                ModeButton {
                    text: "Custom Accent"
                    modeKey: "accent"
                    selected: drawerRoot.currentRingMode === "accent"
                    onSelectedTriggered: drawerRoot.ringModeChanged("accent")
                }
            }
        }

        // 2. Custom Color Palette
        Column {
            width: parent.width
            spacing: 8
            visible: drawerRoot.currentRingMode === "accent"

            Text {
                text: "ACCENT PALETTE"
                color: tdlTextLow
                font.pixelSize: 10
                font.weight: Font.DemiBold
                font.letterSpacing: 1.5
                font.family: "JetBrainsMono Nerd Font"
            }

            Row {
                spacing: 10
                ColorDot { dotColor: "#FFFFFF" }  // tdl-allow: ring accent preset
                ColorDot { dotColor: "#00F0FF" } // tdl-allow: ring accent preset
                ColorDot { dotColor: "#CBA6F7" } // tdl-allow: ring accent preset
                ColorDot { dotColor: "#00FF9F" } // tdl-allow: ring accent preset
                ColorDot { dotColor: "#FF0055" } // tdl-allow: ring accent preset
                ColorDot { dotColor: "#FFB800" } // tdl-allow: ring accent preset
            }
        }

        // 3. Music Test Simulation Toggle
        Column {
            width: parent.width
            spacing: 8

            Row {
                width: parent.width
                spacing: 12

                Column {
                    width: parent.width - 60
                    Text {
                        text: "Simulate Music State"
                        color: tdlTextHigh
                        font.pixelSize: 12
                        font.weight: Font.Medium
                    }
                    Text {
                        text: "Preview RGB pulse animation"
                        color: tdlTextLow
                        font.pixelSize: 10
                    }
                }

                Switch {
                    id: musicSwitch
                    checked: drawerRoot.simulateMusic
                    onToggled: drawerRoot.simulateMusicToggled(checked)
                }
            }
        }

        // 4. Clock format toggle
        Column {
            width: parent.width
            spacing: 8

            Row {
                width: parent.width
                spacing: 12

                Column {
                    width: parent.width - 60
                    Text {
                        text: "24-Hour Clock"
                        color: tdlTextHigh
                        font.pixelSize: 12
                        font.weight: Font.Medium
                    }
                    Text {
                        text: "Toggle 24h or 12h roller format"
                        color: tdlTextLow
                        font.pixelSize: 10
                    }
                }

                Switch {
                    checked: drawerRoot.is24HourClock
                    onToggled: drawerRoot.clockFormatChanged(checked)
                }
            }
        }

        Item { height: 6 }

        // Done / Close button
        Button {
            width: parent.width
            height: 38
            text: "APPLY & CLOSE"
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.5
            font.family: "JetBrainsMono Nerd Font"

            contentItem: Text {
                text: "APPLY & CLOSE"
                color: tdlCrust
                font: parent.font
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 6
                color: parent.pressed
                       ? Qt.darker(tdlAccent, 1.15)
                       : (parent.hovered ? Qt.lighter(tdlAccent, 1.10) : tdlAccent)
            }

            onClicked: drawerRoot.closeRequested()
        }
    }

    // Mode button component
    component ModeButton: Rectangle {
        property string text: ""
        property string modeKey: ""
        property bool selected: false
        signal selectedTriggered()

        width: 154
        height: 34
        radius: 6
        color: selected ? tdlSurface0 : (btnMouse.containsMouse ? tdlBase : tdlMantle)
        border.width: 1
        border.color: selected ? tdlAccent : tdlSurface0

        Text {
            anchors.centerIn: parent
            text: parent.text
            color: selected ? tdlTextHigh : tdlTextMid
            font.pixelSize: 11
            font.weight: selected ? Font.Bold : Font.Normal
        }

        MouseArea {
            id: btnMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: selectedTriggered()
        }
    }

    // Color swatch component
    component ColorDot: Rectangle {
        property color dotColor: "#FFFFFF"
        width: 24
        height: 24
        radius: 12
        color: dotColor
        border.width: (drawerRoot.currentAccent === dotColor) ? 2 : 0
        border.color: tdlTextHigh

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: drawerRoot.accentColorChanged(dotColor)
        }
    }
}
