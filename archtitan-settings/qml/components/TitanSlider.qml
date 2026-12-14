import QtQuick
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

Slider {
    id: root
    property color trackColor: TitanTheme.bgTrack
    property color startColor: TitanTheme.gradSliderStart
    property color fillColor:  TitanTheme.gradSliderEnd

    readonly property bool _useSignatureGradient:
        fillColor === TitanTheme.accent || fillColor === TitanTheme.gradSliderEnd

    implicitHeight: 24

    background: Item {
        implicitHeight: 24

        // Recessed Spatial Glass track
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width; height: 7; radius: 3.5
            color: root.trackColor
            border.width: 1
            border.color: TitanTheme.borderCard
        }

        // Signature Laser Cyan -> Electric Violet gradient fill
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(7, root.visualPosition * parent.width)
            visible: root.visualPosition > 0.005
            height: 7; radius: 3.5
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0.0
                    color: root._useSignatureGradient ? TitanTheme.gradSliderStart : root.fillColor
                }
                GradientStop {
                    position: 1.0
                    color: root._useSignatureGradient ? TitanTheme.gradSliderEnd : TitanTheme.lighter(root.fillColor, 1.18)
                }
            }
        }
    }

    handle: Rectangle {
        x: root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: 18; height: 18; radius: 9
        color: "#FFFFFF"
        border.width: 2
        border.color: root._useSignatureGradient ? TitanTheme.gradSliderEnd : root.fillColor

        scale: root.pressed ? 1.14 : 1.0
        Behavior on scale { NumberAnimation { duration: TitanTheme.durFast } }
    }
}
