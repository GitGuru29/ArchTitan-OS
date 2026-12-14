import QtQuick
import ArchTitan.TitanUI

Item {
    id: cardRoot
    width: 154
    height: 180

    required property string title
    required property string subtitle
    required property string iconGlyph
    required property string keyHint
    required property color accentColor
    property bool isSelected: false

    signal triggered()

    scale: mouseArea.pressed ? 0.94 : (mouseArea.containsMouse || isSelected ? 1.05 : 1.0)
    Behavior on scale {
        NumberAnimation { duration: 140; easing.type: Easing.OutBack }
    }

    readonly property real glassAlpha: Math.max(0.34, Math.min(0.88, TitanTheme.glassOpacity * 1.15))

    Rectangle {
        id: bgCard
        anchors.fill: parent
        radius: TitanTheme.radiusPanel
        color: (isSelected || mouseArea.containsMouse)
               ? TitanTheme.alphaColor(accentColor, TitanTheme.isDark ? 0.20 : 0.15)
               : TitanTheme.bgPanel

        border.width: (isSelected || mouseArea.containsMouse) ? 1.5 : 1
        border.color: (isSelected || mouseArea.containsMouse)
                      ? accentColor
                      : TitanTheme.borderPanel

        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
        Behavior on border.color { ColorAnimation { duration: TitanTheme.durFast } }

        // Crisp 1px top specular rim
        Rectangle {
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: parent.radius; rightMargin: parent.radius; topMargin: 1
            }
            height: 1
            color: TitanTheme.borderTopSpec
            opacity: (isSelected || mouseArea.containsMouse) ? 0.85 : 0.45
        }

        // Glow halo on selection/hover
        Rectangle {
            anchors.fill: parent
            anchors.margins: -4
            radius: 30
            z: -1
            color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.28)
            visible: isSelected || mouseArea.containsMouse
            opacity: isSelected ? 1.0 : (mouseArea.containsMouse ? 0.7 : 0.0)
            Behavior on opacity { NumberAnimation { duration: 120 } }
        }

        Column {
            anchors.centerIn: parent
            spacing: 10
            width: parent.width - 24

            // Icon circle
            Rectangle {
                width: 60
                height: 60
                radius: 30
                anchors.horizontalCenter: parent.horizontalCenter
                color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.18)
                border.width: 1
                border.color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.35)

                Text {
                    anchors.centerIn: parent
                    text: cardRoot.iconGlyph
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 30
                    color: cardRoot.accentColor
                }
            }

            // Title & Subtitle
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 2
                width: parent.width

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: cardRoot.title
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 15
                    font.bold: true
                    color: (isSelected || mouseArea.containsMouse) ? TitanTheme.textHigh : TitanTheme.textHigh
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: cardRoot.subtitle
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 11
                    color: TitanTheme.textLow
                }
            }

            // Keycap shortcut pill
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: keyText.implicitWidth + 14
                height: 20
                radius: 6
                color: (isSelected || mouseArea.containsMouse)
                       ? Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.3)
                       : Qt.rgba(255, 255, 255, 0.08)
                border.width: 1
                border.color: (isSelected || mouseArea.containsMouse)
                              ? accentColor
                              : Qt.rgba(255, 255, 255, 0.12)

                Text {
                    id: keyText
                    anchors.centerIn: parent
                    text: cardRoot.keyHint
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    font.bold: true
                    color: (isSelected || mouseArea.containsMouse) ? accentColor : TitanTheme.textMid
                }
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: cardRoot.triggered()
    }
}
