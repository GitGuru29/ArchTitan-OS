import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "../style"

/**
 * TitanWifiDrawer — Inline Violet-Glass Wi-Fi Network Picker (100% Vector Icons).
 */
ColumnLayout {
    id: root

    signal closeRequested()

    property string pendingSsid: ""
    readonly property bool wifiOn:     (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.wifiEnabled : false
    readonly property bool scanning:   (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.isScanning : false
    readonly property bool connecting: (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.isConnecting : false
    readonly property string statusMsg:(typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.statusMessage : ""
    readonly property var networks:    (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.wifiList : []

    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 10

    onVisibleChanged: {
        if (visible && typeof networkCtrl !== "undefined" && networkCtrl && networkCtrl.wifiEnabled) {
            pendingSsid = ""
            networkCtrl.scanNetworks()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            radius: 9
            color: backMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard

            TitanIcon { anchors.centerIn: parent; name: "chevron-left"; size: 14; color: TitanTheme.textPrimary }
            MouseArea { id: backMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.closeRequested() }
        }

        Text {
            Layout.fillWidth: true
            text: "Wi-Fi Networks"
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeTitle
            font.weight: Font.DemiBold
            color: TitanTheme.textPrimary
            renderType: Text.NativeRendering
        }

        Rectangle {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            radius: 9
            color: scanMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard
            opacity: root.wifiOn ? 1.0 : 0.4

            TitanIcon { anchors.centerIn: parent; name: "refresh"; size: 14; color: root.scanning ? TitanTheme.violetBright : TitanTheme.textSecondary }
            MouseArea {
                id: scanMa; anchors.fill: parent; enabled: root.wifiOn && !root.scanning; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.scanNetworks()
            }
        }

        Rectangle {
            Layout.preferredWidth: 40
            Layout.preferredHeight: 22
            radius: 11
            color: root.wifiOn ? TitanTheme.violet : TitanTheme.bgTrack
            Behavior on color { ColorAnimation { duration: 150 } }

            Rectangle {
                width: 16; height: 16; radius: 8
                anchors.verticalCenter: parent.verticalCenter
                x: root.wifiOn ? parent.width - width - 3 : 3
                color: TitanTheme.accentFg
                Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
            }

            MouseArea {
                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.toggleWifi()
            }
        }
    }

    Text {
        visible: root.scanning || root.connecting || root.statusMsg.length > 0
        Layout.fillWidth: true
        text: root.connecting ? "Connecting..." : (root.scanning ? "Scanning nearby networks..." : root.statusMsg)
        font.family: TitanTheme.fontFamily
        font.pixelSize: TitanTheme.sizeSmall
        color: TitanTheme.violetBright
        elide: Text.ElideRight
        renderType: Text.NativeRendering
    }

    // Inline password prompt
    Rectangle {
        visible: root.pendingSsid.length > 0
        Layout.fillWidth: true
        implicitHeight: pwdCol.implicitHeight + 18
        radius: TitanTheme.radiusCard
        color: TitanTheme.accentFill
        border.width: 1
        border.color: TitanTheme.borderActive

        ColumnLayout {
            id: pwdCol
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 9
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: "Password for " + root.pendingSsid
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TextField {
                    id: pwdInput
                    Layout.fillWidth: true
                    implicitHeight: 34
                    echoMode: TextInput.Password
                    placeholderText: "Enter Wi-Fi password"
                    color: TitanTheme.textPrimary
                    placeholderTextColor: TitanTheme.textMuted
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeBody
                    background: Rectangle {
                        radius: 9
                        color: TitanTheme.bgInset
                        border.width: 1
                        border.color: pwdInput.activeFocus ? TitanTheme.borderActive : TitanTheme.borderCard
                    }
                    onAccepted: {
                        if (typeof networkCtrl !== "undefined" && networkCtrl)
                            networkCtrl.connectToNetwork(root.pendingSsid, pwdInput.text)
                        pwdInput.text = ""
                        root.pendingSsid = ""
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 72
                    Layout.preferredHeight: 34
                    radius: 9
                    color: TitanTheme.violet
                    Text { anchors.centerIn: parent; text: "Connect"; font.pixelSize: 12; font.weight: Font.DemiBold; color: TitanTheme.accentFg }
                    MouseArea {
                        anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (typeof networkCtrl !== "undefined" && networkCtrl)
                                networkCtrl.connectToNetwork(root.pendingSsid, pwdInput.text)
                            pwdInput.text = ""
                            root.pendingSsid = ""
                        }
                    }
                }
            }
        }
    }

    ListView {
        id: netList
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 7
        boundsBehavior: Flickable.StopAtBounds
        model: root.wifiOn ? root.networks : []

        delegate: Rectangle {
            width: netList.width
            implicitHeight: 48
            radius: 13
            color: modelData.inUse ? TitanTheme.accentFill
                 : (rowMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
            border.width: 1
            border.color: modelData.inUse ? TitanTheme.borderActive : TitanTheme.borderCard

            MouseArea {
                id: rowMa
                anchors.fill: parent
                enabled: !root.connecting && !modelData.inUse
                hoverEnabled: true
                cursorShape: (!root.connecting && !modelData.inUse) ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: {
                    if (modelData.isProtected) {
                        root.pendingSsid = modelData.ssid
                        pwdInput.text = ""
                        pwdInput.forceActiveFocus()
                    } else {
                        if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.connectToNetwork(modelData.ssid, "")
                    }
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                TitanIcon { name: "wifi"; size: 17; color: modelData.inUse ? TitanTheme.violetBright : TitanTheme.textSecondary }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text {
                        Layout.fillWidth: true
                        text: modelData.ssid || ""
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: modelData.inUse ? Font.DemiBold : Font.Medium
                        color: TitanTheme.textPrimary
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }
                    Text {
                        text: modelData.inUse ? "Connected"
                            : (modelData.isProtected ? (modelData.security || "Secured") : "Open")
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                        color: modelData.inUse ? TitanTheme.violetBright : TitanTheme.textMuted
                        renderType: Text.NativeRendering
                    }
                }

                Rectangle {
                    visible: !!modelData.inUse
                    Layout.preferredWidth: disconnectLbl.implicitWidth + 16
                    Layout.preferredHeight: 24
                    radius: 7
                    color: disconnectMa.containsMouse ? TitanTheme.dangerRim : TitanTheme.dangerFill
                    border.width: 1
                    border.color: TitanTheme.dangerRim

                    Text {
                        id: disconnectLbl
                        anchors.centerIn: parent
                        text: "Disconnect"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeSmall
                        font.weight: Font.Medium
                        color: TitanTheme.danger
                        renderType: Text.NativeRendering
                    }

                    MouseArea {
                        id: disconnectMa
                        anchors.fill: parent
                        enabled: !root.connecting
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (typeof networkCtrl !== "undefined" && networkCtrl)
                                networkCtrl.disconnectNetwork()
                        }
                    }
                }

                TitanIcon { visible: !!modelData.isProtected && !modelData.inUse; name: "lock"; size: 13; color: TitanTheme.textMuted }

                Text {
                    text: (modelData.signal || 0) + "%"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }
            }
        }
    }
}
