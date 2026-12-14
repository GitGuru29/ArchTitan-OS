import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

/**
 * NavRailItem — TDL 3.0 Spatial Glass sidebar row.
 *
 * Pairs a vivid color-coded 2-stop gradient squircle badge (TitanIconBadge)
 * with a frosted glass active/hover capsule — eliminating flat monochrome
 * icon rails while using zero GPU shader/FBO memory.
 */
Item {
    id: root
    height: 44
    implicitHeight: 44

    property string category: "brand"
    property string iconSource: ""
    property string label: ""
    property bool active: false
    property bool expanded: true

    signal clicked()

    Rectangle {
        id: pill
        anchors {
            fill: parent
            leftMargin: 6
            rightMargin: 6
            topMargin: 2
            bottomMargin: 2
        }
        radius: 11
        color: root.active
               ? (TitanTheme.isDark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(1, 1, 1, 0.92))
               : (hover.containsMouse ? TitanTheme.stateHover : "transparent")
        border.width: root.active ? 1 : 0
        border.color: TitanTheme.borderCard
        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

        // Crisp 1px top specular highlight on active item
        Rectangle {
            visible: root.active
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: 10; rightMargin: 10; topMargin: 1
            }
            height: 1
            color: TitanTheme.borderTopSpec
            opacity: 0.65
        }
    }

    RowLayout {
        anchors {
            fill: pill
            leftMargin: root.expanded ? 8 : 0
            rightMargin: root.expanded ? 10 : 0
        }
        spacing: 11

        Item {
            visible: !root.expanded
            Layout.fillWidth: true
        }

        TitanIconBadge {
            size: 28
            category: root.category
            iconSource: root.iconSource
            Layout.alignment: Qt.AlignVCenter
        }

        Item {
            visible: !root.expanded
            Layout.fillWidth: true
        }

        Text {
            visible: root.expanded
            text: root.label
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            elide: Text.ElideRight
            font {
                pixelSize: 13
                family: "Inter"
                weight: root.active ? Font.DemiBold : Font.Medium
            }
            color: root.active
                   ? TitanTheme.textHigh
                   : (hover.containsMouse ? TitanTheme.textHigh : TitanTheme.textMid)
            Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
        }
    }

    MouseArea {
        id: hover
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    ToolTip {
        visible: hover.containsMouse && !root.expanded
        text: root.label
        delay: 450
    }
}
