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

    property string toastText: ""
    property bool toastIsError: false
    property bool showApplyReview: false
    property bool confirmWithAur: false
    property var pendingPlan: ({
        repoPackages: [],
        aurPackages: [],
        quirks: [],
        units: [],
        hasActions: false
    })

    function refreshApplyPlan() {
        pendingPlan = DriversManager.buildRecommendedPlan(confirmWithAur)
    }

    function showToast(msg, isErr) {
        toastText = msg
        toastIsError = !!isErr
        toastTimer.restart()
    }

    function statusTone(st) {
        if (st === "healthy" || st === "dkms_active") return "success"
        if (st === "quirk_recommended") return "warning"
        if (st === "firmware_missing" || st === "unbound_needs_driver" || st === "modeswitch_needed")
            return "danger"
        return "neutral"
    }

    Timer {
        id: toastTimer
        interval: 4000
        onTriggered: root.toastText = ""
    }

    Connections {
        target: DriversManager
        function onOperationFinished(ok, message) {
            root.showToast(message, !ok)
        }
    }

    ColumnLayout {
        width: root.availableWidth
        spacing: 0

        Item { Layout.preferredHeight: 20 }

        // ── Header Bar ─────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    text: "Hardware & Drivers"
                    font { pixelSize: 22; family: TitanTheme.fontFamily; weight: Font.Bold }
                    color: TitanTheme.textHigh
                }
                Text {
                    text: "Detects Realtek, Broadcom, NVIDIA/AMD/Intel GPUs, laptop, and VM hardware and provisions firmware, DKMS drivers, services, and quirks."
                    font { pixelSize: 12; family: TitanTheme.fontFamily }
                    color: TitanTheme.textLow
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            RowLayout {
                spacing: 8
                Text {
                    text: "Show all buses"
                    font { pixelSize: 12; family: TitanTheme.fontFamily; weight: Font.Medium }
                    color: TitanTheme.textMid
                }
                TitanSwitch {
                    checked: DriversManager.showAllDevices
                    enabled: !DriversManager.busy
                    onToggled: DriversManager.showAllDevices = checked
                }
            }

            TitanButton {
                text: "Rescan"
                variant: "secondary"
                enabled: !DriversManager.busy
                onClicked: DriversManager.refresh()
            }

            TitanButton {
                text: DriversManager.busy ? "Applying..." : "Fix & Apply All"
                variant: "primary"
                enabled: !DriversManager.busy && DriversManager.attentionCount > 0
                onClicked: {
                    root.refreshApplyPlan()
                    root.showApplyReview = true
                }
            }
        }

        Item { Layout.preferredHeight: 14; visible: root.showApplyReview }

        // ── Review & Confirm Driver Changes Card ──────────────────
        SettingsCard {
            visible: root.showApplyReview
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            title: "Review Recommended Changes"

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: root.pendingPlan.repoPackages && root.pendingPlan.repoPackages.length > 0
                          ? ("Official repo packages: " + root.pendingPlan.repoPackages.join(", "))
                          : "Official repo packages: None missing"
                    font { pixelSize: 12; family: TitanTheme.fontFamily }
                    color: TitanTheme.textMid
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                Text {
                    visible: root.pendingPlan.quirks && root.pendingPlan.quirks.length > 0
                    text: "Modprobe quirks: " + (root.pendingPlan.quirks ? root.pendingPlan.quirks.join(", ") : "")
                    font { pixelSize: 12; family: TitanTheme.monoFamily }
                    color: TitanTheme.textMid
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                Text {
                    visible: root.pendingPlan.units && root.pendingPlan.units.length > 0
                    text: "Systemd services: " + (root.pendingPlan.units ? root.pendingPlan.units.join(", ") : "")
                    font { pixelSize: 12; family: TitanTheme.monoFamily }
                    color: TitanTheme.textMid
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            text: "Include community AUR DKMS drivers (opt-in)"
                            font { pixelSize: 12; family: TitanTheme.fontFamily; weight: Font.Medium }
                            color: TitanTheme.textHigh
                        }
                        Text {
                            text: root.confirmWithAur
                                  ? ((root.pendingPlan.aurPackages && root.pendingPlan.aurPackages.length > 0)
                                     ? ("AUR packages: " + root.pendingPlan.aurPackages.join(", "))
                                     : "No uninstalled AUR DKMS packages pending")
                                  : "Disabled by default — only official repo packages and quirks will apply."
                            font { pixelSize: 11; family: TitanTheme.fontFamily }
                            color: TitanTheme.textLow
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }

                    TitanSwitch {
                        checked: root.confirmWithAur
                        enabled: !DriversManager.busy
                        onToggled: {
                            root.confirmWithAur = checked
                            root.refreshApplyPlan()
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Item { Layout.fillWidth: true }
                    TitanButton {
                        text: "Cancel"
                        variant: "secondary"
                        enabled: !DriversManager.busy
                        onClicked: root.showApplyReview = false
                    }
                    TitanButton {
                        text: "Confirm & Apply"
                        variant: "primary"
                        enabled: !DriversManager.busy && !!root.pendingPlan.hasActions
                        onClicked: {
                            root.showApplyReview = false
                            DriversManager.applyRecommended(root.confirmWithAur)
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 18 }

        // ── Summary Bento Bar ──────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            Layout.preferredHeight: 76
            radius: TitanTheme.radiusBento
            color: TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard

            RowLayout {
                anchors { fill: parent; leftMargin: 18; rightMargin: 18 }
                spacing: 20

                // Kernel
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 3

                    Text {
                        text: "KERNEL"
                        font { pixelSize: 10; family: TitanTheme.fontFamily; weight: Font.DemiBold; letterSpacing: 1.0 }
                        color: TitanTheme.textLow
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: DriversManager.kernelVersion !== "" ? DriversManager.kernelVersion : "Unknown"
                        font { pixelSize: 14; family: TitanTheme.fontFamily; weight: Font.DemiBold }
                        color: TitanTheme.textHigh
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Monitored devices
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 3

                    Text {
                        text: DriversManager.showAllDevices ? "ALL BUS DEVICES" : "DETECTED HARDWARE"
                        font { pixelSize: 10; family: TitanTheme.fontFamily; weight: Font.DemiBold; letterSpacing: 1.0 }
                        color: TitanTheme.textLow
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: DriversManager.deviceCount.toString()
                        font { pixelSize: 16; family: TitanTheme.fontFamily; weight: Font.Bold }
                        color: TitanTheme.accent
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Attention needed
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 3

                    Text {
                        text: "ACTION ITEMS"
                        font { pixelSize: 10; family: TitanTheme.fontFamily; weight: Font.DemiBold; letterSpacing: 1.0 }
                        color: TitanTheme.textLow
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: DriversManager.attentionCount === 0
                              ? "All Good"
                              : (DriversManager.attentionCount + " Pending")
                        font { pixelSize: 14; family: TitanTheme.fontFamily; weight: Font.Bold }
                        color: DriversManager.attentionCount === 0 ? TitanTheme.success : TitanTheme.warning
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 14; visible: DriversManager.rebootRecommended }

        // ── Reboot Recommended Banner ──────────────────────────────
        SettingsCard {
            visible: DriversManager.rebootRecommended
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                TitanBadge {
                    text: "Reboot Recommended"
                    tone: "warning"
                }
                Text {
                    text: "Kernel module parameters or blacklists were updated. Reboot to load every driver with clean settings."
                    font { pixelSize: 12; family: TitanTheme.fontFamily }
                    color: TitanTheme.textMid
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }

        Item { Layout.preferredHeight: 16 }

        // ── Empty State ────────────────────────────────────────────
        SettingsCard {
            visible: DriversManager.deviceCount === 0
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    text: DriversManager.binaryAvailable
                          ? "No driver-managed hardware rules matched"
                          : "titan-drivers helper binary not installed"
                    font { pixelSize: 14; family: TitanTheme.fontFamily; weight: Font.DemiBold }
                    color: TitanTheme.textHigh
                }
                Text {
                    text: "Toggle 'Show all buses' above to inspect all PCI and USB hardware currently active on your system."
                    font { pixelSize: 12; family: TitanTheme.fontFamily }
                    color: TitanTheme.textLow
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }

        // ── Detected Hardware Cards ────────────────────────────────
        Repeater {
            model: DriversManager.devices
            delegate: ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                SettingsCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        // Top title + status badge
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    spacing: 8
                                    Text {
                                        text: modelData.chipsetName
                                        font { pixelSize: 14; family: TitanTheme.fontFamily; weight: Font.DemiBold }
                                        color: TitanTheme.textHigh
                                        elide: Text.ElideRight
                                    }
                                    TitanBadge {
                                        text: modelData.categoryLabel
                                        tone: "info"
                                    }
                                }

                                Text {
                                    text: modelData.bus.toUpperCase() + " " + modelData.slot +
                                          "  ·  ID " + modelData.vidPid +
                                          (modelData.netInterface !== "" ? ("  ·  " + modelData.netInterface) : "")
                                    font { pixelSize: 11; family: TitanTheme.monoFamily }
                                    color: TitanTheme.textLow
                                }
                            }

                            TitanBadge {
                                text: modelData.statusLabel
                                tone: root.statusTone(modelData.status)
                            }
                        }

                        // Metadata grid
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 24

                            ColumnLayout {
                                spacing: 2
                                Text {
                                    text: "ACTIVE DRIVER"
                                    font { pixelSize: 9; family: TitanTheme.fontFamily; weight: Font.Bold; letterSpacing: 1.0 }
                                    color: TitanTheme.textLow
                                }
                                Text {
                                    text: modelData.activeDriver
                                    font { pixelSize: 12; family: TitanTheme.monoFamily; weight: Font.Medium }
                                    color: modelData.activeDriver === "None" ? TitanTheme.danger : TitanTheme.textHigh
                                }
                            }

                            ColumnLayout {
                                visible: modelData.repoPackagesText !== ""
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: "PACKAGES & FIRMWARE"
                                    font { pixelSize: 9; family: TitanTheme.fontFamily; weight: Font.Bold; letterSpacing: 1.0 }
                                    color: TitanTheme.textLow
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: modelData.missingRepoText !== ""
                                          ? ("Missing: " + modelData.missingRepoText)
                                          : (modelData.firmwarePresent ? modelData.repoPackagesText : "Firmware directory missing")
                                    font { pixelSize: 12; family: TitanTheme.fontFamily }
                                    color: (modelData.missingRepoText !== "" || !modelData.firmwarePresent)
                                           ? TitanTheme.warning
                                           : TitanTheme.textMid
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }
                        }

                        // Advisory note
                        Text {
                            visible: modelData.notes !== ""
                            text: modelData.notes
                            font { pixelSize: 12; family: TitanTheme.fontFamily }
                            color: TitanTheme.textMid
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        // Systemd service alignment row
                        Text {
                            visible: modelData.systemdEnableText !== ""
                            text: "Services enabled: " + modelData.systemdEnableText
                            font { pixelSize: 11; family: TitanTheme.monoFamily }
                            color: TitanTheme.textLow
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        // Quirk toggle row
                        RowLayout {
                            visible: modelData.hasQuirk
                            Layout.fillWidth: true
                            spacing: 12

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: "Stability Quirk (" + modelData.quirkFile + ")"
                                    font { pixelSize: 12; family: TitanTheme.fontFamily; weight: Font.Medium }
                                    color: TitanTheme.textHigh
                                }
                                Text {
                                    text: modelData.quirkSummary
                                    font { pixelSize: 11; family: TitanTheme.fontFamily }
                                    color: TitanTheme.textLow
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }

                            TitanSwitch {
                                checked: modelData.quirkApplied
                                enabled: !DriversManager.busy
                                onToggled: DriversManager.toggleQuirk(modelData.quirkId, checked)
                            }
                        }

                        // DKMS / In-kernel switch row
                        RowLayout {
                            visible: modelData.aurDkmsPackage !== ""
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                text: modelData.aurDkmsInstalled
                                      ? ("Out-of-tree DKMS active: " + modelData.aurDkmsPackage)
                                      : ("Optional DKMS driver: " + modelData.aurDkmsPackage)
                                font { pixelSize: 12; family: TitanTheme.fontFamily }
                                color: TitanTheme.textMid
                                Layout.fillWidth: true
                            }

                            TitanButton {
                                text: modelData.aurDkmsInstalled
                                      ? "Restore In-Kernel"
                                      : ("Switch to " + modelData.aurDkmsPackage)
                                variant: modelData.aurAutoQueue ? "primary" : "secondary"
                                enabled: !DriversManager.busy
                                onClicked: DriversManager.switchDriver(
                                               modelData.slot,
                                               modelData.aurDkmsInstalled ? "kernel" : "dkms")
                            }
                        }
                    }
                }

                Item { Layout.preferredHeight: 12 }
            }
        }

        // ── Last Action Log ────────────────────────────────────────
        SettingsCard {
            visible: DriversManager.lastActionLog !== ""
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            title: "Driver Provisioning Log"

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    text: DriversManager.lastActionLog
                    font { pixelSize: 11; family: TitanTheme.monoFamily }
                    color: TitanTheme.textMid
                    wrapMode: Text.WrapAnywhere
                    Layout.fillWidth: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    Item { Layout.fillWidth: true }
                    TitanButton {
                        text: "Clear Log"
                        variant: "ghost"
                        onClicked: DriversManager.clearActionLog()
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 28 }
    }

    // ── Floating Toast Feedback ───────────────────────────────────
    Rectangle {
        visible: root.toastText !== ""
        anchors {
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            bottomMargin: 20
        }
        width: Math.min(parent.width - 48, toastLbl.implicitWidth + 32)
        height: 40
        radius: 20
        color: TitanTheme.bgPanel
        border.width: 1
        border.color: root.toastIsError ? TitanTheme.danger : TitanTheme.success
        z: 50

        Text {
            id: toastLbl
            anchors.centerIn: parent
            text: root.toastText
            font { pixelSize: 12; family: TitanTheme.fontFamily; weight: Font.Medium }
            color: root.toastIsError ? TitanTheme.danger : TitanTheme.textHigh
            elide: Text.ElideRight
            width: Math.min(implicitWidth, parent.width - 28)
        }
    }
}
