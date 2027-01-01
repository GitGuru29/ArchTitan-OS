import QtQuick
import QtQuick.Window
import QtQml

// ShellRoot — lazy host for every titan-shell overlay window.
//
// IMPORTANT: overlays are created with `Instantiator`, NOT `Loader`.
// Since Qt 6.7 a `Window` whose QObject parent is an Item (e.g. a Loader) treats
// that Item as its *visual parent* and refuses to become visible until the Item
// itself lives inside a shown window. Our root has no window, so with Loader
// every overlay stayed hidden forever (shortcuts + hot-zones appeared dead).
// Instantiator is a plain QObject, so the created Window is a real top-level
// surface and LayerShellQt can map it as a layer-shell overlay.
//
// `active: false` destroys the window, freeing its QML scene graph -> low idle RAM.
QtObject {
    id: root

    function syncInst(inst, url, open) {
        if (open) {
            if (!inst.delegate) {
                inst.delegate = Qt.createComponent(url)
            }
            inst.active = true
        } else {
            if (inst.object) {
                shell.releaseWindow(inst.object)
            }
            inst.active = false
            inst.delegate = null
            shell.trimMemory()
        }
    }

    function closePopup() {
        if (root.popup.object) {
            shell.releaseWindow(root.popup.object)
        }
        root.popup.active = false
        root.popup.delegate = null
        shell.setNotificationPopupActive(false)
    }

    // ── 1. Spotlight ──────────────────────────────────────────────────────────
    property Instantiator spotlightInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.spotlightActive
        onWantOpenChanged: root.syncInst(root.spotlightInst, "qrc:/spotlight/qml/SpotlightWindow.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.spotlightInst, "qrc:/spotlight/qml/SpotlightWindow.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerSpotlightWindow(item)
            spotlight.reset()
            spotlight.isClipboardMode = shell.pendingClipboard
            shell.pendingClipboard = false
            item.openSpotlight()
        }
    }

    property Connections spotlightReq: Connections {
        target: shell
        function onReqSpotlightToggle() {
            const w = root.spotlightInst.object
            if (w) w.toggleSpotlight()
        }
        function onReqSpotlightShow() {
            const w = root.spotlightInst.object
            if (w) w.openSpotlight()
        }
        function onReqSpotlightHide() {
            const w = root.spotlightInst.object
            if (w) w.closeSpotlight()
        }
        function onReqSpotlightClipboard() {
            const w = root.spotlightInst.object
            if (w) {
                spotlight.reset()
                spotlight.isClipboardMode = true
                shell.pendingClipboard = false
                w.openSpotlight()
            }
        }
    }

    property Connections spotlightVis: Connections {
        target: root.spotlightInst.object
        ignoreUnknownSignals: true
        function onVisibleChanged() {
            const w = root.spotlightInst.object
            if (w && !w.visible) root.spotlightUnload.restart()
        }
    }

    property Timer spotlightUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.spotlightInst.object
            if (w && !w.visible) {
                shell.spotlightActive = false
                shell.trimMemory()
            }
        }
    }

    // ── 2. Quick Settings ─────────────────────────────────────────────────────
    property Instantiator qsInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.quicksettingsActive
        onWantOpenChanged: root.syncInst(root.qsInst, "qrc:/quicksettings/qml/QuickSettingsWindow.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.qsInst, "qrc:/quicksettings/qml/QuickSettingsWindow.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerQuicksettingsWindow(item)
            if (shell.pendingQsWifi) {
                item.showWifiPage = true
            } else if (shell.pendingQsNotifs) {
                item.showNotificationPanel = true
            }
            shell.pendingQsWifi = false
            shell.pendingQsNotifs = false
            item.openDrawer()
        }
    }

    property Connections qsReq: Connections {
        target: shell
        function onReqQuicksettingsToggle() {
            const w = root.qsInst.object
            if (w) w.toggleDrawer()
        }
        function onReqQuicksettingsShow() {
            const w = root.qsInst.object
            if (w) w.openDrawer()
        }
        function onReqQuicksettingsHide() {
            const w = root.qsInst.object
            if (w) w.closeDrawer()
        }
        function onReqQuicksettingsWifi() {
            const w = root.qsInst.object
            if (w) {
                shell.pendingQsWifi = false
                w.showWifiPage = true
                w.openDrawer()
            }
        }
        function onReqQuicksettingsNotifs() {
            const w = root.qsInst.object
            if (w) {
                shell.pendingQsNotifs = false
                if (w.drawerOpen && w.showNotificationPanel) {
                    w.closeDrawer()
                } else {
                    w.showWifiPage = false
                    w.showCalendarPage = false
                    w.showNotificationPanel = true
                    w.openDrawer()
                }
            }
        }
    }

    property Connections qsVis: Connections {
        target: root.qsInst.object
        ignoreUnknownSignals: true
        function onDrawerOpenChanged() {
            const w = root.qsInst.object
            if (w && !w.drawerOpen) root.qsUnload.restart()
        }
        function onShowNotificationPanelChanged() {
            if (root.qsInst.object && root.qsInst.object.showNotificationPanel)
                root.closePopup()
        }
    }

    property Timer qsUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.qsInst.object
            if (w && !w.drawerOpen) {
                shell.quicksettingsActive = false
                shell.trimMemory()
            }
        }
    }

    // A burst of updates shares one passive surface, with no popup backlog.
    property Instantiator popup: Instantiator {
        active: false
        model: 1
        onObjectAdded: (index, item) => shell.registerNotificationWindow(item)
    }

    property Connections notifications: Connections {
        target: notifServer
        function onPopupRequested(id, appName, summary, body, replacement) {
            // A progress update must not bring back a timed-out popup or
            // replace a newer alert from another application.
            if (replacement && (!root.popup.object || root.popup.object.notificationId !== id)) return
            const drawer = root.qsInst.object
            if (drawer && drawer.drawerOpen && drawer.showNotificationPanel) return
            if (!root.popup.delegate) {
                root.popup.delegate = Qt.createComponent("qrc:/qml/NotificationPopup.qml")
            }
            shell.setNotificationPopupActive(true)
            root.popup.active = true
            if (root.popup.object) root.popup.object.present(id, appName, summary, body)
        }
        function onDndActiveChanged() {
            if (notifServer.dndActive) root.closePopup()
        }
    }

    property Connections popupDismissal: Connections {
        target: notifModel
        function onNotificationClosed(id, reason) {
            if (root.popup.object && root.popup.object.notificationId === id)
                root.closePopup()
        }
    }

    property Connections popupEvents: Connections {
        target: root.popup.object
        ignoreUnknownSignals: true
        function onFinished() { root.closePopup() }
    }

    // ── 3. System Monitor ─────────────────────────────────────────────────────
    property Instantiator sysmonInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.sysmonActive
        onWantOpenChanged: root.syncInst(root.sysmonInst, "qrc:/sysmon/qml/SystemMonitorWindow.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.sysmonInst, "qrc:/sysmon/qml/SystemMonitorWindow.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerSysmonWindow(item)
            item.openPanel()
        }
    }

    property Connections sysmonReq: Connections {
        target: shell
        function onReqSysmonToggle() {
            const w = root.sysmonInst.object
            if (w) w.togglePanel()
        }
        function onReqSysmonShow() {
            const w = root.sysmonInst.object
            if (w) w.openPanel()
        }
        function onReqSysmonHide() {
            const w = root.sysmonInst.object
            if (w) w.closePanel()
        }
    }

    property Connections sysmonVis: Connections {
        target: root.sysmonInst.object
        ignoreUnknownSignals: true
        function onPanelOpenChanged() {
            const w = root.sysmonInst.object
            if (w && !w.panelOpen) root.sysmonUnload.restart()
        }
    }

    property Timer sysmonUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.sysmonInst.object
            if (w && !w.panelOpen) {
                shell.sysmonActive = false
                shell.trimMemory()
            }
        }
    }

    // ── 4. Menu ───────────────────────────────────────────────────────────────
    property Instantiator menuInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.menuActive
        onWantOpenChanged: root.syncInst(root.menuInst, "qrc:/menu/qml/MenuWindow.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.menuInst, "qrc:/menu/qml/MenuWindow.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerMenuWindow(item)
            item.openMenu()
        }
    }

    property Connections menuReq: Connections {
        target: shell
        function onReqMenuToggle() {
            const w = root.menuInst.object
            if (w) w.toggleMenu()
        }
        function onReqMenuShow() {
            const w = root.menuInst.object
            if (w) w.openMenu()
        }
        function onReqMenuHide() {
            const w = root.menuInst.object
            if (w) w.closeMenu()
        }
    }

    property Connections menuVis: Connections {
        target: root.menuInst.object
        ignoreUnknownSignals: true
        function onVisibleChanged() {
            const w = root.menuInst.object
            if (w && !w.visible) root.menuUnload.restart()
        }
    }

    property Timer menuUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.menuInst.object
            if (w && !w.visible) {
                shell.menuActive = false
                shell.trimMemory()
            }
        }
    }

    // ── 5. Workspace HUD (native, replaces Quickshell overview) ───────────────
    property Instantiator wsInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.workspaceHudActive
        onWantOpenChanged: root.syncInst(root.wsInst, "qrc:/workspacehud/qml/WorkspaceHudWindow.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.wsInst, "qrc:/workspacehud/qml/WorkspaceHudWindow.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerWorkspaceHudWindow(item)
            item.openHud()
        }
    }

    property Connections wsReq: Connections {
        target: shell
        function onReqWorkspaceHudToggle() {
            const w = root.wsInst.object
            if (w) {
                w.toggleHud()
            }
        }
        function onReqWorkspaceHudShow() {
            const w = root.wsInst.object
            if (w) {
                w.openHud()
            }
        }
        function onReqWorkspaceHudHide() {
            const w = root.wsInst.object
            if (w) w.closeHud()
        }
    }

    property Connections wsVis: Connections {
        target: root.wsInst.object
        ignoreUnknownSignals: true
        function onVisibleChanged() {
            const w = root.wsInst.object
            if (w && !w.visible) root.wsUnload.restart()
        }
    }

    property Timer wsUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.wsInst.object
            if (w && !w.visible) {
                shell.workspaceHudActive = false
                shell.trimMemory()
            }
        }
    }

    // ── 6. Media Controls panel (Super+M, ii-style) ──────────────────────────
    property Instantiator mediaInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.mediaHudActive
        onWantOpenChanged: root.syncInst(root.mediaInst, "qrc:/mediahud/qml/MediaControls.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.mediaInst, "qrc:/mediahud/qml/MediaControls.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerMediaHudWindow(item)
            item.openPanel()
        }
    }

    property Connections mediaReq: Connections {
        target: shell
        function onReqMediaHudToggle() {
            const w = root.mediaInst.object
            if (w) w.togglePanel()
        }
        function onReqMediaHudShow() {
            const w = root.mediaInst.object
            if (w) w.openPanel()
        }
        function onReqMediaHudHide() {
            const w = root.mediaInst.object
            if (w) w.closePanel()
        }
    }

    property Connections mediaVis: Connections {
        target: root.mediaInst.object
        ignoreUnknownSignals: true
        function onVisibleChanged() {
            const w = root.mediaInst.object
            if (w && !w.visible) root.mediaUnload.restart()
        }
    }

    property Timer mediaUnload: Timer {
        interval: 500
        onTriggered: {
            const w = root.mediaInst.object
            if (w && !w.visible) {
                shell.mediaHudActive = false
                shell.trimMemory()
            }
        }
    }

    // ── 7. Media Island auto-popup (track change, compact) ────────────────────
    property Instantiator mediaIslandInst: Instantiator {
        active: false
        model: 1

        property bool wantOpen: shell.mediaIslandActive
        onWantOpenChanged: root.syncInst(root.mediaIslandInst, "qrc:/mediahud/qml/MediaIsland.qml", wantOpen)
        Component.onCompleted: if (wantOpen) root.syncInst(root.mediaIslandInst, "qrc:/mediahud/qml/MediaIsland.qml", true)

        onObjectAdded: (index, item) => {
            shell.registerMediaIslandWindow(item)
            if (typeof Island !== "undefined") Island.toggle()
        }
    }

    property Connections mediaIslandReq: Connections {
        target: shell
        function onReqMediaIslandShow() {
            const w = root.mediaIslandInst.object
            if (w && typeof Island !== "undefined" && !Island.isVisible) Island.toggle()
        }
        function onReqMediaIslandHide() {
            const w = root.mediaIslandInst.object
            if (w && typeof Island !== "undefined" && Island.isVisible) Island.dismiss()
        }
    }

    property Connections mediaIslandVis: Connections {
        target: (typeof Island !== "undefined") ? Island : null
        ignoreUnknownSignals: true
        function onStateChanged() {
            if (typeof Island !== "undefined" && Island.isHidden) root.mediaIslandUnload.restart()
        }
    }

    property Timer mediaIslandUnload: Timer {
        interval: 800
        onTriggered: {
            if (typeof Island !== "undefined" && Island.isHidden) {
                shell.mediaIslandActive = false
                shell.trimMemory()
            }
        }
    }
}
