import QtQuick
import ArchTitan.TitanUI

/* TitanSidebarItem — navigation row with icon, label and active indicator. */
Rectangle {
    id: root

    property string glyph: ""
    property string label: ""
    property string badgeCategory: ""
    property url iconSource: ""
    property bool active: false

    signal clicked()

    implicitWidth: 200
    implicitHeight: 40
    radius: TitanTheme.radiusLg
    color: active ? TitanTheme.bgCardHover : (hover.hovered ? TitanTheme.stateHover : "transparent")
    border.width: active ? 1 : 0
    border.color: TitanTheme.borderCard
    Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

    Row {
        anchors { left: parent.left; leftMargin: TitanTheme.space2 + 2; verticalCenter: parent.verticalCenter }
        spacing: TitanTheme.space3

        TitanIconBadge {
            visible: root.badgeCategory !== ""
            anchors.verticalCenter: parent.verticalCenter
            size: 26
            category: root.badgeCategory
            glyph: root.glyph
            iconSource: root.iconSource
        }

        Text {
            visible: root.badgeCategory === ""
            anchors.verticalCenter: parent.verticalCenter
            text: root.glyph
            color: root.active ? TitanTheme.accent : TitanTheme.textMid
            font.family: TitanTheme.monoFamily
            font.pixelSize: 17
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.active ? TitanTheme.textHigh : TitanTheme.textMid
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeBody
            font.weight: root.active ? TitanTheme.weightSemiBold : TitanTheme.weightMedium
        }
    }

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: root.clicked() }
}
