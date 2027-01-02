import QtQuick
import QtQuick.Window
import ArchTitan.TitanUI

Window {
    id: root
    width: Screen.width
    height: Screen.height
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    title: "titan-powermenu"

    property bool powerMenuOpen: false
    property int selectedIndex: 0
    property string confirmingAction: "" // "", "logout", "restart", "shutdown"
    property int confirmButtonIndex: 0   // 0 = Confirm, 1 = Cancel
    property string currentTimeStr: Qt.formatTime(new Date(), "HH:mm")

    // Match SpotlightCard frost opacity so text behind overlay stays cleanly occluded
    readonly property real glassAlpha: 0.84 + 0.14 * TitanTheme.glassOpacity
    readonly property color ruleColor: TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)

    function refreshClock() {
        currentTimeStr = Qt.formatTime(new Date(), "HH:mm");
    }

    function openPowerMenu() {
        confirmingAction = "";
        confirmButtonIndex = 0;
        selectedIndex = 0;
        refreshClock();
        powerMenuOpen = true;
        visible = true;
        requestActivate();
        keyListener.forceActiveFocus();
    }

    function closePowerMenu() {
        confirmingAction = "";
        powerMenuOpen = false;
        closeTimer.restart();
    }

    function enterConfirm(actionName) {
        confirmButtonIndex = 0;
        confirmingAction = actionName;
    }

    Timer {
        id: closeTimer
        interval: 140
        onTriggered: {
            if (!root.powerMenuOpen) {
                root.visible = false;
            }
        }
    }

    Timer {
        id: clockTimer
        interval: 1000
        repeat: true
        running: root.powerMenuOpen
        onTriggered: root.refreshClock()
    }

    // Subtle dim backdrop
    Rectangle {
        id: scrim
        anchors.fill: parent
        color: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.48 : 0.28)
        opacity: root.powerMenuOpen ? 1.0 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: root.closePowerMenu()
        }
    }

    // Centered Frosted Spatial Glass Dock (matches SpotlightCard surface depth)
    Rectangle {
        id: dockPanel
        readonly property int targetWidth: Math.min(648, Math.max(340, root.width - 48))
        readonly property bool isDestructiveConfirm: root.confirmingAction === "restart" || root.confirmingAction === "shutdown"
        readonly property color confirmAccent: isDestructiveConfirm ? TitanTheme.danger : TitanTheme.warning

        anchors.centerIn: parent
        width: targetWidth
        height: mainColumn.implicitHeight + 36
        radius: 18
        border.width: 1
        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.24 : 0.30)
        gradient: Gradient {
            GradientStop { position: 0.0; color: TitanTheme.alphaColor(TitanTheme.surface0, root.glassAlpha) }
            GradientStop { position: 1.0; color: TitanTheme.alphaColor(TitanTheme.mantle, root.glassAlpha) }
        }

        opacity: root.powerMenuOpen ? 1.0 : 0.0
        scale: root.powerMenuOpen ? 1.0 : 0.97
        transformOrigin: Item.Center

        Behavior on opacity {
            NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
        }
        Behavior on scale {
            NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
        }

        // Absorb clicks on dock background so scrim does not dismiss
        MouseArea { anchors.fill: parent }

        Column {
            id: mainColumn
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 18
            }
            spacing: 14

            // ── Minimal Session Header (no bloated pill soup) ──
            Item {
                width: parent.width
                height: 26

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 9

                    PowerIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: "logo"
                        size: 15
                        strokeWidth: 2.0
                        color: TitanTheme.accent
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: powerMenu.userName + "@" + powerMenu.hostName
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 13
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "·  up " + powerMenu.uptimeString
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 12
                        color: TitanTheme.textLow
                    }
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12

                    Row {
                        visible: powerMenu.batteryPercent >= 0
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 5

                        PowerIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            name: powerMenu.batteryCharging ? "bolt" : "battery"
                            size: 13
                            strokeWidth: 1.8
                            color: powerMenu.batteryCharging
                                   ? TitanTheme.success
                                   : (powerMenu.batteryPercent <= 20 ? TitanTheme.danger : TitanTheme.textMid)
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: powerMenu.batteryPercent + "%"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 12
                            font.weight: Font.Medium
                            color: TitanTheme.textMid
                        }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.currentTimeStr
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: TitanTheme.textMid
                    }

                    Rectangle {
                        width: 24
                        height: 24
                        radius: 12
                        anchors.verticalCenter: parent.verticalCenter
                        color: closeBtnMa.containsMouse
                               ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                               : "transparent"

                        PowerIcon {
                            anchors.centerIn: parent
                            name: "close"
                            size: 13
                            strokeWidth: 1.9
                            color: closeBtnMa.containsMouse ? TitanTheme.textHigh : TitanTheme.textLow
                        }

                        MouseArea {
                            id: closeBtnMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.closePowerMenu()
                        }
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: root.ruleColor
            }

            // ── Main Action Strip / In-Place Confirmation Guard ──
            Item {
                width: parent.width
                height: 102

                Row {
                    id: cardsRow
                    anchors.centerIn: parent
                    spacing: 8
                    visible: opacity > 0.01
                    opacity: root.confirmingAction === "" ? 1.0 : 0.0

                    Behavior on opacity {
                        NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                    }

                    PowerCard {
                        title: "Lock"
                        subtitle: "Screen"
                        iconName: "lock"
                        keyHint: "L"
                        isSelected: root.selectedIndex === 0
                        onHovered: root.selectedIndex = 0
                        onTriggered: powerMenu.lockSession()
                    }

                    PowerCard {
                        title: "Suspend"
                        subtitle: "Sleep"
                        iconName: "moon"
                        keyHint: "S"
                        isSelected: root.selectedIndex === 1
                        onHovered: root.selectedIndex = 1
                        onTriggered: powerMenu.suspendSession()
                    }

                    PowerCard {
                        title: "Log Out"
                        subtitle: "Session"
                        iconName: "logout"
                        keyHint: "E"
                        isSelected: root.selectedIndex === 2
                        onHovered: root.selectedIndex = 2
                        onTriggered: {
                            root.selectedIndex = 2;
                            root.enterConfirm("logout");
                        }
                    }

                    PowerCard {
                        title: "Restart"
                        subtitle: "Reboot"
                        iconName: "refresh"
                        keyHint: "R"
                        destructive: true
                        isSelected: root.selectedIndex === 3
                        onHovered: root.selectedIndex = 3
                        onTriggered: {
                            root.selectedIndex = 3;
                            root.enterConfirm("restart");
                        }
                    }

                    PowerCard {
                        title: "Shut Down"
                        subtitle: "Power Off"
                        iconName: "power"
                        keyHint: "P"
                        destructive: true
                        isSelected: root.selectedIndex === 4
                        onHovered: root.selectedIndex = 4
                        onTriggered: {
                            root.selectedIndex = 4;
                            root.enterConfirm("shutdown");
                        }
                    }
                }

                // Sleek Minimal In-Place Confirmation
                Rectangle {
                    id: confirmPanel
                    anchors.centerIn: parent
                    width: parent.width
                    height: 98
                    radius: 13
                    color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.04 : 0.05)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(dockPanel.confirmAccent, 0.38)

                    visible: opacity > 0.01
                    opacity: root.confirmingAction !== "" ? 1.0 : 0.0

                    Behavior on opacity {
                        NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                    }

                    Item {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16

                        Row {
                            anchors.left: parent.left
                            anchors.right: confirmButtonsRow.left
                            anchors.rightMargin: 16
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 14

                            Rectangle {
                                width: 42
                                height: 42
                                radius: 21
                                anchors.verticalCenter: parent.verticalCenter
                                color: TitanTheme.alphaColor(dockPanel.confirmAccent, 0.16)
                                border.width: 1
                                border.color: TitanTheme.alphaColor(dockPanel.confirmAccent, 0.45)

                                PowerIcon {
                                    anchors.centerIn: parent
                                    name: root.confirmingAction === "restart"
                                          ? "refresh"
                                          : (root.confirmingAction === "shutdown" ? "power" : "logout")
                                    size: 19
                                    strokeWidth: 2.0
                                    color: dockPanel.confirmAccent
                                }
                            }

                            Column {
                                width: parent.width - 56
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 2

                                Text {
                                    width: parent.width
                                    text: root.confirmingAction === "restart"
                                          ? "Restart ArchTitan OS?"
                                          : (root.confirmingAction === "shutdown"
                                             ? "Shut Down ArchTitan OS?"
                                             : "Log Out of Hyprland?")
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 15
                                    font.weight: TitanTheme.weightSemiBold
                                    color: TitanTheme.textHigh
                                    elide: Text.ElideRight
                                }

                                Text {
                                    width: parent.width
                                    text: root.confirmingAction === "logout"
                                          ? "Active applications in this session will close."
                                          : "Unsaved changes in open windows will be lost."
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 12
                                    color: TitanTheme.textLow
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        Row {
                            id: confirmButtonsRow
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 8

                            Rectangle {
                                readonly property bool focused: root.confirmButtonIndex === 1 || cancelConfirmMa.containsMouse
                                width: 88
                                height: 34
                                radius: 9
                                color: focused
                                       ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                                       : TitanTheme.alphaColor(TitanTheme.textHigh, 0.05)
                                border.width: 1
                                border.color: focused
                                              ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.34)
                                              : TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)

                                Text {
                                    anchors.centerIn: parent
                                    text: "Cancel"
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 12
                                    font.weight: TitanTheme.weightMedium
                                    color: TitanTheme.textHigh
                                }

                                MouseArea {
                                    id: cancelConfirmMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onEntered: root.confirmButtonIndex = 1
                                    onClicked: root.confirmingAction = ""
                                }
                            }

                            Rectangle {
                                id: confirmActionBtn
                                readonly property bool focused: root.confirmButtonIndex === 0 || confirmMa.containsMouse
                                readonly property color fgColor: TitanTheme.isAccessible("#FFFFFF", dockPanel.confirmAccent, 4.5)
                                                                 ? "#FFFFFF"
                                                                 : TitanTheme.crust
                                width: 122
                                height: 34
                                radius: 9
                                color: dockPanel.confirmAccent
                                border.width: focused ? 1 : 0
                                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.55)
                                opacity: confirmMa.pressed ? 0.88 : 1.0

                                Text {
                                    anchors.centerIn: parent
                                    text: root.confirmingAction === "restart"
                                          ? "Restart"
                                          : (root.confirmingAction === "shutdown"
                                             ? "Shut Down"
                                             : "Log Out")
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                    color: confirmActionBtn.fgColor
                                }

                                MouseArea {
                                    id: confirmMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onEntered: root.confirmButtonIndex = 0
                                    onClicked: keyListener.executeConfirmedAction()
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: root.ruleColor
            }

            // ── Subtle Typographic Shortcut Legend ──
            Item {
                width: parent.width
                height: 18

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.confirmingAction !== ""
                          ? "← →  Switch   ·   ↵  Confirm   ·   Esc  Back"
                          : "← →  Select   ·   ↵  Trigger   ·   L  Lock   S  Sleep   E  Log Out   R  Reboot   P  Power Off"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 11
                    color: TitanTheme.textLow
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.confirmingAction !== "" ? "Esc back" : "Esc close"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 11
                    color: escTextMa.containsMouse ? TitanTheme.textHigh : TitanTheme.textLow

                    MouseArea {
                        id: escTextMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.confirmingAction !== "") root.confirmingAction = "";
                            else root.closePowerMenu();
                        }
                    }
                }
            }
        }
    }

    // Global Key Listener
    Item {
        id: keyListener
        anchors.fill: parent
        focus: true

        function executeConfirmedAction() {
            var act = root.confirmingAction;
            root.confirmingAction = "";
            root.closePowerMenu();
            if (act === "restart") powerMenu.rebootSystem();
            else if (act === "shutdown") powerMenu.shutdownSystem();
            else if (act === "logout") powerMenu.logoutSession();
        }

        function triggerSelected() {
            if (root.selectedIndex === 0) powerMenu.lockSession();
            else if (root.selectedIndex === 1) powerMenu.suspendSession();
            else if (root.selectedIndex === 2) root.enterConfirm("logout");
            else if (root.selectedIndex === 3) root.enterConfirm("restart");
            else if (root.selectedIndex === 4) root.enterConfirm("shutdown");
        }

        Keys.onPressed: function(event) {
            if (root.confirmingAction !== "") {
                if (event.key === Qt.Key_Escape) {
                    root.confirmingAction = "";
                    event.accepted = true;
                } else if (event.key === Qt.Key_Left || event.key === Qt.Key_Right ||
                           event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
                    root.confirmButtonIndex = (root.confirmButtonIndex === 0) ? 1 : 0;
                    event.accepted = true;
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                    if (root.confirmButtonIndex === 0) executeConfirmedAction();
                    else root.confirmingAction = "";
                    event.accepted = true;
                } else if ((event.key === Qt.Key_R && root.confirmingAction === "restart") ||
                           ((event.key === Qt.Key_P || event.key === Qt.Key_X) && root.confirmingAction === "shutdown") ||
                           ((event.key === Qt.Key_E || event.key === Qt.Key_U) && root.confirmingAction === "logout")) {
                    executeConfirmedAction();
                    event.accepted = true;
                }
                return;
            }

            if (event.key === Qt.Key_Escape) {
                root.closePowerMenu();
                event.accepted = true;
            } else if (event.key === Qt.Key_Left || event.key === Qt.Key_H) {
                root.selectedIndex = (root.selectedIndex - 1 + 5) % 5;
                event.accepted = true;
            } else if (event.key === Qt.Key_Right || event.key === Qt.Key_Tab) {
                root.selectedIndex = (root.selectedIndex + 1) % 5;
                event.accepted = true;
            } else if (event.key === Qt.Key_Backtab) {
                root.selectedIndex = (root.selectedIndex - 1 + 5) % 5;
                event.accepted = true;
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                triggerSelected();
                event.accepted = true;
            } else if (event.key === Qt.Key_1) {
                root.selectedIndex = 0; powerMenu.lockSession(); event.accepted = true;
            } else if (event.key === Qt.Key_2) {
                root.selectedIndex = 1; powerMenu.suspendSession(); event.accepted = true;
            } else if (event.key === Qt.Key_3) {
                root.selectedIndex = 2; root.enterConfirm("logout"); event.accepted = true;
            } else if (event.key === Qt.Key_4) {
                root.selectedIndex = 3; root.enterConfirm("restart"); event.accepted = true;
            } else if (event.key === Qt.Key_5) {
                root.selectedIndex = 4; root.enterConfirm("shutdown"); event.accepted = true;
            } else if (event.key === Qt.Key_L) {
                root.selectedIndex = 0; powerMenu.lockSession(); event.accepted = true;
            } else if (event.key === Qt.Key_S) {
                root.selectedIndex = 1; powerMenu.suspendSession(); event.accepted = true;
            } else if (event.key === Qt.Key_E || event.key === Qt.Key_U) {
                root.selectedIndex = 2; root.enterConfirm("logout"); event.accepted = true;
            } else if (event.key === Qt.Key_R) {
                root.selectedIndex = 3; root.enterConfirm("restart"); event.accepted = true;
            } else if (event.key === Qt.Key_P || event.key === Qt.Key_X) {
                root.selectedIndex = 4; root.enterConfirm("shutdown"); event.accepted = true;
            }
        }
    }
}
