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
    property string currentDateStr: Qt.formatDate(new Date(), "ddd, MMM d")

    function refreshClock() {
        var now = new Date();
        currentTimeStr = Qt.formatTime(now, "HH:mm");
        currentDateStr = Qt.formatDate(now, "ddd, MMM d");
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
        interval: 160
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

    // Subtle wallpaper-respecting scrim (Hyprland blur shows through underneath)
    Rectangle {
        id: scrim
        anchors.fill: parent
        color: TitanTheme.scrim
        opacity: root.powerMenuOpen ? 1.0 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: root.closePowerMenu()
        }
    }

    // Centered Spatial Glass Command Dock
    Rectangle {
        id: dockPanel
        readonly property int targetWidth: Math.min(852, Math.max(360, root.width - 48))
        readonly property color confirmAccent: root.confirmingAction === "restart"
            ? TitanTheme.peach
            : (root.confirmingAction === "shutdown" ? TitanTheme.danger : TitanTheme.warning)
        readonly property color confirmGradEnd: root.confirmingAction === "restart"
            ? TitanTheme.danger
            : (root.confirmingAction === "shutdown" ? TitanTheme.pink : TitanTheme.peach)

        anchors.centerIn: parent
        width: targetWidth
        height: mainColumn.implicitHeight + 40
        radius: TitanTheme.radiusPanel
        color: TitanTheme.bgPanel
        border.width: 1
        border.color: root.confirmingAction !== ""
                      ? TitanTheme.alphaColor(dockPanel.confirmAccent, 0.55)
                      : TitanTheme.borderPanel
        clip: true

        opacity: root.powerMenuOpen ? 1.0 : 0.0
        scale: root.powerMenuOpen ? 1.0 : 0.96
        transformOrigin: Item.Center

        Behavior on opacity {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }
        Behavior on scale {
            NumberAnimation { duration: 170; easing.type: Easing.OutCubic }
        }
        Behavior on border.color {
            ColorAnimation { duration: TitanTheme.durFast }
        }

        // Top ambient aura
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
            height: 92
            radius: Math.max(0, dockPanel.radius - 1)
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: root.confirmingAction !== ""
                           ? TitanTheme.alphaColor(dockPanel.confirmAccent, 0.14)
                           : TitanTheme.bgPanelTopTint
                }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // Crisp 1px top specular highlight rim
        Rectangle {
            anchors {
                left: parent.left; right: parent.right; top: parent.top
                leftMargin: dockPanel.radius; rightMargin: dockPanel.radius; topMargin: 1
            }
            height: 1
            color: TitanTheme.borderTopSpec
            opacity: 0.45
        }

        // Absorb clicks on dock background so scrim does not dismiss
        MouseArea { anchors.fill: parent }

        Column {
            id: mainColumn
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 22
            }
            spacing: 16

            // ── Header: Session identity + Telemetry pills + Close button ──
            Item {
                width: parent.width
                height: 38

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12

                    Rectangle {
                        width: 36
                        height: 36
                        radius: 10
                        anchors.verticalCenter: parent.verticalCenter
                        border.width: 1
                        border.color: Qt.rgba(1, 1, 1, 0.22)
                        gradient: Gradient {
                            orientation: Gradient.Vertical
                            GradientStop { position: 0.0; color: TitanTheme.gradControlStart }
                            GradientStop { position: 1.0; color: TitanTheme.gradControlEnd }
                        }

                        PowerIcon {
                            anchors.centerIn: parent
                            name: "logo"
                            size: 18
                            strokeWidth: 2.1
                            color: "#FFFFFF"
                        }
                    }

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 1

                        Text {
                            text: powerMenu.userName + "@" + powerMenu.hostName
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeBody
                            font.weight: TitanTheme.weightSemiBold
                            color: TitanTheme.textHigh
                        }

                        Text {
                            text: "Session Control  ·  up " + powerMenu.uptimeString
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeCaption
                            color: TitanTheme.textMid
                        }
                    }
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    // Battery status pill (hidden cleanly on desktops without BAT*)
                    Rectangle {
                        visible: powerMenu.batteryPercent >= 0
                        height: 30
                        width: batRow.implicitWidth + 18
                        radius: TitanTheme.radiusPill
                        anchors.verticalCenter: parent.verticalCenter
                        color: TitanTheme.bgCard
                        border.width: 1
                        border.color: TitanTheme.borderCard

                        readonly property color batColor: powerMenu.batteryCharging
                            ? TitanTheme.success
                            : (powerMenu.batteryPercent <= 20 ? TitanTheme.danger : TitanTheme.textMid)

                        Row {
                            id: batRow
                            anchors.centerIn: parent
                            spacing: 6

                            PowerIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: powerMenu.batteryCharging ? "bolt" : "battery"
                                size: 14
                                strokeWidth: 1.8
                                color: parent.parent.batColor
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: powerMenu.batteryPercent + "%" + (powerMenu.batteryCharging ? " Charging" : "")
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeCaption
                                font.weight: TitanTheme.weightMedium
                                color: TitanTheme.textHigh
                            }
                        }
                    }

                    // Live clock pill
                    Rectangle {
                        height: 30
                        width: clockRow.implicitWidth + 18
                        radius: TitanTheme.radiusPill
                        anchors.verticalCenter: parent.verticalCenter
                        color: TitanTheme.bgCard
                        border.width: 1
                        border.color: TitanTheme.borderCard

                        Row {
                            id: clockRow
                            anchors.centerIn: parent
                            spacing: 6

                            PowerIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: "clock"
                                size: 13
                                strokeWidth: 1.8
                                color: TitanTheme.accent
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.currentTimeStr
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 12
                                font.weight: Font.Bold
                                color: TitanTheme.textHigh
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: "·"
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeCaption
                                color: TitanTheme.textLow
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.currentDateStr
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeCaption
                                color: TitanTheme.textLow
                            }
                        }
                    }

                    // Close icon button
                    Rectangle {
                        width: 30
                        height: 30
                        radius: 15
                        anchors.verticalCenter: parent.verticalCenter
                        color: closeBtnMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
                        border.width: 1
                        border.color: closeBtnMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

                        Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

                        PowerIcon {
                            anchors.centerIn: parent
                            name: "close"
                            size: 14
                            strokeWidth: 2.0
                            color: closeBtnMa.containsMouse ? TitanTheme.textHigh : TitanTheme.textMid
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

            // Divider
            Rectangle {
                width: parent.width
                height: 1
                color: TitanTheme.divider
            }

            // ── Stage Body: Steady height across action cards <-> confirm view ──
            Item {
                width: parent.width
                height: 168

                // 5 Spatial Glass Action Toggles
                Row {
                    id: cardsRow
                    anchors.centerIn: parent
                    spacing: 12
                    visible: opacity > 0.01
                    opacity: root.confirmingAction === "" ? 1.0 : 0.0
                    scale: root.confirmingAction === "" ? 1.0 : 0.97

                    Behavior on opacity {
                        NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
                    }
                    Behavior on scale {
                        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                    }

                    PowerCard {
                        title: "Lock"
                        subtitle: "Lock Screen"
                        iconName: "lock"
                        keyHint: "L"
                        accentColor: TitanTheme.accent
                        gradStart: TitanTheme.gradControlStart
                        gradEnd: TitanTheme.gradControlEnd
                        isSelected: root.selectedIndex === 0
                        onHovered: root.selectedIndex = 0
                        onTriggered: powerMenu.lockSession()
                    }

                    PowerCard {
                        title: "Suspend"
                        subtitle: "Sleep to RAM"
                        iconName: "moon"
                        keyHint: "S"
                        accentColor: TitanTheme.teal
                        gradStart: TitanTheme.teal
                        gradEnd: TitanTheme.success
                        isSelected: root.selectedIndex === 1
                        onHovered: root.selectedIndex = 1
                        onTriggered: powerMenu.suspendSession()
                    }

                    PowerCard {
                        title: "Log Out"
                        subtitle: "Exit Hyprland"
                        iconName: "logout"
                        keyHint: "E"
                        accentColor: TitanTheme.warning
                        gradStart: TitanTheme.warning
                        gradEnd: TitanTheme.peach
                        isSelected: root.selectedIndex === 2
                        onHovered: root.selectedIndex = 2
                        onTriggered: {
                            root.selectedIndex = 2;
                            root.enterConfirm("logout");
                        }
                    }

                    PowerCard {
                        title: "Restart"
                        subtitle: "Reboot System"
                        iconName: "refresh"
                        keyHint: "R"
                        accentColor: TitanTheme.peach
                        gradStart: TitanTheme.peach
                        gradEnd: TitanTheme.danger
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
                        accentColor: TitanTheme.danger
                        gradStart: TitanTheme.danger
                        gradEnd: TitanTheme.pink
                        isSelected: root.selectedIndex === 4
                        onHovered: root.selectedIndex = 4
                        onTriggered: {
                            root.selectedIndex = 4;
                            root.enterConfirm("shutdown");
                        }
                    }
                }

                // In-Place Confirmation Guard
                Rectangle {
                    id: confirmPanel
                    anchors.centerIn: parent
                    width: parent.width
                    height: 156
                    radius: TitanTheme.radiusBento
                    color: TitanTheme.bgInset
                    border.width: 1
                    border.color: TitanTheme.alphaColor(dockPanel.confirmAccent, 0.45)

                    visible: opacity > 0.01
                    opacity: root.confirmingAction !== "" ? 1.0 : 0.0
                    scale: root.confirmingAction !== "" ? 1.0 : 0.97

                    Behavior on opacity {
                        NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
                    }
                    Behavior on scale {
                        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                    }

                    Item {
                        anchors.fill: parent
                        anchors.margins: 22

                        Row {
                            anchors.left: parent.left
                            anchors.right: confirmButtonsRow.left
                            anchors.rightMargin: 20
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 18

                            // Gradient squircle badge for pending destructive action
                            Rectangle {
                                width: 62
                                height: 62
                                radius: 17
                                anchors.verticalCenter: parent.verticalCenter
                                border.width: 1
                                border.color: Qt.rgba(1, 1, 1, 0.24)
                                gradient: Gradient {
                                    orientation: Gradient.Vertical
                                    GradientStop { position: 0.0; color: dockPanel.confirmAccent }
                                    GradientStop { position: 1.0; color: dockPanel.confirmGradEnd }
                                }

                                PowerIcon {
                                    anchors.centerIn: parent
                                    name: root.confirmingAction === "restart"
                                          ? "refresh"
                                          : (root.confirmingAction === "shutdown" ? "power" : "logout")
                                    size: 28
                                    strokeWidth: 2.1
                                    color: "#FFFFFF"
                                }
                            }

                            Column {
                                width: parent.width - 80
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 5

                                Text {
                                    width: parent.width
                                    text: root.confirmingAction === "restart"
                                          ? "Restart ArchTitan OS?"
                                          : (root.confirmingAction === "shutdown"
                                             ? "Shut Down ArchTitan OS?"
                                             : "Log Out of Hyprland?")
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: TitanTheme.sizeTitle
                                    font.weight: TitanTheme.weightBold
                                    color: TitanTheme.textHigh
                                    elide: Text.ElideRight
                                }

                                Text {
                                    width: parent.width
                                    text: root.confirmingAction === "logout"
                                          ? "Your Wayland desktop session and running windows will close."
                                          : "Unsaved work in open applications will be lost."
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 13
                                    color: TitanTheme.textMid
                                    elide: Text.ElideRight
                                }

                                Text {
                                    width: parent.width
                                    text: "Press Enter to confirm, or Esc to return to options."
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: TitanTheme.sizeCaption
                                    color: TitanTheme.textLow
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        Row {
                            id: confirmButtonsRow
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 10

                            // Go Back / Cancel Button
                            Rectangle {
                                id: cancelConfirmBtn
                                readonly property bool focused: root.confirmButtonIndex === 1 || cancelConfirmMa.containsMouse
                                width: 120
                                height: 42
                                radius: TitanTheme.radiusLg
                                color: focused ? TitanTheme.bgCardHover : TitanTheme.bgCard
                                border.width: focused ? 1.5 : 1
                                border.color: focused ? TitanTheme.focusRing : TitanTheme.borderCard

                                Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 8

                                    Text {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "Cancel"
                                        font.family: TitanTheme.fontFamily
                                        font.pixelSize: 13
                                        font.weight: TitanTheme.weightSemiBold
                                        color: TitanTheme.textHigh
                                    }

                                    Rectangle {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 30
                                        height: 19
                                        radius: 5
                                        color: TitanTheme.bgInset
                                        border.width: 1
                                        border.color: TitanTheme.borderSubtle

                                        Text {
                                            anchors.centerIn: parent
                                            text: "ESC"
                                            font.family: TitanTheme.monoFamily
                                            font.pixelSize: 9
                                            font.bold: true
                                            color: TitanTheme.textLow
                                        }
                                    }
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

                            // Primary Destructive Confirm Button
                            Rectangle {
                                id: confirmActionBtn
                                readonly property bool focused: root.confirmButtonIndex === 0 || confirmMa.containsMouse
                                readonly property color fgColor: TitanTheme.isAccessible("#FFFFFF", dockPanel.confirmAccent, 4.5)
                                                                 ? "#FFFFFF"
                                                                 : TitanTheme.crust
                                width: 162
                                height: 42
                                radius: TitanTheme.radiusLg
                                border.width: focused ? 2 : 1
                                border.color: focused ? "#FFFFFF" : Qt.rgba(1, 1, 1, 0.20)
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0.0; color: dockPanel.confirmAccent }
                                    GradientStop { position: 1.0; color: dockPanel.confirmGradEnd }
                                }
                                scale: confirmMa.pressed ? 0.96 : 1.0
                                Behavior on scale { NumberAnimation { duration: TitanTheme.durFast } }

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 8

                                    Text {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: root.confirmingAction === "restart"
                                              ? "Restart Now"
                                              : (root.confirmingAction === "shutdown"
                                                 ? "Shut Down"
                                                 : "Log Out")
                                        font.family: TitanTheme.fontFamily
                                        font.pixelSize: 13
                                        font.weight: Font.Bold
                                        color: confirmActionBtn.fgColor
                                    }

                                    Rectangle {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 24
                                        height: 19
                                        radius: 5
                                        color: Qt.rgba(0, 0, 0, 0.22)

                                        Text {
                                            anchors.centerIn: parent
                                            text: "↵"
                                            font.family: TitanTheme.monoFamily
                                            font.pixelSize: 11
                                            font.bold: true
                                            color: confirmActionBtn.fgColor
                                        }
                                    }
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

            // Divider
            Rectangle {
                width: parent.width
                height: 1
                color: TitanTheme.divider
            }

            // ── Footer: Shortcut Legend ──
            Item {
                width: parent.width
                height: 22

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 14

                    Row {
                        spacing: 5
                        anchors.verticalCenter: parent.verticalCenter
                        Rectangle {
                            width: 34; height: 20; radius: 5
                            color: TitanTheme.bgInset; border.width: 1; border.color: TitanTheme.borderSubtle
                            Text { anchors.centerIn: parent; text: "← →"; font.family: TitanTheme.monoFamily; font.pixelSize: 10; color: TitanTheme.textMid }
                        }
                        Text { anchors.verticalCenter: parent.verticalCenter; text: "Select"; font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeCaption; color: TitanTheme.textLow }
                    }

                    Row {
                        spacing: 5
                        anchors.verticalCenter: parent.verticalCenter
                        Rectangle {
                            width: 22; height: 20; radius: 5
                            color: TitanTheme.bgInset; border.width: 1; border.color: TitanTheme.borderSubtle
                            Text { anchors.centerIn: parent; text: "↵"; font.family: TitanTheme.monoFamily; font.pixelSize: 10; color: TitanTheme.textMid }
                        }
                        Text { anchors.verticalCenter: parent.verticalCenter; text: "Trigger"; font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeCaption; color: TitanTheme.textLow }
                    }

                    Row {
                        spacing: 5
                        anchors.verticalCenter: parent.verticalCenter
                        Rectangle {
                            width: 58; height: 20; radius: 5
                            color: TitanTheme.bgInset; border.width: 1; border.color: TitanTheme.borderSubtle
                            Text { anchors.centerIn: parent; text: "L S E R P"; font.family: TitanTheme.monoFamily; font.pixelSize: 9; font.bold: true; color: TitanTheme.textMid }
                        }
                        Text { anchors.verticalCenter: parent.verticalCenter; text: "Quick Keys"; font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeCaption; color: TitanTheme.textLow }
                    }
                }

                // Interactive Dismiss pill in footer right
                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    height: 22
                    width: footerEscRow.implicitWidth + 14
                    radius: 6
                    color: escFooterMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgInset
                    border.width: 1
                    border.color: escFooterMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderSubtle

                    Row {
                        id: footerEscRow
                        anchors.centerIn: parent
                        spacing: 5
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.confirmingAction !== "" ? "Back" : "Dismiss"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeCaption
                            color: TitanTheme.textMid
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "ESC"
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 9
                            font.bold: true
                            color: TitanTheme.textLow
                        }
                    }

                    MouseArea {
                        id: escFooterMa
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
