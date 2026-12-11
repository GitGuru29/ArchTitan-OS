import QtQuick
import ArchTitan.TitanUI

Rectangle {
    id: root
    radius: 20
    color: TitanTheme.bg0
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.08)

    // Subtle top highlight for depth (consistent "panel" recipe).
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 1
        height: parent.radius
        radius: Math.max(0, parent.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1,1,1,0.04) }
            GradientStop { position: 1.0; color: "transparent" }
        }
        clip: true
    }
}
