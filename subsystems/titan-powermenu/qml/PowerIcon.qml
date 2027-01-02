import QtQuick
import QtQuick.Shapes
import ArchTitan.TitanUI

/**
 * PowerIcon — Razor-sharp 24x24 vector SVG icons rendered via QtQuick.Shapes.
 * Eliminates Nerd Font glyph clipping/tofu across all DPI scales and themes.
 */
Item {
    id: root

    property string name: "power"
    property int size: 22
    property color color: TitanTheme.textHigh
    property real strokeWidth: 1.9
    property bool filled: false

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    readonly property string svgPath: {
        switch (name) {
        case "logo":
            return "M12 2.5 L20.5 20.5 L16.2 20.5 L14.2 16 L9.8 16 L7.8 20.5 L3.5 20.5 Z M12 8.2 L10.6 12.8 L13.4 12.8 Z"
        case "lock":
            return "M6 11 L18 11 L18 20 L6 20 Z M8.5 11 L8.5 7.5 A3.5 3.5 0 0 1 15.5 7.5 L15.5 11"
        case "moon":
            return "M20 14.5 A8 8 0 1 1 9.5 4 A6.5 6.5 0 0 0 20 14.5 Z"
        case "logout":
            return "M10 4 L5 4 L5 20 L10 20 M14 8 L19 12 L14 16 M19 12 L9 12"
        case "refresh":
            return "M20 12 A8 8 0 1 1 17.6 6.3 M20 4 L20 9 L15 9"
        case "power":
            return "M12 3 L12 11.5 M6.8 6.5 A7.5 7.5 0 1 0 17.2 6.5"
        case "close":
            return "M6 6 L18 18 M18 6 L6 18"
        case "bolt":
            return "M13 2 L4.5 13.5 L11.5 13.5 L10.5 22 L19.5 10.5 L12.5 10.5 Z"
        case "battery":
            return "M3 7.5 L18 7.5 L18 16.5 L3 16.5 Z M18 10 L21 10 L21 14 L18 14 Z M6 10.5 L6 13.5 M9.5 10.5 L9.5 13.5"
        case "clock":
            return "M12 3.5 A8.5 8.5 0 1 1 12 20.5 A8.5 8.5 0 1 1 12 3.5 Z M12 7.5 L12 12 L15.2 13.8"
        default:
            return "M12 3 L12 11.5 M6.8 6.5 A7.5 7.5 0 1 0 17.2 6.5"
        }
    }

    Shape {
        anchors.fill: parent
        antialiasing: true
        transform: Scale {
            xScale: root.width / 24.0
            yScale: root.height / 24.0
        }

        ShapePath {
            strokeColor: root.filled ? "transparent" : root.color
            strokeWidth: root.filled ? 0 : root.strokeWidth
            fillColor: root.filled ? root.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: root.svgPath
            }
        }
    }
}

