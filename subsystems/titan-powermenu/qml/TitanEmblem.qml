import QtQuick
import QtQuick.Shapes

/**
 * TitanEmblem — Compact faceted metallic-silver & electric-cyan ArchTitan
 * diamond chevron mark, themed cleanly via parent palette tokens.
 */
Item {
    id: root

    property int size: 28
    property color primaryColor: "#00D2FF"
    property color secondaryColor: "#0284C7"
    property color highColor: "#CDD6F4"
    property color midColor: "#A6ADC8"
    property color surfaceColor: "#585B70"
    property color mantleColor: "#181825"
    property color crustColor: "#11111B"

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    Shape {
        id: emblemShape
        anchors.fill: parent
        antialiasing: true

        readonly property real s: root.size / 100.0

        // 1. Upper-Left Metallic Silver Wing Facet
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 50 * emblemShape.s; y1: 10 * emblemShape.s
                x2: 12 * emblemShape.s; y2: 56 * emblemShape.s
                GradientStop { position: 0.0; color: "#FFFFFF" }
                GradientStop { position: 0.55; color: root.highColor }
                GradientStop { position: 1.0; color: root.surfaceColor }
            }
            startX: 50 * emblemShape.s; startY: 10 * emblemShape.s
            PathLine { x: 12 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 26 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 26 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 10 * emblemShape.s }
        }

        // 2. Upper-Right Dark Titanium Wing Facet
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 50 * emblemShape.s; y1: 10 * emblemShape.s
                x2: 88 * emblemShape.s; y2: 56 * emblemShape.s
                GradientStop { position: 0.0; color: root.midColor }
                GradientStop { position: 0.55; color: root.surfaceColor }
                GradientStop { position: 1.0; color: root.mantleColor }
            }
            startX: 50 * emblemShape.s; startY: 10 * emblemShape.s
            PathLine { x: 88 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 74 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 26 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 10 * emblemShape.s }
        }

        // 3. Inner Shadow Recess
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillColor: root.crustColor
            startX: 50 * emblemShape.s; startY: 26 * emblemShape.s
            PathLine { x: 26 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 44 * emblemShape.s }
            PathLine { x: 74 * emblemShape.s; y: 52 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 26 * emblemShape.s }
        }

        // 4. Lower-Left Cyan Pyramid Facet
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 30 * emblemShape.s; y1: 50 * emblemShape.s
                x2: 50 * emblemShape.s; y2: 88 * emblemShape.s
                GradientStop { position: 0.0; color: Qt.lighter(root.primaryColor, 1.2) }
                GradientStop { position: 0.55; color: root.primaryColor }
                GradientStop { position: 1.0; color: root.secondaryColor }
            }
            startX: 50 * emblemShape.s; startY: 50 * emblemShape.s
            PathLine { x: 30 * emblemShape.s; y: 63 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 88 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 50 * emblemShape.s }
        }

        // 5. Lower-Right Sapphire Pyramid Facet
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 50 * emblemShape.s; y1: 50 * emblemShape.s
                x2: 70 * emblemShape.s; y2: 88 * emblemShape.s
                GradientStop { position: 0.0; color: root.primaryColor }
                GradientStop { position: 0.60; color: root.secondaryColor }
                GradientStop { position: 1.0; color: root.mantleColor }
            }
            startX: 50 * emblemShape.s; startY: 50 * emblemShape.s
            PathLine { x: 70 * emblemShape.s; y: 63 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 88 * emblemShape.s }
            PathLine { x: 50 * emblemShape.s; y: 50 * emblemShape.s }
        }

        // 6. Sweeping Inner Cyan Arch
        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 20 * emblemShape.s; y1: 50 * emblemShape.s
                x2: 80 * emblemShape.s; y2: 50 * emblemShape.s
                GradientStop { position: 0.0; color: root.secondaryColor }
                GradientStop { position: 0.5; color: root.primaryColor }
                GradientStop { position: 1.0; color: root.secondaryColor }
            }
            startX: 50 * emblemShape.s; startY: 42 * emblemShape.s
            PathQuad {
                x: 78 * emblemShape.s; y: 66 * emblemShape.s
                controlX: 65 * emblemShape.s; controlY: 50 * emblemShape.s
            }
            PathQuad {
                x: 50 * emblemShape.s; y: 50 * emblemShape.s
                controlX: 63 * emblemShape.s; controlY: 54 * emblemShape.s
            }
            PathQuad {
                x: 22 * emblemShape.s; y: 66 * emblemShape.s
                controlX: 37 * emblemShape.s; controlY: 54 * emblemShape.s
            }
            PathQuad {
                x: 50 * emblemShape.s; y: 42 * emblemShape.s
                controlX: 35 * emblemShape.s; controlY: 50 * emblemShape.s
            }
        }
    }
}

