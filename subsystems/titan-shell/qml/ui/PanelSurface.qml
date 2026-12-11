import QtQuick
import ArchTitan.TitanUI

// Unified panel surface recipe. Use as the base container for shell panels.
Rectangle {
    id: root
    property bool accentBorder: false
    property real fillAlpha: 0.94
    property color tint: TitanTheme.bg0

    radius: 20
    color: Qt.rgba(tint.r, tint.g, tint.b, fillAlpha)
    border.width: 1
    border.color: accentBorder
        ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.28)
        : Qt.rgba(1, 1, 1, 0.08)

    // Subtle top highlight for depth.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 1
        height: Math.min(parent.height * 0.45, 120)
        radius: Math.max(0, parent.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1,1,1,0.05) }
            GradientStop { position: 1.0; color: "transparent" }
        }
        clip: true
    }
}
