import QtQuick
import QtQuick.Shapes

/**
 * SessionIcon — Resolution-independent 24x24 vector SVG icon set for
 * titan-powermenu. Ensures crisp icons across both desktop hosts and the
 * ArchTitan live ISO even without Material Symbols font installed.
 */
Item {
    id: root

    property string name: "power"
    property int size: 42
    property color color: "#CDD6F4"
    property real strokeWidth: 1.9

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    readonly property string svgPath: {
        switch (name) {
        case "lock":
            return "M6 11 L18 11 L18 20 L6 20 Z M8.5 11 L8.5 7.5 A3.5 3.5 0 0 1 15.5 7.5 L15.5 11"
        case "moon":
            return "M20 14.5 A8 8 0 1 1 9.5 4 A6.5 6.5 0 0 0 20 14.5 Z"
        case "logout":
            return "M10 4 L5 4 L5 20 L10 20 M14 8 L19 12 L14 16 M19 12 L9 12"
        case "pulse":
            return "M2.5 12 L6.5 12 L9 5.5 L12.5 18.5 L15.5 10 L17.5 12 L21.5 12"
        case "hibernate":
            return "M12 4 L12 14.5 M8 10.5 L12 14.5 L16 10.5 M5 18.5 L19 18.5"
        case "power":
            return "M12 3 L12 11.5 M6.8 6.5 A7.5 7.5 0 1 0 17.2 6.5"
        case "refresh":
            return "M20 12 A8 8 0 1 1 17.6 6.3 M20 4 L20 9 L15 9"
        case "firmware":
            return "M12 8.5 A3.5 3.5 0 1 1 12 15.5 A3.5 3.5 0 1 1 12 8.5 Z M12 2.5 L12 5 M12 19 L12 21.5 M4.8 4.8 L6.6 6.6 M17.4 17.4 L19.2 19.2 M2.5 12 L5 12 M19 12 L21.5 12 M4.8 19.2 L6.6 17.4 M17.4 6.6 L19.2 4.8"
        case "bolt":
            return "M13 2 L4.5 13.5 L11.5 13.5 L10.5 22 L19.5 10.5 L12.5 10.5 Z"
        case "battery":
            return "M3 7.5 L18 7.5 L18 16.5 L3 16.5 Z M18 10 L21 10 L21 14 L18 14 Z M6 10.5 L6 13.5 M9.5 10.5 L9.5 13.5"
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
            strokeColor: root.color
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: root.svgPath
            }
        }
    }
}

