import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

ScrollView {
    id: root
    contentWidth: -1
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    Component.onCompleted: {
        if (contentItem) {
            contentItem.boundsBehavior = Flickable.StopAtBounds
            contentItem.pixelAligned = true
            contentItem.flickDeceleration = 3200
            contentItem.maximumFlickVelocity = 2600
        }
    }

    property color textHigh: TitanTheme.textHigh
    property color textMid:  TitanTheme.textMid
    property color textSub:  TitanTheme.textLow
    property color textLow:  TitanTheme.textLow
    property color accent:   TitanTheme.accent
    property color green:    TitanTheme.success
    property color red:      TitanTheme.danger
    property string toastText: ""
    property bool toastIsError: false

    Timer {
        id: toastTimer
        interval: 4000
        onTriggered: root.toastText = ""
    }

    Connections {
        target: SecurityManager
        function onActionMessage(ok, message) {
            root.toastText = message
            root.toastIsError = !ok
            toastTimer.restart()
        }
    }

    ColumnLayout {
        width: root.availableWidth
        spacing: 0

        Item { height: 20 }

        // ── Page Header ──────────────────────────────────────────
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24
            spacing: 4

            Text {
                text: "Security"
                font { pixelSize: 22; family: "Inter" }
                font.weight: Font.Bold
                color: root.textHigh
            }
        }

        Item { height: 20 }

        // ── Top Stats Bar ──────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24
            height: 76; radius: TitanTheme.radiusBento
            color: TitanTheme.bgCard
            border.width: 1; border.color: TitanTheme.borderCard

            RowLayout {
                anchors.fill: parent
                spacing: 0

                // AUTOLOCK
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    Layout.leftMargin: 16
                    spacing: 4

                    Text {
                        text: "AUTOLOCK"
                        font { pixelSize: 9; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    Text {
                        text: SettingsBackend.autolockEnabled 
                              ? "On · " + Math.floor(SettingsBackend.autolockDelay / 60) + "m"
                              : "Off"
                        font { pixelSize: 20; family: "Inter" }
                        font.weight: Font.Bold
                        color: SettingsBackend.autolockEnabled ? root.green : root.textSub
                    }
                }

                Rectangle { width: 1; height: 44; color: globalBorder1 }

                // FEATURES ACTIVE
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    Layout.leftMargin: 16
                    spacing: 4

                    Text {
                        text: "FEATURES ACTIVE"
                        font { pixelSize: 9; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    Row {
                        spacing: 2
                        Text {
                            text: SecurityManager.checking ? "…" : SecurityManager.activeFeatureCount.toString()
                            font { pixelSize: 22; family: "Inter" }
                            font.weight: Font.Bold
                            color: root.textHigh
                            anchors.baseline: slashFourText.baseline
                        }
                        Text {
                            id: slashFourText
                            text: "/4"
                            font { pixelSize: 13; family: "Inter" }
                            color: root.textSub
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 3
                        }
                    }
                }

                Rectangle { width: 1; height: 44; color: globalBorder1 }

                // SANDBOX
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    Layout.leftMargin: 16
                    spacing: 4

                    Text {
                        text: "SANDBOX"
                        font { pixelSize: 9; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    Text {
                        text: !SecurityManager.sandboxAvailable
                              ? "Unavailable"
                              : (SecurityManager.runningSandboxCount > 0
                                 ? (SecurityManager.runningSandboxCount + " active")
                                 : (SecurityManager.policyCount + " policies"))
                        font { pixelSize: 20; family: "Inter" }
                        font.weight: Font.Bold
                        color: SecurityManager.sandboxAvailable ? root.green : root.red
                    }
                }

                Rectangle { width: 1; height: 44; color: globalBorder1 }

                // DISK ENCRYPTION
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    Layout.leftMargin: 16; Layout.rightMargin: 16
                    spacing: 4

                    Text {
                        text: "DISK ENCRYPTION"
                        font { pixelSize: 9; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    Text {
                        text: SecurityManager.diskEncryptionEnabled ? "Active (LUKS)" : "Inactive"
                        font { pixelSize: 20; family: "Inter" }
                        font.weight: Font.Bold
                        color: SecurityManager.diskEncryptionEnabled ? root.green : root.red
                    }
                }
            }
        }

        Item { height: 24 }

        // ── 2-Column Main Section ──────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24
            spacing: 24
            Layout.alignment: Qt.AlignTop

            // Left Column (Screen Lock, Appearance, Quick Actions)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 580
                spacing: 24
                Layout.alignment: Qt.AlignTop

                // SCREEN LOCK
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    Text {
                        text: "SCREEN LOCK"
                        font { pixelSize: 10; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    // Screen Autolock
                    RowLayout {
                        Layout.fillWidth: true

                        ColumnLayout {
                            spacing: 4
                            Layout.fillWidth: true

                            Text {
                                text: "Screen autolock"
                                font { pixelSize: 14; family: "Inter" }
                                color: root.textHigh
                            }
                            Text {
                                text: "Lock when idle via hypridle"
                                font { pixelSize: 12; family: "Inter" }
                                color: root.textSub
                            }
                        }
                        Item { width: 8 }
                        TitanSwitch {
                            onColor: root.accent
                            checked: SettingsBackend.autolockEnabled
                            onCheckedChanged: SettingsBackend.autolockEnabled = checked
                        }
                    }

                    // Lock After
                    RowLayout {
                        Layout.fillWidth: true
                        opacity: SettingsBackend.autolockEnabled ? 1.0 : 0.4

                        ColumnLayout {
                            spacing: 4
                            Layout.fillWidth: true

                            Text {
                                text: "Lock after"
                                font { pixelSize: 14; family: "Inter" }
                                color: root.textHigh
                            }
                            Text {
                                text: "Idle time before screen locks"
                                font { pixelSize: 12; family: "Inter" }
                                color: root.textSub
                            }
                        }
                        Item { width: 8 }
                        
                        // Clickable delay selector button
                        Rectangle {
                            height: 28; width: 56; radius: 6
                            color: TitanTheme.surface0
                            border.width: 1; border.color: globalBorder0

                            Text {
                                anchors.centerIn: parent
                                text: Math.floor(SettingsBackend.autolockDelay / 60) + "m"
                                font { pixelSize: 13; family: "Inter" }
                                font.weight: Font.Medium
                                color: root.accent
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                enabled: SettingsBackend.autolockEnabled
                                onClicked: {
                                    var current = SettingsBackend.autolockDelay;
                                    if (current >= 1800) SettingsBackend.autolockDelay = 60;
                                    else if (current >= 900) SettingsBackend.autolockDelay = 1800;
                                    else if (current >= 600) SettingsBackend.autolockDelay = 900;
                                    else if (current >= 300) SettingsBackend.autolockDelay = 600;
                                    else if (current >= 120) SettingsBackend.autolockDelay = 300;
                                    else SettingsBackend.autolockDelay = 120;
                                }
                            }
                        }
                    }

                    // Lock on Screen Off
                    RowLayout {
                        Layout.fillWidth: true

                        ColumnLayout {
                            spacing: 4
                            Layout.fillWidth: true

                            Text {
                                text: "Lock on screen off"
                                font { pixelSize: 14; family: "Inter" }
                                color: root.textHigh
                            }
                            Text {
                                text: "Password required immediately"
                                font { pixelSize: 12; family: "Inter" }
                                color: root.textSub
                            }
                        }
                        Item { width: 8 }
                        TitanSwitch {
                            onColor: root.accent
                            checked: SettingsBackend.lockOnScreenOff
                            onCheckedChanged: SettingsBackend.lockOnScreenOff = checked
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: globalBorder1 }

                // LOCKSCREEN APPEARANCE
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    Text {
                        text: "LOCKSCREEN APPEARANCE"
                        font { pixelSize: 10; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    // Blur Background
                    RowLayout {
                        Layout.fillWidth: true

                        ColumnLayout {
                            spacing: 4
                            Layout.fillWidth: true

                            Text {
                                text: "Blur background"
                                font { pixelSize: 14; family: "Inter" }
                                color: root.textHigh
                            }
                            Text {
                                text: "Blur the wallpaper behind the lockscreen"
                                font { pixelSize: 12; family: "Inter" }
                                color: root.textSub
                            }
                        }
                        Item { width: 8 }
                        TitanSwitch {
                            onColor: root.accent
                            checked: SettingsBackend.lockscreenBlur
                            onCheckedChanged: SettingsBackend.lockscreenBlur = checked
                        }
                    }

                    // Ring Color
                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "Ring color"
                            font { pixelSize: 14; family: "Inter" }
                            color: root.textHigh
                            Layout.fillWidth: true
                        }

                        Row {
                            spacing: 10
                            Repeater {
                                model: [
                                    { colorHex: SettingsBackend.accentColor.replace("#", ""), val: SettingsBackend.accentColor.replace("#", "") },
                                    { colorHex: "4CAF82", val: "4CAF82" },
                                    { colorHex: "E05C6A", val: "E05C6A" },
                                    { colorHex: "FFFFFF", val: "default" }
                                ]
                                delegate: Rectangle {
                                    width: 28; height: 28; radius: 14
                                    color: "#" + modelData.colorHex
                                    border.width: SettingsBackend.lockscreenRingColor === modelData.val ? 2 : 1
                                    border.color: SettingsBackend.lockscreenRingColor === modelData.val ? root.textHigh : globalBorder0

                                    MouseArea {
                                        anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                        onClicked: SettingsBackend.lockscreenRingColor = modelData.val
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: globalBorder1 }

                // QUICK ACTIONS
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: "QUICK ACTIONS"
                        font { pixelSize: 10; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        // Lock screen button
                        Rectangle {
                            Layout.fillWidth: true; height: 48; radius: 8
                            color: lockArea.containsMouse ? TitanTheme.surface1 : TitanTheme.bg4
                            border.width: 1; border.color: globalBorder0
                            Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

                            Text {
                                anchors.centerIn: parent
                                text: "Lock screen"
                                font { pixelSize: 13; family: "Inter" }
                                font.weight: Font.Medium
                                color: root.textHigh
                            }

                            MouseArea {
                                id: lockArea
                                anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: SecurityManager.lockNow()
                            }
                        }

                        // Change password button
                        Rectangle {
                            Layout.fillWidth: true; height: 48; radius: 8
                            color: pwdArea.containsMouse ? TitanTheme.surface1 : TitanTheme.bg4
                            border.width: 1; border.color: globalBorder0
                            Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

                            Text {
                                anchors.centerIn: parent
                                text: "Change password"
                                font { pixelSize: 13; family: "Inter" }
                                font.weight: Font.Medium
                                color: root.textHigh
                            }

                            MouseArea {
                                id: pwdArea
                                anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: SecurityManager.launchChangePassword()
                            }
                        }
                    }
                }
            }

            // Right Column (Security Features, Sandbox Containers)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 360
                spacing: 24
                Layout.alignment: Qt.AlignTop

                // SECURITY FEATURES
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "SECURITY FEATURES"
                            font { pixelSize: 10; family: "Inter" }
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.2
                            color: root.textSub
                            Layout.fillWidth: true
                        }
                        TitanButton {
                            text: SecurityManager.checking ? "Scanning…" : "Rescan"
                            variant: "ghost"
                            enabled: !SecurityManager.checking
                            onClicked: SecurityManager.refresh()
                        }
                    }

                    Repeater {
                        model: [
                            { label: "Titan sandbox",       enabled: SecurityManager.sandboxAvailable      },
                            { label: "Secure Boot",         enabled: SecurityManager.secureBootEnabled     },
                            { label: "Disk encryption",     enabled: SecurityManager.diskEncryptionEnabled },
                            {
                                label: SecurityManager.firewallBackend !== ""
                                       ? ("Firewall (" + SecurityManager.firewallBackend + ")")
                                       : "Firewall",
                                enabled: SecurityManager.firewallActive
                            }
                        ]
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            height: 32

                            Text {
                                text: modelData.label
                                font { pixelSize: 14; family: "Inter" }
                                color: root.textHigh
                                Layout.fillWidth: true
                            }

                            Rectangle {
                                height: 24; width: badgeText.implicitWidth + 20; radius: 6
                                color: modelData.enabled
                                       ? Qt.rgba(TitanTheme.success.r, TitanTheme.success.g, TitanTheme.success.b, 0.15)
                                       : Qt.rgba(TitanTheme.danger.r, TitanTheme.danger.g, TitanTheme.danger.b, 0.15)

                                Text {
                                    id: badgeText
                                    anchors.centerIn: parent
                                    text: modelData.enabled ? "Active" : "Inactive"
                                    font { pixelSize: 11; family: "Inter" }
                                    font.weight: Font.Medium
                                    color: modelData.enabled ? root.green : root.red
                                }
                            }
                        }
                    }
                }

                // SANDBOX POLICIES & ACTIVE SANDBOXES
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: SecurityManager.runningSandboxCount > 0 ? "ACTIVE SANDBOXES" : "SANDBOX POLICIES"
                        font { pixelSize: 10; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textSub
                    }

                    Repeater {
                        model: SecurityManager.runningSandboxCount > 0
                               ? SecurityManager.runningSandboxes
                               : SecurityManager.sandboxPolicies
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            height: 28

                            Text {
                                text: SecurityManager.runningSandboxCount > 0
                                      ? modelData
                                      : (modelData.name + ".toml")
                                font { pixelSize: 13; family: "Monospace" }
                                color: root.textHigh
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            Text {
                                text: SecurityManager.runningSandboxCount > 0
                                      ? "Running"
                                      : modelData.network
                                font { pixelSize: 12; family: "Inter" }
                                font.weight: Font.Medium
                                color: SecurityManager.runningSandboxCount > 0
                                       ? root.green
                                       : (modelData.network === "Offline" ? root.accent : root.textSub)
                            }
                        }
                    }

                    Text {
                        visible: SecurityManager.runningSandboxCount === 0 && SecurityManager.policyCount === 0
                        text: "No sandbox policies found in /etc/titan-sandbox/policies"
                        font { pixelSize: 12; family: "Inter" }
                        color: root.textSub
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Item { height: 4 }

                    // Inspect sandbox policies button
                    Rectangle {
                        Layout.fillWidth: true; height: 44; radius: 8
                        color: shellArea.containsMouse ? TitanTheme.accentSoft : TitanTheme.accentSofter
                        border.width: 1; border.color: Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.4)
                        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

                        Text {
                            anchors.centerIn: parent
                            text: "Inspect sandbox policies"
                            font { pixelSize: 13; family: "Inter" }
                            font.weight: Font.Medium
                            color: root.accent
                        }

                        MouseArea {
                            id: shellArea
                            anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: SecurityManager.launchSandboxInspector()
                        }
                    }

                    Text {
                        visible: root.toastText !== ""
                        text: root.toastText
                        font { pixelSize: 12; family: "Inter"; weight: Font.Medium }
                        color: root.toastIsError ? root.red : root.green
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Item { height: 28 }
    }
}
