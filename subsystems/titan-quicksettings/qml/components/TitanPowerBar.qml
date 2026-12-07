import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanPowerBar — Sleek Inline Session & Power Action Strip.
 *
 * Replaces the full-screen OneUIPowerMenu with a clean horizontal bar
 * (Lock · Sleep · Logout · Reboot · Shutdown) directly under the deck header.
 */
Rectangle {
    id: root

    signal closePanelRequested()

    Layout.fillWidth: true
    implicitHeight: 54
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: TitanTheme.borderHover

    component PowerBtn: Rectangle {
        id: pb
        property string glyph: ""
        property string label: ""
        property bool destructive: false
        signal triggered()

        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: 9
        color: ma.containsMouse
            ? (destructive ? TitanTheme.dangerFill : TitanTheme.bgCardHover)
            : "transparent"
        border.width: ma.containsMouse ? 1 : 0
        border.color: destructive ? TitanTheme.dangerRim : TitanTheme.borderHover

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 2

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: pb.glyph
                font.family: TitanTheme.monoFamily
                font.pixelSize: 14
                color: pb.destructive
                    ? (ma.containsMouse ? TitanTheme.danger : TitanTheme.textSecondary)
                    : (ma.containsMouse ? TitanTheme.accent : TitanTheme.textPrimary)
                renderType: Text.NativeRendering
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: pb.label
                font.family: TitanTheme.fontFamily
                font.pixelSize: 10
                font.weight: Font.Medium
                color: pb.destructive && ma.containsMouse ? TitanTheme.danger : TitanTheme.textMuted
                renderType: Text.NativeRendering
            }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                root.closePanelRequested()
                pb.triggered()
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 5
        spacing: 4

        PowerBtn {
            glyph: "\uf023"
            label: "Lock"
            onTriggered: if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.lockSession()
        }
        PowerBtn {
            glyph: "\uf186"
            label: "Sleep"
            onTriggered: if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.suspendSession()
        }
        PowerBtn {
            glyph: "\uf2f5"
            label: "Logout"
            onTriggered: if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.logoutSession()
        }
        PowerBtn {
            glyph: "\uf021"
            label: "Reboot"
            destructive: true
            onTriggered: if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.rebootSystem()
        }
        PowerBtn {
            glyph: "\uf011"
            label: "Power"
            destructive: true
            onTriggered: if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.poweroffSystem()
        }
    }
}
