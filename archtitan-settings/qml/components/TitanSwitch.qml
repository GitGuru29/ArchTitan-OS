import QtQuick
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

Switch {
    id: root

    property color onColor:  TitanTheme.gradControlEnd
    property color offColor: TitanTheme.bgTrack

    readonly property bool _useSignatureGradient:
        onColor === TitanTheme.accent || onColor === TitanTheme.gradControlEnd

    implicitWidth: 46
    implicitHeight: 25

    indicator: Rectangle {
        width: root.implicitWidth
        height: root.implicitHeight
        radius: height / 2
        color: root.offColor
        border.width: 1
        border.color: root.checked ? Qt.rgba(1, 1, 1, 0.28) : TitanTheme.borderCard

        // Vivid Indigo -> Electric Violet gradient pill when active
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            opacity: root.checked ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: TitanTheme.durBase } }
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0.0
                    color: root._useSignatureGradient ? TitanTheme.gradControlStart : root.onColor
                }
                GradientStop {
                    position: 1.0
                    color: root._useSignatureGradient ? TitanTheme.gradControlEnd : TitanTheme.lighter(root.onColor, 1.12)
                }
            }
        }

        // Crisp pure-white circular knob
        Rectangle {
            width: 19; height: 19
            radius: 9.5
            color: root.checked ? TitanTheme.onGradControl : (TitanTheme.isDark ? TitanTheme.textHigh : "#FFFFFF")
            anchors.verticalCenter: parent.verticalCenter
            x: root.checked ? parent.width - width - 3 : 3
            Behavior on x { NumberAnimation { duration: TitanTheme.durBase; easing.type: Easing.OutCubic } }

            Rectangle {
                anchors { fill: parent; margins: 1 }
                radius: parent.radius
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(0, 0, 0, 0.12)
            }
        }
    }

    contentItem: Item {}
}
