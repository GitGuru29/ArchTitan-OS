import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

import "components"
import "style"
import "qrc:/ui"

/**
 * QuickSettingsWindow — ArchTitan OS Control Center (v3.4-R1).
 *
 * Floating two-column dark glassmorphism command surface with Catppuccin Mocha
 * foundations, electric indigo/violet illumination, real system telemetry,
 * Titan Pulse (THM), Titan Share, Display/Audio controls, Upcoming Events,
 * full Edit Controls layout customization, and a detached floating action dock.
 */
Window {
    id: rootWindow
    title: "titan-quicksettings"
    width: 920
    height: 668

    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false

    // ── Public IPC / Shell contract ──────────────────────────────────────────
    property bool drawerOpen: false
    property bool showNotificationPanel: false
    property bool showWifiPage: false
    property bool showCalendarPage: false
    property bool calendarOpenAddForm: false
    property string calendarSelectedIso: ""
    property bool showPowerMenu: false
    property bool showAudioOutputs: false
    property bool showGlassAdjust: false
    property bool inPlaceEditMode: false

    onInPlaceEditModeChanged: {
        if (typeof ccCtrl !== "undefined" && ccCtrl) {
            if (inPlaceEditMode && !ccCtrl.editMode) ccCtrl.beginEdit()
            else if (!inPlaceEditMode && ccCtrl.editMode) ccCtrl.cancelEdit()
        }
    }

    function syncControllerVisibility(open) {
        if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.setPanelVisible(open)
        if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.setPanelVisible(open)
        if (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) bluetoothCtrl.setPanelVisible(open)
        if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.setPanelVisible(open)
        if (typeof networkCtrl !== "undefined" && networkCtrl) {
            networkCtrl.setPanelVisible(open)
            networkCtrl.setWifiPageVisible(open && rootWindow.showWifiPage)
        }
    }

    onDrawerOpenChanged: syncControllerVisibility(drawerOpen)

    onShowWifiPageChanged: {
        if (typeof networkCtrl !== "undefined" && networkCtrl) {
            networkCtrl.setWifiPageVisible(drawerOpen && showWifiPage)
        }
    }

    Component.onDestruction: syncControllerVisibility(false)

    function openDrawer() {
        const wasOpen = drawerOpen
        closeTimer.stop()
        drawerOpen = true
        rootWindow.visible = true
        rootWindow.requestActivate()
        if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.refresh()
        if (wasOpen) {
            if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.setPanelVisible(true)
            if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.refresh()
            if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.refresh()
            if (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) bluetoothCtrl.refresh()
            if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.refresh()
        }
    }

    function closeDrawer() {
        if (typeof ccCtrl !== "undefined" && ccCtrl && ccCtrl.editMode) {
            ccCtrl.cancelEdit()
        }
        drawerOpen = false
        showWifiPage = false
        showNotificationPanel = false
        showCalendarPage = false
        calendarOpenAddForm = false
        showPowerMenu = false
        showAudioOutputs = false
        showGlassAdjust = false
        closeTimer.start()
    }

    function toggleDrawer() {
        if (drawerOpen) closeDrawer()
        else openDrawer()
    }

    Timer {
        id: closeTimer
        interval: 180
        onTriggered: {
            if (!drawerOpen) rootWindow.visible = false
        }
    }

    // ── Live Controller Bindings ─────────────────────────────────────────────
    readonly property bool isEditing:      (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.editMode : false
    readonly property bool isExpanded:     (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.expanded : true
    readonly property bool reducedMotion:  (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.reducedMotion : false
    readonly property var  leftTilesModel: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.leftTiles : []
    readonly property var  rightCardsModel:(typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.rightCards : []

    readonly property bool wifiOn:         (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.wifiEnabled : false
    readonly property bool wifiConnected:  (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.connected : false
    readonly property string wifiSsid:     (typeof networkCtrl !== "undefined" && networkCtrl) ? networkCtrl.ssid : ""

    readonly property bool btOn:           (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.powered : false
    readonly property bool btConnected:    (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.connected : false
    readonly property string btStatus:     (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) ? bluetoothCtrl.statusText : "Off"

    readonly property string thmProfile:   (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmProfile : "Balanced"
    readonly property string thmState:     (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmState : "applied"
    readonly property bool shareOn:        (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.shareActive : true
    readonly property bool fwOn:           (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.firewallActive : false
    readonly property bool fwAvail:        (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.firewallAvailable : false
    readonly property bool fwBusy:         (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.firewallBusy : false
    readonly property string fwStatus:     (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.firewallStatus : "Unavailable"

    readonly property bool darkOn:         (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.themeDark : true
    readonly property bool dndOn:          (typeof notifServer !== "undefined" && notifServer) ? notifServer.dndActive : false
    readonly property int  unreadCount:    (typeof notifServer !== "undefined" && notifServer) ? notifServer.totalCount : 0
    readonly property bool airOn:          (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.airplaneMode : false

    readonly property int  dispBright:     (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.brightness : 75
    readonly property bool brightAvail:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.brightnessAvailable : true
    readonly property int  soundVol:       (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.sinkVolume : 60
    readonly property bool soundMuted:     (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.sinkMuted : false
    readonly property string soundOutName: (typeof audioCtrl !== "undefined" && audioCtrl) ? audioCtrl.currentOutputName : "Volume"
    readonly property int  glassVal:       (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.glassOpacity : 45

    function tileProps(key) {
        switch (key) {
            case "wifi":
                return {
                    icon: wifiOn ? "wifi" : "wifi-off",
                    title: "Wi-Fi",
                    sub: !wifiOn ? "Off" : (wifiConnected && wifiSsid.length > 0 ? wifiSsid : "Not connected"),
                    active: wifiOn, disabled: false, busy: false, hasSub: true
                }
            case "bluetooth":
                return {
                    icon: "bluetooth",
                    title: "Bluetooth",
                    sub: !btOn ? "Off" : (btConnected && btStatus.length > 0 ? btStatus : "On"),
                    active: btOn, disabled: false, busy: false, hasSub: false
                }
            case "performance":
                return {
                    icon: "pulse",
                    title: "Power Profile",
                    sub: thmProfile,
                    active: thmProfile === "Performance",
                    disabled: false, busy: thmState === "pending", hasSub: false
                }
            case "share":
                return {
                    icon: "share",
                    title: "Titan Share",
                    sub: shareOn ? "Active" : "Paused",
                    active: shareOn, disabled: false, busy: false, hasSub: true
                }
            case "firewall":
                return {
                    icon: "shield",
                    title: "Firewall",
                    sub: fwStatus,
                    active: fwOn, disabled: !fwAvail, busy: fwBusy, hasSub: true
                }
            case "darkmode":
                return {
                    icon: "moon",
                    title: "Dark Mode",
                    sub: darkOn ? "On" : "Light",
                    active: darkOn, disabled: false, busy: false, hasSub: false
                }
            case "dnd":
                return {
                    icon: "dnd",
                    title: "Do Not Disturb",
                    sub: dndOn ? "On" : "Off",
                    active: dndOn, disabled: false, busy: false, hasSub: false
                }
            case "airplane":
                return {
                    icon: "airplane",
                    title: "Airplane Mode",
                    sub: airOn ? "On" : "Off",
                    active: airOn, disabled: false, busy: false, hasSub: false
                }
            default:
                return { icon: "settings", title: key, sub: "", active: false, disabled: false, busy: false, hasSub: false }
        }
    }

    function activateTile(key) {
        switch (key) {
            case "wifi":        if (typeof networkCtrl !== "undefined" && networkCtrl) networkCtrl.toggleWifi(); break
            case "bluetooth":   if (typeof bluetoothCtrl !== "undefined" && bluetoothCtrl) bluetoothCtrl.toggleBluetooth(); break
            case "performance": if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cycleThmProfile(); break
            case "share":       if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.toggleShare(); break
            case "firewall":    if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.toggleFirewall(); break
            case "darkmode":    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.themeDark = !systemCtrl.themeDark; break
            case "dnd":         if (typeof notifServer !== "undefined" && notifServer) notifServer.toggleDnd(); break
            case "airplane":    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.toggleAirplaneMode(); break
        }
    }

    function openTileSubpanel(key) {
        switch (key) {
            case "wifi":
                showNotificationPanel = false
                showCalendarPage = false
                showWifiPage = true
                break
            case "firewall":
                if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.openFirewallSettings()
                closeDrawer()
                break
            case "share":
                if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.refreshShareDevices()
                break
            case "performance":
                if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cycleThmProfile()
                break
            default:
                activateTile(key)
        }
    }

    // ── Floating Stage ───────────────────────────────────────────────────────
    Item {
        id: stage
        anchors.fill: parent
        focus: true

        Keys.onEscapePressed: {
            if (rootWindow.isEditing) {
                if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cancelEdit()
            } else if (rootWindow.showWifiPage) {
                rootWindow.showWifiPage = false
            } else if (rootWindow.showCalendarPage) {
                rootWindow.showCalendarPage = false
                rootWindow.calendarOpenAddForm = false
            } else if (rootWindow.showNotificationPanel) {
                rootWindow.showNotificationPanel = false
            } else if (rootWindow.showPowerMenu) {
                rootWindow.showPowerMenu = false
            } else if (rootWindow.showAudioOutputs) {
                rootWindow.showAudioOutputs = false
            } else if (rootWindow.showGlassAdjust) {
                rootWindow.showGlassAdjust = false
            } else {
                rootWindow.closeDrawer()
            }
        }

        // Click outside main panel / dock closes drawer
        MouseArea {
            anchors.fill: parent
            onClicked: rootWindow.closeDrawer()
        }

        ColumnLayout {
            id: rootStack
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 12

            y: rootWindow.drawerOpen ? 0 : -14
            opacity: rootWindow.drawerOpen ? 1.0 : 0.0
            scale: rootWindow.drawerOpen ? 1.0 : 0.985

            Behavior on y { enabled: !rootWindow.reducedMotion; NumberAnimation { duration: 190; easing.type: Easing.OutCubic } }
            Behavior on opacity { enabled: !rootWindow.reducedMotion; NumberAnimation { duration: 165; easing.type: Easing.OutCubic } }
            Behavior on scale { enabled: !rootWindow.reducedMotion; NumberAnimation { duration: 190; easing.type: Easing.OutCubic } }

            // ═════════════════════════════════════════════════════════════════
            //  MAIN FLOATING DARK GLASSMORPHISM CONTROL CENTER PANEL
            // ═════════════════════════════════════════════════════════════════
            PanelSurface {
                id: mainPanel
                Layout.fillWidth: true
                implicitHeight: Math.min(rootWindow.height - 62, panelCol.implicitHeight + 28)
                radius: TitanTheme.radiusPanel
                tint: TitanTheme.bgPanel
                fillAlpha: TitanTheme.panelAlpha
                border.width: 1.2
                border.color: TitanTheme.borderPanel
                accentBorder: false
                liquidGlass: true

                Behavior on implicitHeight {
                    enabled: !rootWindow.reducedMotion
                    NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
                }

                // Absorb clicks inside the panel
                MouseArea { anchors.fill: parent }

                ColumnLayout {
                    id: panelCol
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: 14
                    spacing: 12

                    // 1. HEADER — TITAN IDENTITY + TELEMETRY + TIME + BELL/GEAR
                    TitanHeaderStrip {
                        unreadCount: rootWindow.unreadCount
                        inboxOpen: rootWindow.showNotificationPanel
                        calendarOpen: rootWindow.showCalendarPage
                        onIdentityClicked: {
                            rootWindow.closeDrawer()
                            if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.openAccountInfo()
                        }
                        onTelemetryClicked: (tab) => {
                            rootWindow.closeDrawer()
                            if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.openSysmonTab(tab)
                        }
                        onCalendarClicked: {
                            rootWindow.showWifiPage = false
                            rootWindow.showNotificationPanel = false
                            rootWindow.calendarOpenAddForm = false
                            rootWindow.showCalendarPage = !rootWindow.showCalendarPage
                        }
                        onNotificationsClicked: {
                            rootWindow.showWifiPage = false
                            rootWindow.showCalendarPage = false
                            rootWindow.showNotificationPanel = !rootWindow.showNotificationPanel
                        }
                        onSettingsClicked: {
                            rootWindow.closeDrawer()
                            if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.openSettings()
                        }
                    }

                    // 2. EDIT CONTROLS TOOLBAR (Section 3)
                    Loader {
                        Layout.fillWidth: true
                        visible: rootWindow.isEditing
                        active: visible && rootWindow.drawerOpen
                        sourceComponent: Component {
                            TitanEditLibrary {}
                        }
                    }

                    // 3. DELIBERATE POWER CONFIRMATION BAR (never active in edit mode)
                    Loader {
                        Layout.fillWidth: true
                        visible: rootWindow.showPowerMenu && !rootWindow.isEditing
                        active: visible && rootWindow.drawerOpen
                        sourceComponent: Component {
                            TitanPowerBar {
                                onClosePanelRequested: rootWindow.closeDrawer()
                                onDismissBarRequested: rootWindow.showPowerMenu = false
                            }
                        }
                    }

                    // 4. OPTIONAL LIVE LIQUID GLASS OPACITY STRIP (from bottom dock)
                    TitanSliderCard {
                        visible: rootWindow.showGlassAdjust
                        iconName: "layout"
                        title: "Glass"
                        subtitle: "Opacity"
                        value: rootWindow.glassVal
                        minValue: 10
                        maxValue: 95
                        onValueEdited: (v) => {
                            if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.setGlassOpacity(v)
                        }
                    }

                    // 5A. INLINE WI-FI NETWORK PICKER
                    Item {
                        visible: rootWindow.showWifiPage
                        Layout.fillWidth: true
                        Layout.preferredHeight: 420
                        Loader {
                            id: wifiLoader
                            objectName: "wifiDrawerLoader"
                            anchors.fill: parent
                            active: parent.visible && rootWindow.drawerOpen
                            sourceComponent: Component {
                                TitanWifiDrawer {
                                    onCloseRequested: rootWindow.showWifiPage = false
                                }
                            }
                        }
                    }

                    // 5B. INLINE NOTIFICATION CENTER
                    Item {
                        visible: rootWindow.showNotificationPanel && !rootWindow.showWifiPage && !rootWindow.showCalendarPage
                        Layout.fillWidth: true
                        Layout.preferredHeight: 494
                        Loader {
                            id: inboxLoader
                            objectName: "inboxDrawerLoader"
                            anchors.fill: parent
                            active: parent.visible && rootWindow.drawerOpen
                            sourceComponent: Component {
                                TitanInboxView {
                                    onCloseRequested: rootWindow.showNotificationPanel = false
                                }
                            }
                        }
                    }

                    // 5C. INLINE ARCHTITAN NATIVE CALENDAR & EVENT MANAGER
                    Item {
                        visible: rootWindow.showCalendarPage && !rootWindow.showWifiPage
                        Layout.fillWidth: true
                        Layout.preferredHeight: 494
                        Loader {
                            id: calendarLoader
                            objectName: "calendarDrawerLoader"
                            anchors.fill: parent
                            active: parent.visible && rootWindow.drawerOpen
                            sourceComponent: Component {
                                TitanCalendarDrawer {
                                    openAddForm: rootWindow.calendarOpenAddForm
                                    initialDateIso: rootWindow.calendarSelectedIso
                                    onCloseRequested: {
                                        rootWindow.showCalendarPage = false
                                        rootWindow.calendarOpenAddForm = false
                                    }
                                }
                            }
                        }
                    }

                    // 5D. MAIN TWO-COLUMN CONTROL CENTER GRID
                    RowLayout {
                        visible: !rootWindow.showWifiPage && !rootWindow.showNotificationPanel && !rootWindow.showCalendarPage
                        Layout.fillWidth: true
                        spacing: 14

                        // ── LEFT COLUMN: Quick System Controls + Display & Sound Sliders ──
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 424
                            Layout.alignment: Qt.AlignTop
                            spacing: 10

                            // 2-Column Quick System Controls Grid
                            GridLayout {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: 10
                                rowSpacing: 10

                                Repeater {
                                    model: rootWindow.leftTilesModel

                                    TitanControlTile {
                                        readonly property var info: rootWindow.tileProps(modelData)
                                        Layout.fillWidth: true
                                        iconName:    info.icon
                                        title:       info.title
                                        subtitle:    info.sub
                                        active:      info.active
                                        disabled:    info.disabled
                                        busy:        info.busy
                                        hasSubpanel: info.hasSub
                                        editMode:    rootWindow.isEditing
                                        canMoveUp:   index > 0
                                        canMoveDown: index < rootWindow.leftTilesModel.length - 1
                                        sizeMode:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.widgetSize(modelData) : "standard"

                                        onClicked:           rootWindow.activateTile(modelData)
                                        onSubpanelClicked:   rootWindow.openTileSubpanel(modelData)
                                        onMoveUpRequested:   if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveLeftTile(index, index - 1)
                                        onMoveDownRequested: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveLeftTile(index, index + 1)
                                        onCycleSizeRequested:if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cycleWidgetSize(modelData)
                                        onRemoveRequested:   if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.removeWidget(modelData)
                                    }
                                }
                            }

                            // Display Brightness Card
                            TitanSliderCard {
                                visible: rootWindow.isExpanded
                                iconName: "sun"
                                title: "Display"
                                subtitle: "Brightness"
                                value: rootWindow.dispBright
                                minValue: 5
                                maxValue: 100
                                available: rootWindow.brightAvail
                                onValueEdited: (v) => {
                                    if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.setBrightness(v)
                                }
                            }

                            // Sound Volume Card + Inline Audio Output Device Switcher
                            TitanSliderCard {
                                visible: rootWindow.isExpanded
                                iconName: "volume"
                                title: "Sound"
                                subtitle: "Volume"
                                outputTooltip: rootWindow.soundOutName
                                value: rootWindow.soundVol
                                muted: rootWindow.soundMuted
                                iconClickable: true
                                showOutputButton: true
                                onIconClicked: if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.toggleSinkMute()
                                onOutputClicked: {
                                    if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.refreshOutputs()
                                    rootWindow.showAudioOutputs = !rootWindow.showAudioOutputs
                                }
                                onValueEdited: (v) => {
                                    if (typeof audioCtrl !== "undefined" && audioCtrl) audioCtrl.setVolume(v)
                                }
                            }

                            Loader {
                                id: audioOutputsLoader
                                objectName: "audioOutputsLoader"
                                Layout.fillWidth: true
                                visible: rootWindow.showAudioOutputs && rootWindow.isExpanded
                                active: visible && rootWindow.drawerOpen
                                sourceComponent: Component {
                                    TitanAudioOutputsDrawer {
                                        onCloseRequested: rootWindow.showAudioOutputs = false
                                    }
                                }
                            }

                            // Native MPRIS Now Playing & Media Controls Card
                            TitanMediaCard {
                                visible: rootWindow.isExpanded
                            }
                        }

                        // ── RIGHT COLUMN: Titan Pulse + Titan Share + Upcoming Events ──
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 450
                            Layout.alignment: Qt.AlignTop
                            spacing: 10

                            Repeater {
                                model: rootWindow.rightCardsModel

                                Loader {
                                    Layout.fillWidth: true
                                    visible: sourceComponent !== null
                                    sourceComponent: {
                                        if (modelData === "liquidity")  return liquidityComp
                                        if (modelData === "sharePanel") return rootWindow.isExpanded ? shareComp : null
                                        if (modelData === "events")     return rootWindow.isExpanded ? eventsComp : null
                                        return null
                                    }

                                    property int cardIdx: index
                                    property int cardTotal: rootWindow.rightCardsModel.length
                                    property string cardKey: modelData
                                }
                            }
                        }
                    }
                }
            }

            // ═════════════════════════════════════════════════════════════════
            //  DETACHED FLOATING BOTTOM ACTION DOCK PILL
            // ═════════════════════════════════════════════════════════════════
            Rectangle {
                id: bottomDock
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredHeight: 42
                Layout.preferredWidth: dockRow.implicitWidth + 24
                radius: TitanTheme.radiusPill
                color: TitanTheme.bgDock
                border.width: 1.2
                border.color: TitanTheme.borderPanel

                // Absorb clicks on dock
                MouseArea { anchors.fill: parent }

                component DockBtn: Rectangle {
                    id: db
                    property string iconName: ""
                    property string tip: ""
                    property bool active: false
                    property bool danger: false
                    signal triggered()

                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 30
                    radius: 10
                    color: active ? TitanTheme.accentFill
                         : (ma.containsMouse ? (danger ? TitanTheme.dangerFill : TitanTheme.bgCardHover) : "transparent")
                    border.width: active ? 1 : 0
                    border.color: TitanTheme.borderActive

                    TitanIcon {
                        anchors.centerIn: parent
                        name: db.iconName
                        size: 16
                        color: db.danger && ma.containsMouse ? TitanTheme.danger
                             : (db.active ? TitanTheme.violetBright : TitanTheme.textPrimary)
                    }

                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: db.triggered()
                    }

                    ToolTip.visible: ma.containsMouse && db.tip.length > 0
                    ToolTip.delay: 300
                    ToolTip.text: db.tip
                }

                component DockSep: Rectangle {
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 16
                    color: TitanTheme.divider
                }

                RowLayout {
                    id: dockRow
                    anchors.centerIn: parent
                    spacing: 6

                    DockBtn {
                        iconName: "grid"
                        tip: rootWindow.isEditing ? "Finish Editing" : "Edit Controls"
                        active: rootWindow.isEditing
                        onTriggered: {
                            if (typeof ccCtrl !== "undefined" && ccCtrl) {
                                if (ccCtrl.editMode) ccCtrl.saveEdit()
                                else {
                                    rootWindow.showPowerMenu = false
                                    rootWindow.showWifiPage = false
                                    rootWindow.showNotificationPanel = false
                                    rootWindow.showCalendarPage = false
                                    ccCtrl.beginEdit()
                                }
                            }
                        }
                    }

                    DockSep {}

                    DockBtn {
                        iconName: "layout"
                        tip: "Liquid Glass Opacity"
                        active: rootWindow.showGlassAdjust
                        onTriggered: rootWindow.showGlassAdjust = !rootWindow.showGlassAdjust
                    }

                    DockSep {}

                    DockBtn {
                        iconName: "power"
                        tip: "Power & Session"
                        active: rootWindow.showPowerMenu
                        danger: true
                        onTriggered: {
                            if (!rootWindow.isEditing) rootWindow.showPowerMenu = !rootWindow.showPowerMenu
                        }
                    }

                    DockSep {}

                    DockBtn {
                        iconName: rootWindow.isExpanded ? "chevron-up" : "chevron-down"
                        tip: rootWindow.isExpanded ? "Compact View" : "Expand View"
                        onTriggered: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.setExpanded(!ccCtrl.expanded)
                    }
                }
            }
        }
    }

    // ── Right Column Dynamic Card Components ─────────────────────────────────
    Component {
        id: liquidityComp
        TitanLiquidityCard {
            animateWave: rootWindow.drawerOpen
            editMode:    rootWindow.isEditing
            canMoveUp:   parent ? parent.cardIdx > 0 : false
            canMoveDown: parent ? parent.cardIdx < (parent.cardTotal - 1) : false
            sizeMode:    !rootWindow.isExpanded ? "compactPanel" : ((typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.widgetSize("liquidity") : "standard")
            onMoveUpRequested:   if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx - 1)
            onMoveDownRequested: if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx + 1)
            onRemoveRequested:   if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.removeWidget("liquidity")
        }
    }

    Component {
        id: shareComp
        TitanShareCard {
            editMode:    rootWindow.isEditing
            canMoveUp:   parent ? parent.cardIdx > 0 : false
            canMoveDown: parent ? parent.cardIdx < (parent.cardTotal - 1) : false
            sizeMode:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.widgetSize("sharePanel") : "standard"
            onMoveUpRequested:   if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx - 1)
            onMoveDownRequested: if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx + 1)
            onRemoveRequested:   if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.removeWidget("sharePanel")
        }
    }

    Component {
        id: eventsComp
        TitanEventsCard {
            editMode:    rootWindow.isEditing
            canMoveUp:   parent ? parent.cardIdx > 0 : false
            canMoveDown: parent ? parent.cardIdx < (parent.cardTotal - 1) : false
            sizeMode:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.widgetSize("events") : "standard"
            onOpenCalendarRequested: (openAdd, isoDate) => {
                rootWindow.showWifiPage = false
                rootWindow.showNotificationPanel = false
                rootWindow.calendarSelectedIso = isoDate
                rootWindow.calendarOpenAddForm = openAdd
                rootWindow.showCalendarPage = true
            }
            onMoveUpRequested:   if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx - 1)
            onMoveDownRequested: if (parent && typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.moveRightCard(parent.cardIdx, parent.cardIdx + 1)
            onRemoveRequested:   if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.removeWidget("events")
        }
    }
}
