import QtQuick
import QtQuick.Shapes
import "../style"

/**
 * TitanIcon — Razor-sharp GPU-rendered vector SVG icon set (Shape.CurveRenderer).
 *
 * Eliminates all broken/misaligned Nerd Font glyphs. Every icon is drawn on a
 * crisp 24x24 coordinate grid scaled cleanly to `size` at any HiDPI factor.
 */
Item {
    id: root

    property string name: ""
    property int size: 20
    property color color: TitanTheme.textPrimary
    property real strokeWidth: 1.85
    property bool filled: false

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    readonly property string svgPath: {
        switch (name) {
            case "logo":
                return "M12 2.5 L20.5 20.5 L16.2 20.5 L14.2 16 L9.8 16 L7.8 20.5 L3.5 20.5 Z M12 8.2 L10.6 12.8 L13.4 12.8 Z"
            case "wifi":
                return "M2.5 8.8 C7.8 4.2 16.2 4.2 21.5 8.8 M5.8 12.4 C9.3 9.3 14.7 9.3 18.2 12.4 M9.2 16 C10.8 14.6 13.2 14.6 14.8 16 M12 19.2 L12.01 19.2"
            case "wifi-off":
                return "M3 3 L21 21 M5.8 12.4 C8 10.5 10.6 9.8 13.2 10.2 M9.2 16 C10.8 14.6 13.2 14.6 14.8 16 M12 19.2 L12.01 19.2"
            case "bluetooth":
                return "M7 7 L17 17 L12 21.5 L12 2.5 L17 7 L7 17"
            case "pulse":
                return "M2.5 12 L6.5 12 L9 5.5 L12.5 18.5 L15.5 10 L17.5 12 L21.5 12"
            case "share":
                return "M18 5 A2.5 2.5 0 1 1 18 5.01 M6 12 A2.5 2.5 0 1 1 6 12.01 M18 19 A2.5 2.5 0 1 1 18 19.01 M8.2 10.8 L15.8 6.2 M8.2 13.2 L15.8 17.8"
            case "shield":
                return "M12 2.5 L19.5 5.5 L19.5 11.5 C19.5 16.3 16.3 19.8 12 21.5 C7.7 19.8 4.5 16.3 4.5 11.5 L4.5 5.5 Z M12 8.5 L12 15.5 M8.8 12 L15.2 12"
            case "moon":
                return "M20 14.5 A8 8 0 1 1 9.5 4 A6.5 6.5 0 0 0 20 14.5 Z"
            case "dnd":
                return "M12 3 A9 9 0 1 1 12 21 A9 9 0 1 1 12 3 Z M8 12 L16 12"
            case "airplane":
                return "M21 16 L21 14 L13 9 L13 3.5 C13 2.7 12.3 2 11.5 2 C10.7 2 10 2.7 10 3.5 L10 9 L2 14 L2 16 L10 13.5 L10 19 L8 20.5 L8 22 L11.5 21 L15 22 L15 20.5 L13 19 L13 13.5 Z"
            case "sun":
                return "M12 7.5 A4.5 4.5 0 1 1 12 16.5 A4.5 4.5 0 1 1 12 7.5 Z M12 2 L12 4.5 M12 19.5 L12 22 M4.9 4.9 L6.7 6.7 M17.3 17.3 L19.1 19.1 M2 12 L4.5 12 M19.5 12 L22 12 M4.9 19.1 L6.7 17.3 M17.3 6.7 L19.1 4.9"
            case "volume":
                return "M4 9.5 L8 9.5 L13 5 L13 19 L8 14.5 L4 14.5 Z M16.5 8.5 C18.2 10.2 18.2 13.8 16.5 15.5 M19.2 6 C22 8.9 22 15.1 19.2 18"
            case "volume-mute":
                return "M4 9.5 L8 9.5 L13 5 L13 19 L8 14.5 L4 14.5 Z M16.5 9.5 L21 14.5 M21 9.5 L16.5 14.5"
            case "output":
                return "M3 5 L21 5 L21 16 L3 16 Z M8 20 L16 20 M12 16 L12 20"
            case "calendar":
                return "M4 6 L20 6 L20 20 L4 20 Z M4 10 L20 10 M8 3 L8 6 M16 3 L16 6"
            case "bell":
                return "M18 15 L18 10 C18 6.7 15.3 4 12 4 C8.7 4 6 6.7 6 10 L6 15 L4 17.5 L20 17.5 Z M10 19.5 C10.6 20.5 13.4 20.5 14 19.5"
            case "settings":
                return "M12 8.5 A3.5 3.5 0 1 1 12 15.5 A3.5 3.5 0 1 1 12 8.5 Z M12 2.5 L12 5 M12 19 L12 21.5 M4.8 4.8 L6.6 6.6 M17.4 17.4 L19.2 19.2 M2.5 12 L5 12 M19 12 L21.5 12 M4.8 19.2 L6.6 17.4 M17.4 6.6 L19.2 4.8"
            case "cpu":
                return "M7 7 L17 7 L17 17 L7 17 Z M10 10 L14 10 L14 14 L10 14 Z M9 3 L9 7 M15 3 L15 7 M9 17 L9 21 M15 17 L15 21 M3 9 L7 9 M3 15 L7 15 M17 9 L21 9 M17 15 L21 15"
            case "ram":
                return "M3 7 L21 7 L21 16 L3 16 Z M7 10 L7 13 M11 10 L11 13 M15 10 L15 13 M6 16 L6 19 M10 16 L10 19 M14 16 L14 19 M18 16 L18 19"
            case "gpu":
                return "M3 6 L21 6 L21 17 L3 17 Z M8 11.5 A2.5 2.5 0 1 1 8 11.51 M16 11.5 A2.5 2.5 0 1 1 16 11.51 M6 17 L6 20 M18 17 L18 20"
            case "bolt":
                return "M13 2 L4.5 13.5 L11.5 13.5 L10.5 22 L19.5 10.5 L12.5 10.5 Z"
            case "folder-share":
                return "M3 6 L9.5 6 L11.5 8.5 L21 8.5 L21 18.5 L3 18.5 Z M12 11.5 L16 14 L12 16.5 M10 14 L15.5 14"
            case "laptop":
                return "M4 6 L20 6 L20 16 L4 16 Z M2 18.5 L22 18.5"
            case "phone":
                return "M7 3 L17 3 L17 21 L7 21 Z M11 18 L13 18"
            case "tablet":
                return "M5 3.5 L19 3.5 L19 20.5 L5 20.5 Z M11 17.5 L13 17.5"
            case "grid":
                return "M4 4 L10 4 L10 10 L4 10 Z M14 4 L20 4 L20 10 L14 10 Z M4 14 L10 14 L10 20 L4 20 Z M14 14 L20 14 L20 20 L14 20 Z"
            case "layout":
                return "M4 4 L20 4 L20 20 L4 20 Z M4 10 L20 10 M11 10 L11 20"
            case "power":
                return "M12 3 L12 11.5 M6.8 6.5 A7.5 7.5 0 1 0 17.2 6.5"
            case "chevron-right":
                return "M9 6 L15 12 L9 18"
            case "chevron-left":
                return "M15 6 L9 12 L15 18"
            case "chevron-down":
                return "M6 9 L12 15 L18 9"
            case "chevron-up":
                return "M6 15 L12 9 L18 15"
            case "close":
                return "M6 6 L18 18 M18 6 L6 18"
            case "refresh":
                return "M20 12 A8 8 0 1 1 17.6 6.3 M20 4 L20 9 L15 9"
            case "plus":
                return "M12 5 L12 19 M5 12 L19 12"
            case "check":
                return "M5 12.5 L10 17.5 L19 7"
            case "lock":
                return "M6 11 L18 11 L18 20 L6 20 Z M8.5 11 L8.5 7.5 A3.5 3.5 0 0 1 15.5 7.5 L15.5 11"
            case "logout":
                return "M10 4 L5 4 L5 20 L10 20 M14 8 L19 12 L14 16 M19 12 L9 12"
            case "crown":
                return "M3 18 L5 8 L9.5 12.5 L12 6.5 L14.5 12.5 L19 8 L21 18 Z"
            case "play":
                return "M7 5 L19 12 L7 19 Z"
            case "pause":
                return "M6 5 L10 5 L10 19 L6 19 Z M14 5 L18 5 L18 19 L14 19 Z"
            case "prev":
                return "M6 6 L6 18 M18 6 L9 12 L18 18 Z"
            case "next":
                return "M18 6 L18 18 M6 6 L15 12 L6 18 Z"
            case "music":
                return "M9 18 A2.5 2.5 0 1 1 9 13 A2.5 2.5 0 1 1 9 18 Z M18 16 A2.5 2.5 0 1 1 18 11 A2.5 2.5 0 1 1 18 16 Z M11.5 15.5 L11.5 5.5 L20.5 3.5 L20.5 13.5"
            default:
                return "M12 5 A7 7 0 1 1 12 19 A7 7 0 1 1 12 5 Z"
        }
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        antialiasing: true
        transform: Scale {
            xScale: root.width / 24.0
            yScale: root.height / 24.0
        }

        ShapePath {
            strokeColor: root.filled ? "transparent" : root.color
            strokeWidth: root.filled ? 0 : root.strokeWidth
            fillColor:   root.filled ? root.color : "transparent"
            capStyle:    ShapePath.RoundCap
            joinStyle:   ShapePath.RoundJoin

            PathSvg {
                path: root.svgPath
            }
        }
    }
}

