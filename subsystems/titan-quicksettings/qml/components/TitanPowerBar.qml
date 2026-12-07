import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanPowerBar — Deliberate Session & Power Confirmation Strip (100% Vector Icons).
 *
 * Requires explicit confirmation for destructive actions (Reboot / Power Off)
 * and is disabled automatically while Edit Controls mode is active.
 */
Rectangle {
    id: root

    signal closePanelRequested()
    signal dismissBarRequested()

    property string confirmAction: "" // "" | "reboot" | "poweroff"

    Layout.fillWidth: true
    implicitHeight: 54
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgInset
    border.width: 1
    border.color: confirmAction.length > 0 ? TitanTheme.dangerRim : TitanTheme.borderHover

    component PwrBtn: Rectangle {
        id: pb
        property string iconName: ""
        property string label: ""
        property bool destructive: false
        signal triggered()

        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: 10
        color: ma.containsMouse
            ? (destructive ? TitanTheme.dangerFill : TitanTheme.bgCardHover)
            : "transparent"
        border.width: ma.containsMouse ? 1 : 0
        border.color: destructive ? TitanTheme.dangerRim : TitanTheme.borderHover

        RowLayout {
            anchors.centerIn: parent
            spacing: 7

            TitanIcon {
                name: pb.iconName
                size: 15
                color: pb.destructive
                    ? (ma.containsMouse ? TitanTheme.danger : TitanTheme.textSecondary)
                    : (ma.containsMouse ? TitanTheme.violetBright : TitanTheme.textPrimary)
            }

            Text {
                text: pb.label
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeBody
                font.weight: Font.Medium
                color: pb.destructive && ma.containsMouse ? TitanTheme.danger : TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: pb.triggered()
        }
    }

    // Normal 5-action row
    RowLayout {
        visible: root.confirmAction.length === 0
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        PwrBtn {
            iconName: "lock"; label: "Lock"
            onTriggered: {
                root.closePanelRequested()
                if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.lockSession()
            }
        }
        PwrBtn {
            iconName: "moon"; label: "Sleep"
            onTriggered: {
                root.closePanelRequested()
                if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.suspendSession()
            }
        }
        PwrBtn {
            iconName: "logout"; label: "Log Out"
            onTriggered: {
                root.closePanelRequested()
                if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.logoutSession()
            }
        }
        PwrBtn {
            iconName: "refresh"; label: "Reboot"; destructive: true
            onTriggered: root.confirmAction = "reboot"
        }
        PwrBtn {
            iconName: "power"; label: "Shut Down"; destructive: true
            onTriggered: root.confirmAction = "poweroff"
        }
    }

    // Deliberate confirmation row for Reboot / Shut Down
    RowLayout {
        visible: root.confirmAction.length > 0
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 10

        TitanIcon { name: "power"; size: 17; color: TitanTheme.danger }

        Text {
            Layout.fillWidth: true
            text: root.confirmAction === "reboot" ? "Confirm system reboot?" : "Confirm system shut down?"
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeHeading
            font.weight: Font.DemiBold
            color: TitanTheme.textPrimary
            renderType: Text.NativeRendering
        }

        Rectangle {
            Layout.preferredWidth: 74; Layout.preferredHeight: 32; radius: 9
            color: TitanTheme.bgCard; border.width: 1; border.color: TitanTheme.borderCard
            Text { anchors.centerIn: parent; text: "Cancel"; font.pixelSize: 12; color: TitanTheme.textSecondary }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.confirmAction = "" }
        }

        Rectangle {
            Layout.preferredWidth: 94; Layout.preferredHeight: 32; radius: 9
            color: TitanTheme.danger
            Text {
                anchors.centerIn: parent
                text: root.confirmAction === "reboot" ? "Reboot" : "Shut Down"
                font.pixelSize: 12; font.weight: Font.DemiBold; color: "#FFFFFF"
            }
            MouseArea {
                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                onClicked: {
                    const act = root.confirmAction
                    root.confirmAction = ""
                    root.closePanelRequested()
                    if (typeof systemCtrl !== "undefined" && systemCtrl) {
                        if (act === "reboot") systemCtrl.rebootSystem()
                        else systemCtrl.poweroffSystem()
                    }
                }
            }
        }
    }
}
