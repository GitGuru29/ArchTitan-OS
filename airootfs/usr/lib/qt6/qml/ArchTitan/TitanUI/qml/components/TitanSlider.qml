import QtQuick
import ArchTitan.TitanUI

/* TitanSlider — pill track with accent fill and draggable knob. */
Item {
    id: root

    property real value: 0.5          // 0.0 .. 1.0
    property color fillColor: TitanTheme.gradSliderEnd
    property color startColor: TitanTheme.gradSliderStart

    signal moved(real value)

    implicitWidth: 220
    implicitHeight: 26

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 8
        radius: height / 2
        color: TitanTheme.bgTrack
        border.width: 1
        border.color: TitanTheme.borderCard

        Rectangle {
            width: Math.max(height, track.width * Math.max(0, Math.min(1, root.value)))
            height: parent.height
            radius: height / 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: root.enabled ? root.startColor : TitanTheme.surface2 }
                GradientStop { position: 1.0; color: root.enabled ? root.fillColor : TitanTheme.surface2 }
            }
        }
    }

    Rectangle {
        id: handle
        width: 18
        height: 18
        radius: width / 2
        color: "#FFFFFF"
        border.width: 2
        border.color: root.fillColor
        anchors.verticalCenter: parent.verticalCenter
        x: Math.max(0, Math.min(track.width - width, track.width * Math.max(0, Math.min(1, root.value)) - width / 2))
        scale: drag.active ? 1.14 : 1.0
        Behavior on scale { NumberAnimation { duration: TitanTheme.durFast } }
    }

    HoverHandler { cursorShape: Qt.PointingHandCursor }
    MouseArea {
        id: drag
        anchors.fill: parent
        enabled: root.enabled
        property bool active: pressed
        onPositionChanged: if (pressed) _apply(mouse.x)
        onPressed: _apply(mouse.x)
        function _apply(px) {
            const v = Math.max(0, Math.min(1, px / track.width))
            root.value = v
            root.moved(v)
        }
    }
}
