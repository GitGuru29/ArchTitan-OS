import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanAudioOutputsDrawer — Inline PipeWire Audio Output Device Switcher.
 */
Rectangle {
    id: root

    signal closeRequested()

    readonly property var devices:     (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.outputDevices : []
    readonly property string audioErr: (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.audioError : ""

    Layout.fillWidth: true
    implicitHeight: outCol.implicitHeight + 20
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgInset
    border.width: 1
    border.color: TitanTheme.borderHover

    ColumnLayout {
        id: outCol
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: 10
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TitanIcon { name: "output"; size: 15; color: TitanTheme.violetBright }
            Text {
                Layout.fillWidth: true
                text: "Audio Output Device"
                font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeBody; font.weight: Font.DemiBold
                color: TitanTheme.textPrimary; renderType: Text.NativeRendering
            }
            Rectangle {
                width: 22; height: 22; radius: 6; color: "transparent"
                TitanIcon { anchors.centerIn: parent; name: "close"; size: 11; color: TitanTheme.textMuted }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.closeRequested() }
            }
        }

        Text {
            visible: root.audioErr.length > 0
            text: root.audioErr
            font.pixelSize: 11; color: TitanTheme.danger; renderType: Text.NativeRendering
        }

        Repeater {
            model: root.devices
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 34
                radius: 9
                color: modelData.isDefault ? TitanTheme.accentFill : (dMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
                border.width: 1
                border.color: modelData.isDefault ? TitanTheme.borderActive : TitanTheme.borderCard

                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                    TitanIcon { name: modelData.isDefault ? "check" : "volume"; size: 14; color: modelData.isDefault ? TitanTheme.violetBright : TitanTheme.textMuted }
                    Text {
                        Layout.fillWidth: true
                        text: modelData.name || "Output"
                        font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeSmall
                        font.weight: modelData.isDefault ? Font.DemiBold : Font.Normal
                        color: TitanTheme.textPrimary; elide: Text.ElideRight; renderType: Text.NativeRendering
                    }
                }

                MouseArea {
                    id: dMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.setDefaultOutput(modelData.id)
                        root.closeRequested()
                    }
                }
            }
        }

        Text {
            visible: root.devices.length === 0 && root.audioErr.length === 0
            text: "No audio output sinks detected"
            font.pixelSize: 11; color: TitanTheme.textMuted; renderType: Text.NativeRendering
        }
    }
}

