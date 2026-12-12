import QtQuick
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

Slider {
    id: root
    property color trackColor: TitanTheme.bgTrack
    property color fillColor:  TitanTheme.accent

    implicitHeight: 22

    background: Item {
        implicitHeight: 22

        // Recessed glass track
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width; height: 6; radius: 3
            color: root.trackColor
            border.width: 1
            border.color: TitanTheme.borderCard
        }

        // Luminous gradient fill
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: root.visualPosition * parent.width
            height: 6; radius: 3
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: root.fillColor }
                GradientStop { position: 1.0; color: TitanTheme.lighter(root.fillColor, 1.18) }
            }
        }
    }

    handle: Rectangle {
        x: root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: 17; height: 17; radius: 9
        color: TitanTheme.textHigh
        border.width: 2
        border.color: root.fillColor

        scale: root.pressed ? 1.12 : 1.0
        Behavior on scale { NumberAnimation { duration: TitanTheme.durFast } }
    }
}
