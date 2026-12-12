import QtQuick

// Unified panel surface (visual recipe). Token-driven; no behavior ownership.
Rectangle {
    id: root
    property bool accentBorder: false
    property real fillAlpha: Tokens.panelAlpha
    property color tint: Tokens.bgPanel
    property bool liquidGlass: true

    radius: Tokens.radiusPanel
    color: liquidGlass ? Qt.rgba(tint.r, tint.g, tint.b, fillAlpha) : Qt.rgba(tint.r, tint.g, tint.b, 0.96)
    border.width: 1
    border.color: accentBorder ? Tokens.borderPanel : Tokens.borderCard
    clip: true

    // Ambient top tint (matches QS glass feel)
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        gradient: Gradient {
            GradientStop { position: 0.0;  color: Tokens.bgPanelTopTint }
            GradientStop { position: 0.38; color: "transparent" }
            GradientStop { position: 1.0;  color: Tokens.alpha(Tokens.accentDeep, Tokens.isDark ? 0.10 : 0.03) }
        }
    }

    // Top specular highlight
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 1
        height: Math.min(parent.height * 0.35, 120)
        radius: Math.max(0, parent.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Tokens.alpha(Tokens.borderTopSpec, 0.35) }
import ArchTitan.TitanUI

// Unified panel surface recipe. Use as the base container for shell panels.
Rectangle {
    id: root
    property bool accentBorder: false
    property real fillAlpha: 0.94
    property color tint: TitanTheme.bg0

    radius: 20
    color: Qt.rgba(tint.r, tint.g, tint.b, fillAlpha)
    border.width: 1
    border.color: accentBorder
        ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.28)
        : Qt.rgba(1, 1, 1, 0.08)

    // Subtle top highlight for depth.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 1
        height: Math.min(parent.height * 0.45, 120)
        radius: Math.max(0, parent.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1,1,1,0.05) }
            GradientStop { position: 1.0; color: "transparent" }
        }
        clip: true
    }
}
