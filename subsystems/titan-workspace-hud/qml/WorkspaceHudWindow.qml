import QtQuick
import QtQuick.Window
import ArchTitan.TitanUI

Window {
    id: hudRoot
    title: "titan-workspace-hud"
    width: Screen.desktopAvailableWidth
    height: Screen.desktopAvailableHeight
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false

    readonly property bool liquidGlass: (typeof AppearanceSettings !== "undefined" &&
                                         AppearanceSettings.glassmorphism !== undefined)
                                        ? AppearanceSettings.glassmorphism !== false
                                        : true

    property bool isDragging: false
    property bool pendingClose: false
    property bool isOpen: false
    property string searchText: ""

    function openHud() {
        pendingClose = false;
        searchText = "";
        // Prevent background captures from snapshotting the overlay.
        if (typeof hyprland !== "undefined" && hyprland.setOverviewOpen) {
            hyprland.setOverviewOpen(true);
        }
        // Capture live window content BEFORE showing the overlay.
        if (typeof hyprland !== "undefined" && hyprland.captureNow) {
            hyprland.captureNow();
        } else if (typeof hyprland !== "undefined" && hyprland.refresh) {
            hyprland.refresh();
        }
        hudRoot.visible = true;
        hudRoot.isOpen = true;
        hudRoot.requestActivate();
        panelFocus.forceActiveFocus();
    }

    function closeHud() {
        if (!isDragging) {
            hudRoot.isOpen = false;
            hudRoot.visible = false;
            pendingClose = false;
            if (typeof hyprland !== "undefined" && hyprland.setOverviewOpen) {
                hyprland.setOverviewOpen(false);
            }
        } else {
            pendingClose = true;
        }
    }

    function toggleHud() {
        if (hudRoot.visible) closeHud();
        else openHud();
    }

    function switchWorkspace(wsId) {
        hyprland.switchToWorkspace(wsId);
        hudRoot.closeHud();
    }

    // Dimmed scrim (click to dismiss) — focuses attention on the overview panel.
    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0.01, 0.01, 0.02, hudRoot.liquidGlass ? 0.22 : 0.50)
        Behavior on color { ColorAnimation { duration: 140 } }

        MouseArea {
            anchors.fill: parent
            onClicked: hudRoot.closeHud()
        }
    }

    // Keyboard handling (no search bar — workspaces only, ArchTitan minimal).
    Item {
        id: panelFocus
        anchors.fill: parent
        focus: true
        Keys.onEscapePressed: hudRoot.closeHud()
        Keys.onPressed: (event) => {
            var ws = 0;
            if (event.key >= Qt.Key_1 && event.key <= Qt.Key_9) {
                ws = event.key - Qt.Key_1 + 1;
            } else if (event.key === Qt.Key_0) {
                ws = 10;
            }
            if (ws > 0) {
                hudRoot.switchWorkspace(ws);
                event.accepted = true;
            }
        }
    }

    // Centered overview panel (workspaces grid only).
    Item {
        id: panel
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: Math.max(24, parent.height * 0.08)
        width: Math.min(parent.width - 72, 1650)
        height: Math.min(parent.height * 0.36, 360)
        opacity: hudRoot.isOpen ? 1 : 0
        scale: hudRoot.isOpen ? 1 : 0.985
        Behavior on opacity { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }

        // Soft shadow.
        Rectangle {
            anchors.fill: grid
            anchors.margins: -2
            radius: grid.outerRadius + 2
            color: Qt.rgba(0, 0, 0, 0.28)
            z: -1
        }

        WorkspaceGrid {
            id: grid
            anchors.fill: parent
            searchText: hudRoot.searchText
        }
    }
}
