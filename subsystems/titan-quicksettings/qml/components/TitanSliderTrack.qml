import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanSliderTrack — Precision Liquid Glass Continuous Slider Row.
 *
 * Matches ArchTitan's minimalist cockpit aesthetic: clickable icon (e.g. mute),
 * label, slim 4px glass track with adaptive accent fill + crisp thumb handle,
 * monospace percentage readout, and full drag + wheel support.
 */
Item {
    id: root

    property string icon: ""
    property string label: ""
    property int value: 50
    property int minValue: 0
    property int maxValue: 100
    property bool muted: false
    property bool iconClickable: false

    signal valueEdited(int newValue)
    signal iconClicked()

    implicitHeight: 32
    Layout.fillWidth: true

    readonly property real normValue: {
        const span = Math.max(1, maxValue - minValue)
        return Math.max(0.0, Math.min(1.0, (value - minValue) / span))
    }

    function applyNormalized(norm) {
        const clamped = Math.max(0.0, Math.min(1.0, norm))
        const nextVal = Math.round(minValue + clamped * (maxValue - minValue))
        if (nextVal !== value) {
            valueEdited(nextVal)
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 10

        // Icon + Label column (fixed compact width so all 3 slider tracks align!)
        RowLayout {
            Layout.preferredWidth: 104
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                radius: 7
                color: (root.iconClickable && iconMa.containsMouse) ? TitanTheme.bgCardHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: root.icon
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 14
                    color: root.muted ? TitanTheme.danger
                         : (trackMa.containsMouse || trackMa.pressed ? TitanTheme.accent : TitanTheme.textSecondary)
                    renderType: Text.NativeRendering
                    Behavior on color { ColorAnimation { duration: 120 } }
                }

                MouseArea {
                    id: iconMa
                    anchors.fill: parent
                    enabled: root.iconClickable
                    hoverEnabled: root.iconClickable
                    cursorShape: root.iconClickable ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: root.iconClicked()
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.label
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeBody
                font.weight: Font.Medium
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }
        }

        // Continuous Glass Track + Accent Fill + Crisp Handle Dot
        Item {
            id: trackHit
            Layout.fillWidth: true
            Layout.preferredHeight: 24

            // Track background
            Rectangle {
                id: trackBg
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 4
                radius: 2
                color: TitanTheme.bgTrack

                // Active accent fill
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: Math.max(0, Math.min(parent.width, parent.width * root.normValue))
                    radius: 2
                    color: root.muted ? TitanTheme.textMuted : TitanTheme.accent
                    Behavior on width {
                        enabled: !trackMa.pressed
                        NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
                    }
                }
            }

            // Crisp thumb handle
            Rectangle {
                id: thumb
                width: trackMa.pressed ? 14 : (trackMa.containsMouse ? 13 : 11)
                height: width
                radius: width / 2
                anchors.verticalCenter: parent.verticalCenter
                x: Math.max(0, Math.min(trackHit.width - width, trackHit.width * root.normValue - width / 2))
                color: "#FFFFFF"
                border.width: 2
                border.color: root.muted ? TitanTheme.textMuted : TitanTheme.accent

                Behavior on width { NumberAnimation { duration: 100; easing.type: Easing.OutCubic } }
                Behavior on x {
                    enabled: !trackMa.pressed
                    NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
                }
            }

            MouseArea {
                id: trackMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                function updateFromMouse(mx) {
                    if (trackHit.width <= 0) return
                    root.applyNormalized(mx / trackHit.width)
                }

                onPressed: (mouse) => updateFromMouse(mouse.x)
                onPositionChanged: (mouse) => {
                    if (pressed) updateFromMouse(mouse.x)
                }
                onWheel: (wheel) => {
                    const step = wheel.angleDelta.y > 0 ? 5 : -5
                    const clamped = Math.max(root.minValue, Math.min(root.maxValue, root.value + step))
                    if (clamped !== root.value) root.valueEdited(clamped)
                }
            }
        }

        // Monospace percentage readout
        Text {
            Layout.preferredWidth: 36
            horizontalAlignment: Text.AlignRight
            text: root.muted ? "Mute" : (root.value + "%")
            font.family: TitanTheme.monoFamily
            font.pixelSize: TitanTheme.sizeSmall
            font.weight: Font.Medium
            color: root.muted ? TitanTheme.danger : TitanTheme.textSecondary
            renderType: Text.NativeRendering
        }
    }
}
