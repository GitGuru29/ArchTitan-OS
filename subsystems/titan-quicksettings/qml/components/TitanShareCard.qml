import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanShareCard — ArchTitan Native Nearby Device Discovery & File Sharing Hub.
 *
 * Displays real local/paired devices from ControlCenterController (no fabricated
 * devices), online/offline indicators, and inline file send confirmation + progress.
 */
Rectangle {
    id: root

    property bool editMode: false
    property bool canMoveUp: false
    property bool canMoveDown: false
    property string sizeMode: "standard"

    signal viewAllClicked()
    signal moveUpRequested()
    signal moveDownRequested()
    signal removeRequested()

    property string selectedDeviceId: ""
    property string selectedDeviceName: ""
    property string pendingFilePath: ""

    readonly property bool shareOn:        (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.shareActive : true
    readonly property bool scanning:       (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.shareScanning : false
    readonly property var devices:         (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.shareDevices : []
    readonly property bool transferActive: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.transferActive : false
    readonly property int  transferPct:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.transferProgress : 0
    readonly property string transferMsg:  (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.transferStatus : ""
    readonly property string transferErr:  (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.transferError : ""

    Layout.fillWidth: true
    implicitHeight: Math.max(118, shareCol.implicitHeight + 22)
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: editMode ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    ColumnLayout {
        id: shareCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 10

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            TitanIcon {
                name: "folder-share"
                size: 22
                color: TitanTheme.violetBright
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    text: "Titan Share"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeTitle
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }

                Text {
                    text: !root.shareOn ? "Sharing paused"
                        : (root.scanning ? "Scanning nearby devices..." : "Share files across your devices instantly.")
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: TitanTheme.textMuted
                    elide: Text.ElideRight
                    renderType: Text.NativeRendering
                }
            }

            // View All / Rescan action (wrapped in Item so MouseArea never conflicts with RowLayout!)
            Item {
                visible: !root.editMode
                Layout.preferredWidth: vaRow.implicitWidth + 8
                Layout.preferredHeight: 24

                RowLayout {
                    id: vaRow
                    anchors.centerIn: parent
                    spacing: 4

                    Text {
                        text: "Refresh"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeSmall
                        font.weight: Font.Medium
                        color: vaMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.violetBright
                        renderType: Text.NativeRendering
                    }

                    TitanIcon {
                        name: "refresh"
                        size: 12
                        color: vaMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.violetBright
                    }
                }

                MouseArea {
                    id: vaMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.refreshShareDevices()
                }
            }

            // Edit mode controls
            RowLayout {
                visible: root.editMode
                spacing: 4
                Rectangle {
                    visible: root.canMoveUp
                    width: 22; height: 22; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-up"; size: 12; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveUpRequested() }
                }
                Rectangle {
                    visible: root.canMoveDown
                    width: 22; height: 22; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-down"; size: 12; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveDownRequested() }
                }
                Rectangle {
                    width: 22; height: 22; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "close"; size: 11; color: TitanTheme.danger }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.removeRequested() }
                }
            }
        }

        // Real Device Cards Strip
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: root.devices.slice(0, 3)

                Rectangle {
                    readonly property bool isLocal: !!modelData.isLocal
                    readonly property bool isOnline: !!modelData.online
                    readonly property bool isSelected: modelData.id === root.selectedDeviceId

                    Layout.fillWidth: true
                    Layout.preferredHeight: 50
                    radius: 12
                    color: isSelected ? TitanTheme.accentFill
                         : (devMa.containsMouse && !isLocal ? TitanTheme.bgCardHover : TitanTheme.bgInset)
                    border.width: 1
                    border.color: isSelected ? TitanTheme.borderActive
                                : (devMa.containsMouse && !isLocal ? TitanTheme.borderHover : TitanTheme.borderCard)
                    opacity: isOnline ? 1.0 : 0.62

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 8

                        TitanIcon {
                            name: modelData.type || "laptop"
                            size: 19
                            color: isOnline ? TitanTheme.violetBright : TitanTheme.textMuted
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            Text {
                                Layout.fillWidth: true
                                text: modelData.name || "Device"
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeBody
                                font.weight: Font.Medium
                                color: TitanTheme.textPrimary
                                elide: Text.ElideRight
                                renderType: Text.NativeRendering
                            }

                            RowLayout {
                                spacing: 4
                                Rectangle {
                                    width: 6; height: 6; radius: 3
                                    color: isOnline ? TitanTheme.online : TitanTheme.textMuted
                                }
                                Text {
                                    text: modelData.status || "Offline"
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: TitanTheme.sizeCaption
                                    color: TitanTheme.textMuted
                                    renderType: Text.NativeRendering
                                }
                            }
                        }
                    }

                    MouseArea {
                        id: devMa
                        anchors.fill: parent
                        enabled: !root.editMode && !isLocal && isOnline
                        hoverEnabled: true
                        cursorShape: (!isLocal && isOnline) ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            root.selectedDeviceId = modelData.id
                            root.selectedDeviceName = modelData.name
                            if (typeof ccCtrl !== "undefined" && ccCtrl) {
                                root.pendingFilePath = ccCtrl.browseFileToShare()
                            }
                        }
                    }
                }
            }

            // Helpful discovery status card when no remote paired devices are nearby
            Rectangle {
                visible: root.devices.length <= 1
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                radius: 12
                color: TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8

                    TitanIcon { name: "share"; size: 16; color: TitanTheme.textMuted }

                    Text {
                        Layout.fillWidth: true
                        text: root.scanning ? "Scanning LAN..." : "No nearby devices"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeSmall
                        color: TitanTheme.textMuted
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }
                }
            }
        }

        // Explicit Transfer Confirmation / Progress / Error Bar
        Rectangle {
            visible: root.pendingFilePath.length > 0 || root.transferActive || root.transferMsg.length > 0 || root.transferErr.length > 0
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 10
            color: root.transferErr.length > 0 ? TitanTheme.dangerFill : TitanTheme.accentFill
            border.width: 1
            border.color: root.transferErr.length > 0 ? TitanTheme.dangerRim : TitanTheme.borderHover

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: root.transferErr.length > 0 ? root.transferErr
                        : (root.transferActive ? (root.transferMsg + " (" + root.transferPct + "%)")
                        : (root.pendingFilePath.length > 0 ? ("Send to " + root.selectedDeviceName + "?") : root.transferMsg))
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: root.transferErr.length > 0 ? TitanTheme.danger : TitanTheme.textPrimary
                    elide: Text.ElideMiddle
                    renderType: Text.NativeRendering
                }

                Rectangle {
                    visible: root.pendingFilePath.length > 0 && !root.transferActive
                    Layout.preferredWidth: 52
                    Layout.preferredHeight: 24
                    radius: 7
                    color: TitanTheme.violet
                    Text { anchors.centerIn: parent; text: "Send"; font.pixelSize: 11; font.weight: Font.DemiBold; color: TitanTheme.accentFg }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (typeof ccCtrl !== "undefined" && ccCtrl) {
                                ccCtrl.sendFileToDevice(root.selectedDeviceId, root.pendingFilePath)
                            }
                            root.pendingFilePath = ""
                        }
                    }
                }

                Rectangle {
                    visible: root.transferActive || root.pendingFilePath.length > 0
                    Layout.preferredWidth: 54
                    Layout.preferredHeight: 24
                    radius: 7
                    color: TitanTheme.bgInset
                    Text { anchors.centerIn: parent; text: "Cancel"; font.pixelSize: 11; color: TitanTheme.textSecondary }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.pendingFilePath = ""
                            if (root.transferActive && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cancelTransfer()
                        }
                    }
                }
            }
        }
    }
}

