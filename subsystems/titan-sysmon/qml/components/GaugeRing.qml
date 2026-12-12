import QtQuick
import QtQuick.Shapes
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * GaugeRing — Razor-sharp GPU CurveRenderer vector progress ring.
 * Uses Qt 6 Shape.CurveRenderer for analytical anti-aliasing (zero pixelation or blur)
 * paired with native-rendered tabular monospace typography.
 */
Item {
    id: root

    property real   value: 0.0                 // 0.0 .. 1.0
    property color  ringColor: TitanTheme.accent
    property color  trackColor: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.11 : 0.14)
    property int    thickness: 6
    property string display: ""
    property string caption: ""
    property color  displayColor: TitanTheme.textHigh

    implicitWidth: 84
    implicitHeight: 84

    property real animatedSweep: 360.0 * Math.min(1.0, Math.max(0.0, root.value))
    Behavior on animatedSweep {
        NumberAnimation {
            duration: TitanTheme.durSlow
            easing.type: TitanTheme.easingStandard
        }
    }

    readonly property real radiusPx: Math.max(4, Math.min(width, height) / 2 - thickness / 2 - 1)

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        // Full circular background track
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.trackColor
            strokeWidth: root.thickness
            capStyle: ShapePath.RoundCap

            PathAngleArc {
                centerX: root.width / 2
                centerY: root.height / 2
                radiusX: root.radiusPx
                radiusY: root.radiusPx
                startAngle: 0
                sweepAngle: 360
            }
        }

        // Active progress arc (starts at 12 o'clock)
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.animatedSweep > 0.5 ? root.ringColor : "transparent"
            strokeWidth: root.thickness
            capStyle: ShapePath.RoundCap

            Behavior on strokeColor {
                ColorAnimation { duration: TitanTheme.durFast }
            }

            PathAngleArc {
                centerX: root.width / 2
                centerY: root.height / 2
                radiusX: root.radiusPx
                radiusY: root.radiusPx
                startAngle: -90
                sweepAngle: Math.max(0.0, Math.min(359.9, root.animatedSweep))
            }
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 1

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.display
            color: root.displayColor
            renderType: Text.NativeRendering
            font.family: TitanTheme.monoFamily
            font.pixelSize: 18
            font.weight: TitanTheme.weightBold
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.caption
            color: TitanTheme.textLow
            renderType: Text.NativeRendering
            font.family: TitanTheme.fontFamily
            font.pixelSize: 9
            font.weight: TitanTheme.weightSemiBold
            font.letterSpacing: 0.8
        }
    }
}
