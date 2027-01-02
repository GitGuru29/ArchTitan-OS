import QtQuick
import ArchTitan.TitanUI

/**
 * PowerCard — Minimal monochrome Spatial Glass action tile.
 * Quiet obsidian frost at rest; crisp hairline focus ring on selection/hover.
 */
Item {
    id: cardRoot
    width: 116
    height: 98

    required property string title
    required property string subtitle
    required property string iconName
    required property string keyHint
    property bool destructive: false
    property bool isSelected: false

    signal triggered()
    signal hovered()

    readonly property bool isActive: isSelected || mouseArea.containsMouse

    readonly property color activeHighlight: destructive
        ? TitanTheme.alphaColor(TitanTheme.danger, TitanTheme.isDark ? 0.14 : 0.12)
        : TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.10 : 0.08)

    readonly property color activeBorder: destructive
        ? TitanTheme.alphaColor(TitanTheme.danger, 0.60)
        : TitanTheme.alphaColor(TitanTheme.textHigh, 0.34)

    readonly property color iconForeground: {
        if (!isActive) return TitanTheme.textMid
        return destructive ? TitanTheme.danger : TitanTheme.textHigh
    }

    scale: mouseArea.pressed ? 0.97 : 1.0
    Behavior on scale {
        NumberAnimation { duration: TitanTheme.durFast; easing.type: Easing.OutCubic }
    }

    Rectangle {
        id: bgCard
        anchors.fill: parent
        radius: 13
        color: cardRoot.isActive
               ? cardRoot.activeHighlight
               : TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.035 : 0.04)
        border.width: 1
        border.color: cardRoot.isActive
                      ? cardRoot.activeBorder
                      : TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.10 : 0.12)

        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
        Behavior on border.color { ColorAnimation { duration: TitanTheme.durFast } }

        // Top row: subtle circular vector icon well + muted key letter
        Item {
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: 12; rightMargin: 12; topMargin: 11
            }
            height: 34

            Rectangle {
                width: 34
                height: 34
                radius: 17
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                color: cardRoot.isActive
                       ? (cardRoot.destructive
                          ? TitanTheme.alphaColor(TitanTheme.danger, 0.16)
                          : TitanTheme.alphaColor(TitanTheme.textHigh, 0.11))
                       : TitanTheme.alphaColor(TitanTheme.textHigh, 0.05)

                PowerIcon {
                    anchors.centerIn: parent
                    name: cardRoot.iconName
                    size: 17
                    strokeWidth: 1.85
                    color: cardRoot.iconForeground
                }
            }

            Text {
                anchors { right: parent.right; top: parent.top; topMargin: 2 }
                text: cardRoot.keyHint
                font.family: TitanTheme.monoFamily
                font.pixelSize: 10
                font.weight: Font.Medium
                color: cardRoot.isActive
                       ? (cardRoot.destructive ? TitanTheme.danger : TitanTheme.textMid)
                       : TitanTheme.alphaColor(TitanTheme.textLow, 0.72)
            }
        }

        // Bottom crisp title + subtle descriptor
        Column {
            anchors {
                left: parent.left; right: parent.right; bottom: parent.bottom
                leftMargin: 12; rightMargin: 12; bottomMargin: 11
            }
            spacing: 1

            Text {
                width: parent.width
                text: cardRoot.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: 13
                font.weight: TitanTheme.weightSemiBold
                color: cardRoot.isActive ? TitanTheme.textHigh : TitanTheme.textMid
                elide: Text.ElideRight
            }

            Text {
                width: parent.width
                text: cardRoot.subtitle
                font.family: TitanTheme.fontFamily
                font.pixelSize: 10
                color: TitanTheme.textLow
                elide: Text.ElideRight
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onEntered: cardRoot.hovered()
        onClicked: cardRoot.triggered()
    }
}
