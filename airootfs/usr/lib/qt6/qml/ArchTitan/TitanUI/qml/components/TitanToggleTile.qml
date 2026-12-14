import QtQuick
import ArchTitan.TitanUI

/* TitanToggleTile — compact quick-toggle tile with a restrained active tint. */
Rectangle {
    id: root

    property string glyph: ""
    property string label: ""
    property bool checked: false
    property color activeColor: TitanTheme.accent

    signal toggled(bool value)

    implicitWidth: 88
    implicitHeight: 88
    radius: TitanTheme.radiusTile
    color: tap.pressed ? TitanTheme.bgCardPressed : (hover.hovered ? TitanTheme.bgCardHover : TitanTheme.bgCard)
    border.width: 1
    border.color: checked ? Qt.rgba(1, 1, 1, 0.28) : (hover.hovered ? TitanTheme.borderHover : TitanTheme.borderCard)
    scale: tap.pressed ? TitanTheme.pressScale : 1.0
    opacity: enabled ? 1.0 : 0.45
    activeFocusOnTab: true

    Behavior on color { ColorAnimation { duration: TitanTheme.durBase } }
    Behavior on scale { NumberAnimation { duration: TitanTheme.durFast; easing.type: Easing.OutCubic } }

    // Vivid Indigo -> Electric Violet active gradient surface
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        opacity: root.checked ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: TitanTheme.durBase } }
        gradient: Gradient {
            GradientStop { position: 0.0; color: TitanTheme.gradControlStart }
            GradientStop { position: 1.0; color: TitanTheme.gradControlEnd }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -TitanTheme.focusRingOffset
        radius: root.radius + TitanTheme.focusRingOffset
        color: "transparent"
        border.width: TitanTheme.focusRingWidth
        border.color: TitanTheme.focusRing
        visible: root.activeFocus
    }

    Column {
        anchors.centerIn: parent
        spacing: TitanTheme.space2
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.glyph
            color: root.checked ? TitanTheme.onGradControl : TitanTheme.textHigh
            font.family: TitanTheme.monoFamily
            font.pixelSize: 22
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.label
            color: root.checked ? TitanTheme.onGradControl : TitanTheme.textMid
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeLabel
            font.weight: root.checked ? TitanTheme.weightSemiBold : TitanTheme.weightMedium
        }
    }

    HoverHandler { cursorShape: Qt.PointingHandCursor; id: hover }
    TapHandler {
        id: tap
        enabled: root.enabled
        onTapped: {
            root.forceActiveFocus()
            root.checked = !root.checked
            root.toggled(root.checked)
        }
    }
    Keys.onReturnPressed: if (root.enabled) { root.checked = !root.checked; root.toggled(root.checked) }
    Keys.onSpacePressed: if (root.enabled) { root.checked = !root.checked; root.toggled(root.checked) }
}
