import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

import "components"
import "style"

/**
 * QuickSettingsWindow — ArchTitan OS "Titan Control Deck".
 *
 * 100% original ArchTitan Liquid Glass precision control center:
 *   - Compact 408px architectural glass card (zero Samsung/One UI remnants)
 *   - Unified Control | Inbox segmented switcher
 *   - 2x2 Connectivity & Modes tiles + inline Wi-Fi picker & Power strip
 *   - 3-track continuous sliders (Sound, Display, live Liquid Glass opacity)
 *   - Adaptive Now Playing strip + 6 desktop quick actions + live telemetry & calendar
 */
Window {
    id: rootWindow
    title: "titan-quicksettings"
    width: 408
    height: 680

    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false

    // ── Public IPC / Shell state contract ────────────────────────────────────
    property bool drawerOpen: false
    property int  activeTab: 0          // 0 = Control, 1 = Inbox
    property bool showWifiPage: false
    property bool showPowerMenu: false
    property bool showCalendar: false
    property bool inPlaceEditMode: false // kept for IPC compatibility

    // Keep showNotificationPanel synchronized with activeTab for ShellRoot/IPC
    property bool showNotificationPanel: false
    onShowNotificationPanelChanged: {
        activeTab = showNotificationPanel ? 1 : 0
        if (showNotificationPanel) {
            showWifiPage = false
            showPowerMenu = false
        }
    }
    onActiveTabChanged: {
        if (showNotificationPanel !== (activeTab === 1)) {
            showNotificationPanel = (activeTab === 1)
        }
    }

    function openDrawer() {
        closeTimer.stop()
        drawerOpen = true
        rootWindow.visible = true
        rootWindow.requestActivate()
        if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.refresh()
        if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.refresh()
        if (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) bluetoothCtrl.refresh()
        if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.refresh()
    }

    function closeDrawer() {
        drawerOpen = false
        showWifiPage = false
        showPowerMenu = false
        showCalendar = false
        closeTimer.start()
    }

    function toggleDrawer() {
        if (drawerOpen) closeDrawer()
        else openDrawer()
    }

    Timer {
        id: closeTimer
        interval: 220
        onTriggered: {
            if (!drawerOpen) rootWindow.visible = false
        }
    }

    // ── Live Controller Bindings ─────────────────────────────────────────────
    readonly property bool wifiEnabled:   (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.wifiEnabled : false
    readonly property bool wifiConnected: (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.connected : false
    readonly property string wifiSsid:    (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.ssid : ""

    readonly property bool btPowered:     (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.powered : false
    readonly property bool btConnected:   (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.connected : false
    readonly property string btStatus:    (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.statusText : "Off"

    readonly property bool dndActive:     (typeof notifServer !== "undefined" && notifServer) ? notifServer.dndActive : false
    readonly property int  unreadCount:   (typeof notifServer !== "undefined" && notifServer) ? notifServer.totalCount : 0
    readonly property bool nightActive:   (typeof nightLightCtrl !== "undefined" && nightLightCtrl) ? nightLightCtrl.active : false

    readonly property int  soundVol:      (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.sinkVolume : 60
    readonly property bool soundMuted:    (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.sinkMuted : false
    readonly property int  dispBright:    (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.brightness : 75
    readonly property int  glassVal:      (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.glassOpacity : 45

    readonly property bool hasBat:        (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.hasBattery : false
    readonly property int  batPct:        (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.batteryPercent : 100
    readonly property bool batChg:        (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.batteryCharging : false
    readonly property int  cpuPct:        (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.cpuUsage : 0
    readonly property int  ramPct:        (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.ramUsage : 0
    readonly property string dateText:    (typeof systemCtrl !== "undefined" && systemCtrl && systemCtrl.currentDateString.length > 0)
                                          ? systemCtrl.currentDateString
                                          : Qt.formatDate(new Date(), "ddd, MMM d")

    function soundGlyph() {
        if (soundMuted || soundVol <= 0) return "\udb81\udd7f" // volume-off
        if (soundVol < 35) return "\udb81\udd7f"               // low
        if (soundVol < 70) return "\udb81\udd80"               // medium
        return "\udb81\udd7e"                                  // high
    }

    // ── Click-away backdrop below floating deck ──────────────────────────────
    Item {
        id: stage
        anchors.fill: parent
        focus: true

        Keys.onEscapePressed: {
            if (rootWindow.showWifiPage) {
                rootWindow.showWifiPage = false
            } else if (rootWindow.showPowerMenu) {
                rootWindow.showPowerMenu = false
            } else if (rootWindow.showCalendar) {
                rootWindow.showCalendar = false
            } else if (rootWindow.activeTab === 1) {
                rootWindow.activeTab = 0
            } else {
                rootWindow.closeDrawer()
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: rootWindow.closeDrawer()
        }

        // ── Main Architectural Floating Liquid Glass Card ────────────────────
        Rectangle {
            id: deckCard
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: Math.min(parent.height, deckCol.implicitHeight + TitanTheme.deckPadding * 2)

            y: rootWindow.drawerOpen ? 0 : -14
            opacity: rootWindow.drawerOpen ? 1.0 : 0.0
            Behavior on y { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: 170; easing.type: Easing.OutCubic } }
            Behavior on height { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

            radius: TitanTheme.radiusDeck
            color: TitanTheme.bgDeck
            border.width: 1
            border.color: TitanTheme.borderDeck
            clip: true

            // Subtle vertical Liquid Glass top sheen
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                gradient: Gradient {
                    GradientStop { position: 0.0; color: TitanTheme.bgDeckTopSheen }
                    GradientStop { position: 0.35; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, TitanTheme.isDark ? 0.14 : 0.03) }
                }
            }

            // Crisp 1px top specular glass rim
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                height: 1
                color: TitanTheme.borderTopSpec
            }

            // Absorb clicks inside the deck so click-away never fires here
            MouseArea { anchors.fill: parent }

            ColumnLayout {
                id: deckCol
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: TitanTheme.deckPadding
                spacing: TitanTheme.spacing

                // ═════════════════════════════════════════════════════════════
                //  1. TOP UTILITY HEADER (Title + Control|Inbox + Battery/Gear/Power)
                // ═════════════════════════════════════════════════════════════
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        text: "Titan Control Deck"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeTitle
                        font.weight: Font.DemiBold
                        color: TitanTheme.textPrimary
                        renderType: Text.NativeRendering
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        // Segmented Control | Inbox liquid glass pill
                        Rectangle {
                            Layout.preferredHeight: 30
                            Layout.preferredWidth: tabRow.implicitWidth + 6
                            radius: TitanTheme.radiusPill
                            color: TitanTheme.bgPill
                            border.width: 1
                            border.color: TitanTheme.borderCard

                            RowLayout {
                                id: tabRow
                                anchors.centerIn: parent
                                spacing: 2

                                // Control tab
                                Rectangle {
                                    Layout.preferredHeight: 24
                                    Layout.preferredWidth: ctrlLbl.implicitWidth + 20
                                    radius: TitanTheme.radiusPill
                                    color: (rootWindow.activeTab === 0 && !rootWindow.showWifiPage)
                                           ? TitanTheme.bgCardHover : "transparent"
                                    border.width: (rootWindow.activeTab === 0 && !rootWindow.showWifiPage) ? 1 : 0
                                    border.color: TitanTheme.borderHover

                                    Text {
                                        id: ctrlLbl
                                        anchors.centerIn: parent
                                        text: "Control"
                                        font.family: TitanTheme.fontFamily
                                        font.pixelSize: TitanTheme.sizeBody
                                        font.weight: rootWindow.activeTab === 0 ? Font.DemiBold : Font.Medium
                                        color: rootWindow.activeTab === 0 ? TitanTheme.textPrimary : TitanTheme.textSecondary
                                        renderType: Text.NativeRendering
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            rootWindow.showWifiPage = false
                                            rootWindow.activeTab = 0
                                        }
                                    }
                                }

                                // Inbox tab with unread count pill
                                Rectangle {
                                    Layout.preferredHeight: 24
                                    Layout.preferredWidth: inboxRow.implicitWidth + 18
                                    radius: TitanTheme.radiusPill
                                    color: (rootWindow.activeTab === 1 && !rootWindow.showWifiPage)
                                           ? TitanTheme.bgCardHover : "transparent"
                                    border.width: (rootWindow.activeTab === 1 && !rootWindow.showWifiPage) ? 1 : 0
                                    border.color: TitanTheme.borderHover

                                    RowLayout {
                                        id: inboxRow
                                        anchors.centerIn: parent
                                        spacing: 5

                                        Text {
                                            text: "Inbox"
                                            font.family: TitanTheme.fontFamily
                                            font.pixelSize: TitanTheme.sizeBody
                                            font.weight: rootWindow.activeTab === 1 ? Font.DemiBold : Font.Medium
                                            color: rootWindow.activeTab === 1 ? TitanTheme.textPrimary : TitanTheme.textSecondary
                                            renderType: Text.NativeRendering
                                        }

                                        Rectangle {
                                            visible: rootWindow.unreadCount > 0
                                            Layout.preferredWidth: Math.max(16, badgeTxt.implicitWidth + 8)
                                            Layout.preferredHeight: 16
                                            radius: 8
                                            color: TitanTheme.accent

                                            Text {
                                                id: badgeTxt
                                                anchors.centerIn: parent
                                                text: rootWindow.unreadCount > 99 ? "99+" : String(rootWindow.unreadCount)
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 10
                                                font.weight: Font.Bold
                                                color: TitanTheme.accentFg
                                                renderType: Text.NativeRendering
                                            }
                                        }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            rootWindow.showWifiPage = false
                                            rootWindow.activeTab = 1
                                        }
                                    }
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }

                        // Battery pill (shown when system has a battery)
                        Rectangle {
                            visible: rootWindow.hasBat
                            Layout.preferredHeight: 28
                            Layout.preferredWidth: batRow.implicitWidth + 14
                            radius: 9
                            color: rootWindow.batPct <= 15 ? TitanTheme.dangerFill : TitanTheme.successFill
                            border.width: 1
                            border.color: rootWindow.batPct <= 15 ? TitanTheme.dangerRim : TitanTheme.successRim

                            RowLayout {
                                id: batRow
                                anchors.centerIn: parent
                                spacing: 5

                                Text {
                                    text: rootWindow.batChg ? "\udb80\udc84" : "\udb80\udc79"
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 12
                                    color: rootWindow.batPct <= 15 ? TitanTheme.danger : TitanTheme.success
                                    renderType: Text.NativeRendering
                                }

                                Text {
                                    text: rootWindow.batPct + "%"
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: TitanTheme.sizeSmall
                                    font.weight: Font.DemiBold
                                    color: rootWindow.batPct <= 15 ? TitanTheme.danger : TitanTheme.success
                                    renderType: Text.NativeRendering
                                }
                            }
                        }

                        // Settings icon button
                        Rectangle {
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            radius: 9
                            color: setMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
                            border.width: 1
                            border.color: setMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

                            Text {
                                anchors.centerIn: parent
                                text: "\uf013" // cog
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 13
                                color: setMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary
                                renderType: Text.NativeRendering
                            }

                            MouseArea {
                                id: setMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    rootWindow.closeDrawer()
                                    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.openSettings()
                                }
                            }
                        }

                        // Power icon button (toggles inline TitanPowerBar)
                        Rectangle {
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            radius: 9
                            color: rootWindow.showPowerMenu ? TitanTheme.dangerFill
                                 : (pwrMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
                            border.width: 1
                            border.color: rootWindow.showPowerMenu ? TitanTheme.dangerRim
                                        : (pwrMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard)

                            Text {
                                anchors.centerIn: parent
                                text: "\uf011" // power-off
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 13
                                color: rootWindow.showPowerMenu ? TitanTheme.danger
                                     : (pwrMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary)
                                renderType: Text.NativeRendering
                            }

                            MouseArea {
                                id: pwrMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: rootWindow.showPowerMenu = !rootWindow.showPowerMenu
                            }
                        }
                    }
                }

                // Inline Power Bar (slides open under header when Power clicked)
                TitanPowerBar {
                    visible: rootWindow.showPowerMenu
                    onClosePanelRequested: rootWindow.closeDrawer()
                }

                // ═════════════════════════════════════════════════════════════
                //  2A. INLINE WI-FI NETWORK PICKER OVERLAY
                // ═════════════════════════════════════════════════════════════
                TitanWifiDrawer {
                    visible: rootWindow.showWifiPage
                    onCloseRequested: rootWindow.showWifiPage = false
                }

                // ═════════════════════════════════════════════════════════════
                //  2B. INBOX TAB (NOTIFICATIONS)
                // ═════════════════════════════════════════════════════════════
                TitanInboxView {
                    visible: !rootWindow.showWifiPage && rootWindow.activeTab === 1
                }

                // ═════════════════════════════════════════════════════════════
                //  2C. CONTROL TAB (MAIN ARCHTITAN CONTROL DECK)
                // ═════════════════════════════════════════════════════════════
                ColumnLayout {
                    visible: !rootWindow.showWifiPage && rootWindow.activeTab === 0
                    Layout.fillWidth: true
                    spacing: TitanTheme.spacing

                    // Row 1: 2x2 Architectural Connectivity & Modes Grid
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 8

                        TitanTile {
                            Layout.fillWidth: true
                            icon: rootWindow.wifiEnabled ? "\udb82\udd28" : "\udb82\udd2d"
                            title: "Wi-Fi"
                            subtitle: !rootWindow.wifiEnabled ? "Off"
                                    : (rootWindow.wifiConnected && rootWindow.wifiSsid.length > 0 ? rootWindow.wifiSsid : "Not connected")
                            active: rootWindow.wifiEnabled
                            showChevron: true
                            onToggled: if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.toggleWifi()
                            onChevronClicked: rootWindow.showWifiPage = true
                        }

                        TitanTile {
                            Layout.fillWidth: true
                            icon: rootWindow.btConnected ? "\udb80\udcb1" : (rootWindow.btPowered ? "\udb80\udcaf" : "\udb80\udcb2")
                            title: "Bluetooth"
                            subtitle: !rootWindow.btPowered ? "Off"
                                    : (rootWindow.btConnected && rootWindow.btStatus.length > 0 ? rootWindow.btStatus : "On")
                            active: rootWindow.btPowered
                            onToggled: if (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) bluetoothCtrl.toggleBluetooth()
                        }

                        TitanTile {
                            Layout.fillWidth: true
                            icon: rootWindow.dndActive ? "\udb80\udc9b" : "\uf186"
                            title: "Do Not Disturb"
                            subtitle: rootWindow.dndActive ? "On" : "Off"
                            active: rootWindow.dndActive
                            onToggled: if (typeof notifServer !== "undefined" && notifServer) notifServer.toggleDnd()
                        }

                        TitanTile {
                            Layout.fillWidth: true
                            icon: "\uf185"
                            title: "Night Light"
                            subtitle: rootWindow.nightActive ? "Warm" : "Off"
                            active: rootWindow.nightActive
                            onToggled: if (typeof nightLightCtrl !== "undefined" && nightLightCtrl) nightLightCtrl.toggleNightLight()
                        }
                    }

                    // Row 2: Precision 3-Slider Liquid Glass Card (Sound, Display, Liquid Glass)
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: sliderCol.implicitHeight + 20
                        radius: TitanTheme.radiusCard
                        color: TitanTheme.bgCard
                        border.width: 1
                        border.color: TitanTheme.borderCard

                        ColumnLayout {
                            id: sliderCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6

                            TitanSliderTrack {
                                icon: rootWindow.soundGlyph()
                                label: "Sound"
                                value: rootWindow.soundVol
                                muted: rootWindow.soundMuted
                                iconClickable: true
                                onIconClicked: if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.toggleSinkMute()
                                onValueEdited: (v) => {
                                    if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.setVolume(v)
                                }
                            }

                            TitanSliderTrack {
                                icon: "\uf185" // sun
                                label: "Display"
                                value: rootWindow.dispBright
                                minValue: 5
                                maxValue: 100
                                onValueEdited: (v) => {
                                    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.setBrightness(v)
                                }
                            }

                            TitanSliderTrack {
                                icon: "\udb81\udce1" // layers/glass
                                label: "Liquid Glass"
                                value: rootWindow.glassVal
                                minValue: 10
                                maxValue: 95
                                onValueEdited: (v) => {
                                    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.setGlassOpacity(v)
                                }
                            }
                        }
                    }

                    // Row 3: Compact Adaptive Now Playing Strip (auto-hides when idle)
                    TitanMediaStrip {}

                    // Row 4: 6 Crisp Desktop Quick-Action Buttons
                    TitanQuickActions {
                        onClosePanelRequested: rootWindow.closeDrawer()
                    }

                    // Optional Inline Calendar Drawer
                    TitanCalendarDrawer {
                        visible: rootWindow.showCalendar
                    }

                    // Hairline separator
                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: TitanTheme.divider
                    }

                    // Row 5: Micro-Telemetry & Date Footer Strip
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        // Live CPU & RAM chip -> opens Titan System Monitor
                        Rectangle {
                            Layout.preferredHeight: 26
                            Layout.preferredWidth: statTxt.implicitWidth + 18
                            radius: TitanTheme.radiusPill
                            color: statMa.containsMouse ? TitanTheme.accentFillHover : TitanTheme.accentFill
                            border.width: 1
                            border.color: statMa.containsMouse ? TitanTheme.accentRim : TitanTheme.accentSubtle

                            Text {
                                id: statTxt
                                anchors.centerIn: parent
                                text: "CPU " + rootWindow.cpuPct + "%  ·  RAM " + rootWindow.ramPct + "%"
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: TitanTheme.sizeSmall
                                font.weight: Font.DemiBold
                                color: TitanTheme.accent
                                renderType: Text.NativeRendering
                            }

                            MouseArea {
                                id: statMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    rootWindow.closeDrawer()
                                    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.openSysmon()
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }

                        // Date chip -> toggles inline calendar
                        Rectangle {
                            Layout.preferredHeight: 26
                            Layout.preferredWidth: dateRow.implicitWidth + 14
                            radius: TitanTheme.radiusPill
                            color: rootWindow.showCalendar ? TitanTheme.bgCardHover
                                 : (dateMa.containsMouse ? TitanTheme.bgCard : "transparent")
                            border.width: rootWindow.showCalendar ? 1 : 0
                            border.color: TitanTheme.borderHover

                            RowLayout {
                                id: dateRow
                                anchors.centerIn: parent
                                spacing: 6

                                Text {
                                    text: "\uf073" // calendar
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 11
                                    color: rootWindow.showCalendar ? TitanTheme.accent : TitanTheme.textMuted
                                    renderType: Text.NativeRendering
                                }

                                Text {
                                    text: rootWindow.dateText
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: TitanTheme.sizeSmall
                                    font.weight: Font.Medium
                                    color: rootWindow.showCalendar ? TitanTheme.textPrimary : TitanTheme.textSecondary
                                    renderType: Text.NativeRendering
                                }
                            }

                            MouseArea {
                                id: dateMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: rootWindow.showCalendar = !rootWindow.showCalendar
                            }
                        }
                    }
                }
            }
        }
    }
}
