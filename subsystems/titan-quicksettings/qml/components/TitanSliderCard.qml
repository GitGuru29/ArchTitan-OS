import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../style"

/**
 * TitanSliderCard — Left-Column Display / Sound Rounded Liquid Glass Card.
 *
 * Luminous indigo-violet gradient track, crisp white thumb, live percentage,
 * keyboard accessibility, graceful unavailable state, and optional audio output button.
 */
Rectangle {
    id: root

    property string iconName: "sun"
    property string title: ""
    property string subtitle: ""
    property string outputTooltip: ""
    property int value: 70
    property int minValue: 0
    property int maxValue: 100
    property bool muted: false
    property bool available: true
    property bool iconClickable: false
    property bool showOutputButton: false

    signal valueEdited(int newValue)
    signal iconClicked()
    signal outputClicked()

    Layout.fillWidth: true
    implicitHeight: 58
    radius: 18
    color: TitanTheme.bgCard
    border.width: 1
    border.color: (trackMa.containsMouse || activeFocus) ? TitanTheme.borderHover : TitanTheme.borderCard
    opacity: available ? 1.0 : 0.55
    activeFocusOnTab: available
    clip: true

    Behavior on border.color { ColorAnimation { duration: 130 } }

    readonly property real norm: {
        const span = Math.max(1, maxValue - minValue)
        return Math.max(0.0, Math.min(1.0, (value - minValue) / span))
    }

    function applyNorm(n) {
        if (!available) return
        const c = Math.max(0.0, Math.min(1.0, n))
        const v = Math.round(minValue + c * (maxValue - minValue))
        if (v !== value) valueEdited(v)
    }

    Keys.onLeftPressed:  applyNorm(norm - 0.05)
    Keys.onRightPressed: applyNorm(norm + 0.05)

    // Subtle top specular highlight
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        height: 1
        color: Qt.rgba(1, 1, 1, 0.08)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 12

        // Clickable vector icon (mute toggle on Sound)
        Rectangle {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            radius: 10
            color: (root.iconClickable && icoMa.containsMouse) ? TitanTheme.bgCardHover : "transparent"

            TitanIcon {
                anchors.centerIn: parent
                name: root.muted ? "volume-mute" : root.iconName
                size: 21
                color: root.muted ? TitanTheme.danger : TitanTheme.textPrimary
            }

            MouseArea {
                id: icoMa
                anchors.fill: parent
                enabled: root.iconClickable && root.available
                hoverEnabled: root.iconClickable
                cursorShape: root.iconClickable ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: root.iconClicked()
            }
        }

        // Stacked title + subtitle (strictly bounded width so long sink names never overflow!)
        ColumnLayout {
            Layout.preferredWidth: 74
            Layout.maximumWidth: 74
            Layout.minimumWidth: 74
            spacing: 0

            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            Text {
                Layout.fillWidth: true
                text: root.available ? root.subtitle : "Unavailable"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                color: TitanTheme.textMuted
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }
        }

        // Continuous luminous indigo-violet gradient track
        Item {
            id: trackHit
            Layout.fillWidth: true
            Layout.preferredHeight: 28

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 6
                radius: 3
                color: TitanTheme.bgTrack

                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: Math.max(0, Math.min(parent.width, parent.width * root.norm))
                    radius: 3
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: root.muted ? TitanTheme.textMuted : TitanTheme.indigo }
                        GradientStop { position: 1.0; color: root.muted ? TitanTheme.textMuted : TitanTheme.violetBright }
                    }
                    Behavior on width {
                        enabled: !trackMa.pressed
                        NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
                    }
                }
            }

            // Crisp luminous white handle dot
            Rectangle {
                id: thumb
                visible: root.available
                width: trackMa.pressed ? 17 : (trackMa.containsMouse ? 16 : 14)
                height: width
                radius: width / 2
                anchors.verticalCenter: parent.verticalCenter
                x: Math.max(0, Math.min(trackHit.width - width, trackHit.width * root.norm - width / 2))
                color: "#FFFFFF"
                border.width: 2
                border.color: root.muted ? TitanTheme.textMuted : TitanTheme.violet

                Behavior on width { NumberAnimation { duration: 100 } }
                Behavior on x {
                    enabled: !trackMa.pressed
                    NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
                }
            }

            MouseArea {
                id: trackMa
                anchors.fill: parent
                enabled: root.available
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onPressed: (m) => { if (width > 0) root.applyNorm(m.x / width) }
                onPositionChanged: (m) => { if (pressed && width > 0) root.applyNorm(m.x / width) }
                onWheel: (w) => {
                    const step = w.angleDelta.y > 0 ? 5 : -5
                    const nv = Math.max(root.minValue, Math.min(root.maxValue, root.value + step))
                    if (nv !== root.value) root.valueEdited(nv)
                }
            }
        }

        // Percentage readout
        Text {
            Layout.preferredWidth: 34
            horizontalAlignment: Text.AlignRight
            text: !root.available ? "--" : (root.muted ? "Mute" : (root.value + "%"))
            font.family: TitanTheme.monoFamily
            font.pixelSize: TitanTheme.sizeBody
            font.weight: Font.Medium
            color: root.muted ? TitanTheme.danger : TitanTheme.textPrimary
            renderType: Text.NativeRendering
        }

        // Optional Audio Output Selector button
        Rectangle {
            visible: root.showOutputButton
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: 8
            color: outMa.containsMouse ? TitanTheme.accentFill : TitanTheme.bgInset
            border.width: 1
            border.color: outMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

            TitanIcon {
                anchors.centerIn: parent
                name: "output"
                size: 14
                color: outMa.containsMouse ? TitanTheme.violetBright : TitanTheme.textSecondary
            }

            MouseArea {
                id: outMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.outputClicked()
            }

            ToolTip.visible: outMa.containsMouse && root.outputTooltip.length > 0
            ToolTip.delay: 250
            ToolTip.text: root.outputTooltip
        }
    }
}

