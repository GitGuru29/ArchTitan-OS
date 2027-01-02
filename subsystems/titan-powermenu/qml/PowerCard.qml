import QtQuick
import ArchTitan.TitanUI

/**
 * PowerCard — TDL 3.0 Spatial Glass action toggle tile with gradient squircle
 * vector badge, top-right keycap shortcut, and active state indicator.
 */
Item {
    id: cardRoot
    width: 152
    height: 156

    required property string title
    required property string subtitle
    required property string iconName
    required property string keyHint
    required property color accentColor
    property color gradStart: accentColor
    property color gradEnd: accentColor
    property bool isSelected: false

    signal triggered()
    signal hovered()

    readonly property bool isActive: isSelected || mouseArea.containsMouse

    scale: mouseArea.pressed ? 0.96 : (isActive ? 1.03 : 1.0)
    Behavior on scale {
        NumberAnimation { duration: TitanTheme.durBase; easing.type: Easing.OutCubic }
    }

    Rectangle {
        id: bgCard
        anchors.fill: parent
        radius: TitanTheme.radiusBento
        color: cardRoot.isActive
               ? TitanTheme.alphaColor(cardRoot.accentColor, TitanTheme.isDark ? 0.16 : 0.12)
               : TitanTheme.bgCard
        border.width: cardRoot.isActive ? 1.5 : 1
        border.color: cardRoot.isActive ? cardRoot.accentColor : TitanTheme.borderCard
        clip: true

        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
        Behavior on border.color { ColorAnimation { duration: TitanTheme.durFast } }

        // Soft internal top aura wash on active/hovered card (no blocky exterior box)
        Rectangle {
            visible: cardRoot.isActive
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
            height: 76
            radius: Math.max(0, bgCard.radius - 1)
            gradient: Gradient {
                GradientStop { position: 0.0; color: TitanTheme.alphaColor(cardRoot.accentColor, TitanTheme.isDark ? 0.22 : 0.16) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // Crisp 1px top specular highlight
        Rectangle {
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: bgCard.radius; rightMargin: bgCard.radius; topMargin: 1
            }
            height: 1
            color: TitanTheme.borderTopSpec
            opacity: cardRoot.isActive ? 0.85 : 0.40
        }

        // Top row: gradient squircle icon badge + keycap shortcut pill
        Item {
            id: topRow
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: 14; rightMargin: 14; topMargin: 14
            }
            height: 46

            // Squircle icon container (gradient when selected/hovered, tinted glass when idle)
            Rectangle {
                id: iconBadge
                width: 46
                height: 46
                radius: 13
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                color: cardRoot.isActive
                       ? "transparent"
                       : TitanTheme.alphaColor(cardRoot.accentColor, TitanTheme.isDark ? 0.16 : 0.12)
                border.width: cardRoot.isActive ? 0 : 1
                border.color: TitanTheme.alphaColor(cardRoot.accentColor, 0.30)

                Rectangle {
                    visible: cardRoot.isActive
                    anchors.fill: parent
                    radius: parent.radius
                    border.width: 1
                    border.color: Qt.rgba(1, 1, 1, 0.24)
                    gradient: Gradient {
                        orientation: Gradient.Vertical
                        GradientStop { position: 0.0; color: cardRoot.gradStart }
                        GradientStop { position: 1.0; color: cardRoot.gradEnd }
                    }
                }

                PowerIcon {
                    anchors.centerIn: parent
                    name: cardRoot.iconName
                    size: 22
                    strokeWidth: 2.0
                    color: cardRoot.isActive ? "#FFFFFF" : cardRoot.accentColor
                }
            }

            // Keycap shortcut badge
            Rectangle {
                anchors { right: parent.right; top: parent.top }
                width: Math.max(24, keyText.implicitWidth + 12)
                height: 22
                radius: TitanTheme.radiusSm
                color: cardRoot.isActive
                       ? TitanTheme.alphaColor(cardRoot.accentColor, TitanTheme.isDark ? 0.28 : 0.18)
                       : TitanTheme.bgInset
                border.width: 1
                border.color: cardRoot.isActive
                              ? cardRoot.accentColor
                              : TitanTheme.borderSubtle

                Text {
                    id: keyText
                    anchors.centerIn: parent
                    text: cardRoot.keyHint
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    color: cardRoot.isActive ? cardRoot.accentColor : TitanTheme.textLow
                }
            }
        }

        // Action label + descriptive subtitle
        Column {
            anchors {
                left: parent.left; right: parent.right; bottom: togglePill.top
                leftMargin: 14; rightMargin: 14; bottomMargin: 12
            }
            spacing: 3

            Text {
                width: parent.width
                text: cardRoot.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: 15
                font.weight: TitanTheme.weightSemiBold
                color: TitanTheme.textHigh
                elide: Text.ElideRight
            }

            Text {
                width: parent.width
                text: cardRoot.subtitle
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeCaption
                color: cardRoot.isActive ? TitanTheme.textMid : TitanTheme.textLow
                elide: Text.ElideRight
            }
        }

        // Bottom active state bar indicator
        Rectangle {
            id: togglePill
            anchors {
                left: parent.left
                bottom: parent.bottom
                leftMargin: 14
                bottomMargin: 12
            }
            width: cardRoot.isActive ? 40 : 18
            height: 3
            radius: 2
            color: cardRoot.isActive ? cardRoot.accentColor : TitanTheme.borderCard

            Behavior on width {
                NumberAnimation { duration: TitanTheme.durBase; easing.type: Easing.OutCubic }
            }
            Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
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
