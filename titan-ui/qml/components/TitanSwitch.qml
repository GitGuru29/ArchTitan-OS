import QtQuick
import ArchTitan.TitanUI

/* TitanSwitch — animated pill toggle. */
Item {
    id: root

    property bool checked: false

    signal toggled(bool value)

    implicitWidth: 46
    implicitHeight: 26

    Rectangle {
        id: track
        anchors.fill: parent
        radius: height / 2
        color: TitanTheme.bgTrack
        border.width: 1
        border.color: root.checked ? Qt.rgba(1, 1, 1, 0.28) : TitanTheme.borderCard

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            opacity: root.checked ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: TitanTheme.durBase } }
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: TitanTheme.gradControlStart }
                GradientStop { position: 1.0; color: TitanTheme.gradControlEnd }
            }
        }

        Rectangle {
            id: knob
            width: 20
            height: 20
            radius: width / 2
            y: 3
            x: root.checked ? track.width - width - 3 : 3
            color: root.checked ? TitanTheme.onGradControl : (TitanTheme.isDark ? TitanTheme.textHigh : "#FFFFFF")
            border.width: root.checked ? 0 : 1
            border.color: TitanTheme.borderCard
            Behavior on x { NumberAnimation { duration: TitanTheme.durBase; easing.type: Easing.OutCubic } }
            Behavior on color { ColorAnimation { duration: TitanTheme.durBase } }
        }
    }

    HoverHandler { cursorShape: Qt.PointingHandCursor }
    TapHandler {
        enabled: root.enabled
        onTapped: { root.checked = !root.checked; root.toggled(root.checked) }
    }
}
