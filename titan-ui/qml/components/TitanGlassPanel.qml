import QtQuick
import ArchTitan.TitanUI

/* TitanGlassPanel — TDL 3.0 Liquid Glass surface (blur supplied by Hyprland). */
Rectangle {
    id: root

    property bool strong: false
    property bool showTopAura: true
    default property alias content: inner.data

    radius: TitanTheme.radiusPanel
    color: strong ? TitanTheme.bgPanel : TitanTheme.bgCard
    border.width: 1
    border.color: strong ? TitanTheme.borderPanel : TitanTheme.borderCard
    clip: true

    // Subtle top ambient aura (zero shader/layer overhead)
    Rectangle {
        visible: root.showTopAura && root.strong
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
        height: Math.min(84, parent.height * 0.32)
        radius: Math.max(0, root.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: TitanTheme.bgPanelTopTint }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // Crisp 1px top specular rim
    Rectangle {
        anchors {
            left: parent.left; right: parent.right; top: parent.top
            leftMargin: root.radius; rightMargin: root.radius; topMargin: 1
        }
        height: 1
        color: TitanTheme.borderTopSpec
        opacity: root.strong ? 0.85 : 0.45
    }

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: TitanTheme.space4
    }
}
