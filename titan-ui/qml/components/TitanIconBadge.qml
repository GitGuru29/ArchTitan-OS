import QtQuick
import ArchTitan.TitanUI

/**
 * TitanIconBadge — TDL 3.0 Spatial Glass color-coded squircle icon badge.
 *
 * Gives Settings categories, Control Center headers, Spotlight sections, and
 * hardware cards vivid macOS/VisionOS-grade 2-stop gradient squircle badges
 * with crisp white vector glyphs and zero GPU shader/FBO overhead.
 */
Rectangle {
    id: root

    property string category: "brand"
    property string glyph: ""
    property url iconSource: ""
    property int size: 30
    property int iconSize: Math.round(size * 0.56)
    property color customStart: "transparent"
    property color customEnd: "transparent"

    readonly property color resolvedStart: {
        if (customStart.a > 0) return customStart
        switch (category) {
        case "appearance": return "#8B5CF6" // tdl-allow
        case "display":    return "#06B6D4" // tdl-allow
        case "network":    return "#00D2FF" // tdl-allow
        case "audio":      return "#F43F5E" // tdl-allow
        case "power":      return "#10B981" // tdl-allow
        case "drivers":    return "#06B6D4" // tdl-allow
        case "security":   return "#6366F1" // tdl-allow
        case "system":     return "#F59E0B" // tdl-allow
        case "cpu":        return "#00D2FF" // tdl-allow
        case "gpu":        return "#8B5CF6" // tdl-allow
        case "ram":        return "#10B981" // tdl-allow
        case "disk":
        case "storage":    return "#3B82F6" // tdl-allow
        case "about":
        case "brand":
        default:           return "#00D2FF" // tdl-allow
        }
    }

    readonly property color resolvedEnd: {
        if (customEnd.a > 0) return customEnd
        switch (category) {
        case "appearance": return "#EC4899" // tdl-allow
        case "display":    return "#3B82F6" // tdl-allow
        case "network":    return "#14B8A6" // tdl-allow
        case "audio":      return "#FB923C" // tdl-allow
        case "power":      return "#059669" // tdl-allow
        case "drivers":    return "#6366F1" // tdl-allow
        case "security":   return "#8B5CF6" // tdl-allow
        case "system":     return "#EA580C" // tdl-allow
        case "cpu":        return "#3B82F6" // tdl-allow
        case "gpu":        return "#EC4899" // tdl-allow
        case "ram":        return "#14B8A6" // tdl-allow
        case "disk":
        case "storage":    return "#6366F1" // tdl-allow
        case "about":
        case "brand":
        default:           return "#8B5CF6" // tdl-allow
        }
    }

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size
    radius: Math.max(7, Math.round(size * 0.28))

    gradient: Gradient {
        GradientStop { position: 0.0; color: root.resolvedStart }
        GradientStop { position: 1.0; color: root.resolvedEnd }
    }

    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.26)

    // Crisp top specular gloss highlight
    Rectangle {
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            leftMargin: Math.max(4, root.radius - 2)
            rightMargin: Math.max(4, root.radius - 2)
            topMargin: 1
        }
        height: 1
        color: Qt.rgba(1, 1, 1, 0.48)
    }

    Text {
        anchors.centerIn: parent
        visible: root.iconSource.toString() === "" && root.glyph !== ""
        text: root.glyph
        color: "#FFFFFF"
        font.family: TitanTheme.monoFamily
        font.pixelSize: root.iconSize
        renderType: Text.NativeRendering
    }

    Image {
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        visible: root.iconSource.toString() !== ""
        source: root.iconSource
        sourceSize.width: root.iconSize * 2
        sourceSize.height: root.iconSize * 2
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
}

