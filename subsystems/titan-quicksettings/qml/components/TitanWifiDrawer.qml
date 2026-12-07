import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "../style"

/**
 * TitanWifiDrawer — Clean Inline ArchTitan Wi-Fi Network Picker.
 *
 * Replaces OneUIWifiPage with a fast, focused Liquid Glass network list:
 * back button, Wi-Fi power toggle, rescan trigger, active connection banner,
 * signal-strength list, and inline password prompt for secured networks.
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
    spacing: 10

    onVisibleChanged: {
        if (visible && typeof networkCtrl !== "undefined" && networkCtrl && networkCtrl.wifiEnabled) {
            pendingSsid = ""
            networkCtrl.scanNetworks()
        }
    }

    function signalGlyph(sig) {
        if (sig >= 75) return "\udb82\udd28" // wifi-4
        if (sig >= 50) return "\udb82\udd25" // wifi-3
        if (sig >= 25) return "\udb82\udd22" // wifi-2
        return "\udb82\udd1f"                // wifi-1
    }

    // Header row: Back + Title + Rescan + Wi-Fi Switch
    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: 8
            color: backMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard

            Text {
                anchors.centerIn: parent
                text: "\uf053" // chevron-left
                font.family: TitanTheme.monoFamily
                font.pixelSize: 12
                color: TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }

            MouseArea {
                id: backMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.closeRequested()
            }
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

        // Rescan button
        Rectangle {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: 8
            color: scanMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard
            opacity: root.wifiOn ? 1.0 : 0.4

            Text {
                anchors.centerIn: parent
                text: "\uf021" // sync
                font.family: TitanTheme.monoFamily
                font.pixelSize: 12
                color: root.scanning ? TitanTheme.accent : TitanTheme.textSecondary
                renderType: Text.NativeRendering
            }

            MouseArea {
                id: scanMa
                anchors.fill: parent
                enabled: root.wifiOn && !root.scanning
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.scanNetworks()
            }
        }

        // Power toggle switch
        Rectangle {
            Layout.preferredWidth: 36
            Layout.preferredHeight: 20
            radius: 10
            color: root.wifiOn ? TitanTheme.accent : TitanTheme.bgTrack
            Behavior on color { ColorAnimation { duration: 150 } }

            Rectangle {
                width: 14
                height: 14
                radius: 7
                anchors.verticalCenter: parent.verticalCenter
                x: root.wifiOn ? parent.width - width - 3 : 3
                color: "#FFFFFF"
                Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.toggleWifi()
            }
        }
    }

    // Optional status line (scanning / connecting / feedback)
    Text {
        visible: root.scanning || root.connecting || root.statusMsg.length > 0
        Layout.fillWidth: true
        text: root.connecting ? "Connecting..." : (root.scanning ? "Scanning nearby networks..." : root.statusMsg)
        font.family: TitanTheme.fontFamily
        font.pixelSize: TitanTheme.sizeSmall
        color: TitanTheme.accent
        elide: Text.ElideRight
        renderType: Text.NativeRendering
    }

    // Inline password prompt when selecting a protected SSID
    Rectangle {
        visible: root.pendingSsid.length > 0
        Layout.fillWidth: true
        implicitHeight: pwdCol.implicitHeight + 18
        radius: TitanTheme.radiusTile
        color: TitanTheme.accentFill
        border.width: 1
        border.color: TitanTheme.accentRim

        ColumnLayout {
            id: pwdCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 9
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: "Password for " + root.pendingSsid
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                TextField {
                    id: pwdInput
                    Layout.fillWidth: true
                    implicitHeight: 32
                    echoMode: TextInput.Password
                    placeholderText: "Enter Wi-Fi password"
                    color: TitanTheme.textPrimary
                    placeholderTextColor: TitanTheme.textMuted
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeBody
                    background: Rectangle {
                        radius: 8
                        color: TitanTheme.bgCard
                        border.width: 1
                        border.color: pwdInput.activeFocus ? TitanTheme.accent : TitanTheme.borderCard
                    }
                    onAccepted: {
                        if (typeof networkCtrl !== "undefined" && networkCtrl) {
                            networkCtrl.connectToNetwork(root.pendingSsid, pwdInput.text)
                        }
                        pwdInput.text = ""
                        root.pendingSsid = ""
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 68
                    Layout.preferredHeight: 32
                    radius: 8
                    color: TitanTheme.accent

                    Text {
                        anchors.centerIn: parent
                        text: "Join"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: Font.DemiBold
                        color: TitanTheme.accentFg
                        renderType: Text.NativeRendering
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (typeof networkCtrl !== "undefined" && networkCtrl) {
                                networkCtrl.connectToNetwork(root.pendingSsid, pwdInput.text)
                            }
                            pwdInput.text = ""
                            root.pendingSsid = ""
                        }
                    }
                }
            }
        }
    }

    // Network list
    ListView {
        id: netList
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(340, Math.max(140, contentHeight))
        clip: true
        spacing: 6
        boundsBehavior: Flickable.StopAtBounds
        model: root.wifiOn ? root.networks : []

        delegate: Rectangle {
            width: netList.width
            implicitHeight: 44
            radius: TitanTheme.radiusButton
            color: modelData.inUse ? TitanTheme.accentFill
                 : (rowMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
            border.width: 1
            border.color: modelData.inUse ? TitanTheme.accentRim : TitanTheme.borderCard

            MouseArea {
                id: rowMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (modelData.inUse) {
                        if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.disconnectNetwork()
                    } else if (modelData.isProtected) {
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
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10

                Text {
                    text: root.signalGlyph(modelData.signal || 0)
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 15
                    color: modelData.inUse ? TitanTheme.accent : TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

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
                        Layout.fillWidth: true
                        text: modelData.inUse ? "Connected · click to disconnect"
                            : (modelData.isProtected ? (modelData.security || "Secured") : "Open")
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                        color: modelData.inUse ? TitanTheme.accent : TitanTheme.textMuted
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }
                }

                Text {
                    visible: !!modelData.isProtected && !modelData.inUse
                    text: "\uf023" // lock
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 11
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }

                Text {
                    text: (modelData.signal || 0) + "%"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: TitanTheme.sizeCaption
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }
            }
        }
    }
}
