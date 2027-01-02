import QtQuick
import QtQuick.Window
import QtQuick.Layouts

/**
 * titan-powermenu — ArchTitan 4x2 expressive session overlay.
 * Combines ArchTitan's TDL theme, faceted emblem, live session telemetry,
 * vector icons (zero font-glyph dependency), and 2-tap safety confirmation
 * inside an expressive morphing 4x2 grid with spatial tooltip pill.
 */
Window {
    id: root

    width: Screen.width
    height: Screen.height
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    title: "titan-powermenu"

    property bool powerMenuOpen: false
    property string subtitle: ""
    property string activeKeyHint: ""
    property string pendingConfirmId: ""
    property string pendingConfirmLabel: ""
    property bool pendingConfirmDestructive: false
    property string currentTimeStr: Qt.formatTime(new Date(), "HH:mm")

    readonly property color cPrimary: powerMenu.sessionTheme["primary"] || "#00D2FF"
    readonly property color cPrimary2: powerMenu.sessionTheme["primary2"] || "#0284C7"
    readonly property color cOnPrimary: powerMenu.sessionTheme["onPrimary"] || "#11111B"
    readonly property color cSecondaryContainer: powerMenu.sessionTheme["secondaryContainer"] || "#313244"
    readonly property color cSecondaryContainerActive: powerMenu.sessionTheme["secondaryContainerActive"] || "#45475A"
    readonly property color cTileBorder: powerMenu.sessionTheme["tileBorder"] || Qt.rgba(1, 1, 1, 0.14)
    readonly property color cOnBackground: powerMenu.sessionTheme["onBackground"] || "#CDD6F4"
    readonly property color cTextMuted: powerMenu.sessionTheme["textMuted"] || "#A6ADC8"
    readonly property color cDanger: powerMenu.sessionTheme["danger"] || "#F38BA8"
    readonly property color cOnDanger: powerMenu.sessionTheme["onDanger"] || "#11111B"
    readonly property color cWarning: powerMenu.sessionTheme["warning"] || "#F9E2AF"
    readonly property color cSurface2: powerMenu.sessionTheme["surface2"] || "#585B70"
    readonly property color cMantle: powerMenu.sessionTheme["mantle"] || "#181825"
    readonly property color cCrust: powerMenu.sessionTheme["crust"] || "#11111B"
    readonly property color cTooltip: powerMenu.sessionTheme["inverseSurface"] || "#CDD6F4"
    readonly property color cOnTooltip: powerMenu.sessionTheme["inverseOnSurface"] || "#181825"
    readonly property color cScrim: powerMenu.sessionTheme["scrim"] || Qt.rgba(0.067, 0.067, 0.106, 0.78)
    readonly property string mainFont: powerMenu.sessionTheme["mainFont"] || "Inter"
    readonly property string titleFont: powerMenu.sessionTheme["titleFont"] || mainFont

    readonly property int durFast: 200
    readonly property list<real> bezierEffects: [0.34, 0.80, 0.34, 1.00, 1, 1]
    readonly property int durElementMove: 500
    readonly property list<real> bezierSpatial: [0.38, 1.21, 0.22, 1.00, 1, 1]

    function openPowerMenu() {
        closeTimer.stop();
        powerMenu.refreshTheme();
        powerMenu.refreshStats();
        pendingConfirmId = "";
        pendingConfirmLabel = "";
        pendingConfirmDestructive = false;
        currentTimeStr = Qt.formatTime(new Date(), "HH:mm");
        powerMenuOpen = true;
        visible = true;
        requestActivate();
        Qt.callLater(function() {
            sessionLock.forceActiveFocus();
            root.subtitle = sessionLock.buttonText;
            root.activeKeyHint = sessionLock.keyHint;
        });
    }

    function closePowerMenu() {
        pendingConfirmId = "";
        pendingConfirmLabel = "";
        powerMenuOpen = false;
        closeTimer.restart();
    }

    function clearPendingConfirm() {
        pendingConfirmId = "";
        pendingConfirmLabel = "";
        pendingConfirmDestructive = false;
    }

    function activateButtonWithHotkey(btn) {
        btn.forceActiveFocus();
        root.subtitle = btn.buttonText;
        root.activeKeyHint = btn.keyHint;
        btn.triggerAction();
    }

    Timer {
        id: closeTimer
        interval: 120
        onTriggered: {
            if (!root.powerMenuOpen)
                root.visible = false;
        }
    }

    Timer {
        id: clockTimer
        interval: 1000
        repeat: true
        running: root.powerMenuOpen
        onTriggered: root.currentTimeStr = Qt.formatTime(new Date(), "HH:mm")
    }

    component SessionActionButton: Item {
        id: button

        property string actionId: ""
        property string iconName: "power"
        property string buttonText: ""
        property string keyHint: ""
        property bool destructive: false
        property bool requiresConfirm: false
        property bool keyboardDown: false
        property real size: 120

        signal triggered()

        readonly property bool isArmed: root.pendingConfirmId !== "" && root.pendingConfirmId === actionId
        readonly property bool emphasized: activeFocus || downArea.pressed || keyboardDown || isArmed
        readonly property bool highlighted: emphasized || downArea.containsMouse

        readonly property color activeBg: destructive ? root.cDanger : root.cPrimary
        readonly property color activeFg: destructive ? root.cOnDanger : root.cOnPrimary

        activeFocusOnTab: true
        Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
        implicitWidth: size
        implicitHeight: size
        width: size
        height: size

        onActiveFocusChanged: {
            if (activeFocus) {
                if (root.pendingConfirmId !== "" && root.pendingConfirmId !== actionId) {
                    root.clearPendingConfirm();
                }
                root.subtitle = buttonText;
                root.activeKeyHint = keyHint;
            }
        }

        function triggerAction() {
            if (requiresConfirm && root.pendingConfirmId !== actionId) {
                root.pendingConfirmId = actionId;
                root.pendingConfirmLabel = buttonText;
                root.pendingConfirmDestructive = destructive;
                root.subtitle = buttonText;
                root.activeKeyHint = keyHint;
                return;
            }
            root.clearPendingConfirm();
            button.triggered();
        }

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                keyboardDown = true;
                button.triggerAction();
                event.accepted = true;
            }
        }
        Keys.onReleased: (event) => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                keyboardDown = false;
                event.accepted = true;
            }
        }

        Rectangle {
            id: buttonBackground
            anchors.fill: parent
            radius: button.emphasized ? button.size / 2 : 30
            color: downArea.pressed || button.keyboardDown
                   ? root.cSecondaryContainerActive
                   : (button.highlighted ? button.activeBg : root.cSecondaryContainer)
            border.width: button.highlighted ? (button.isArmed ? 2 : 0) : 1
            border.color: button.isArmed ? root.cOnBackground : root.cTileBorder

            Behavior on radius {
                NumberAnimation {
                    duration: root.durFast
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.bezierEffects
                }
            }
            Behavior on color {
                ColorAnimation {
                    duration: root.durFast
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.bezierEffects
                }
            }

            SessionIcon {
                anchors.centerIn: parent
                name: button.iconName
                size: 42
                strokeWidth: 2.0
                color: button.highlighted ? button.activeFg : root.cOnBackground
            }

            // Subtle corner keycap letter (follows radius cleanly when circular)
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12
                visible: button.keyHint !== ""
                text: button.keyHint
                font.family: root.mainFont
                font.pixelSize: 10
                font.weight: Font.DemiBold
                color: button.highlighted
                       ? Qt.rgba(button.activeFg.r, button.activeFg.g, button.activeFg.b, 0.72)
                       : Qt.rgba(root.cOnBackground.r, root.cOnBackground.g, root.cOnBackground.b, 0.42)
            }
        }

        MouseArea {
            id: downArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: {
                if (root.pendingConfirmId !== "" && root.pendingConfirmId !== button.actionId) {
                    root.clearPendingConfirm();
                }
                root.subtitle = button.buttonText;
                root.activeKeyHint = button.keyHint;
            }
            onClicked: {
                button.forceActiveFocus();
                button.triggerAction();
            }
        }
    }

    // Full-screen translucent scrim (lets Hyprland blur breathe underneath)
    Rectangle {
        anchors.fill: parent
        color: root.cScrim
        opacity: root.powerMenuOpen ? 1.0 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 130; easing.type: Easing.OutCubic }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                if (root.pendingConfirmId !== "")
                    root.clearPendingConfirm();
                else
                    root.closePowerMenu();
            }
        }
    }

    ColumnLayout {
        id: contentColumn
        anchors.centerIn: parent
        spacing: 18
        visible: root.powerMenuOpen
        opacity: root.powerMenuOpen ? 1.0 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Escape) {
                if (root.pendingConfirmId !== "") {
                    root.clearPendingConfirm();
                } else {
                    root.closePowerMenu();
                }
                event.accepted = true;
            } else if (event.key === Qt.Key_L) {
                root.activateButtonWithHotkey(sessionLock); event.accepted = true;
            } else if (event.key === Qt.Key_S) {
                root.activateButtonWithHotkey(sessionSleep); event.accepted = true;
            } else if (event.key === Qt.Key_E || event.key === Qt.Key_U) {
                root.activateButtonWithHotkey(sessionLogout); event.accepted = true;
            } else if (event.key === Qt.Key_T) {
                root.activateButtonWithHotkey(sessionTaskManager); event.accepted = true;
            } else if (event.key === Qt.Key_H) {
                root.activateButtonWithHotkey(sessionHibernate); event.accepted = true;
            } else if (event.key === Qt.Key_P || event.key === Qt.Key_X) {
                root.activateButtonWithHotkey(sessionShutdown); event.accepted = true;
            } else if (event.key === Qt.Key_R) {
                root.activateButtonWithHotkey(sessionReboot); event.accepted = true;
            } else if (event.key === Qt.Key_F) {
                root.activateButtonWithHotkey(sessionFirmwareReboot); event.accepted = true;
            }
        }

        // ── ArchTitan Header: Faceted Emblem + Brand + Live Session Telemetry ──
        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10

                TitanEmblem {
                    Layout.alignment: Qt.AlignVCenter
                    size: 28
                    primaryColor: root.cPrimary
                    secondaryColor: root.cPrimary2
                    highColor: root.cOnBackground
                    midColor: root.cTextMuted
                    surfaceColor: root.cSurface2
                    mantleColor: root.cMantle
                    crustColor: root.cCrust
                }

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    text: "ARCHTITAN"
                    color: root.cPrimary
                    font.family: root.titleFont
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    font.letterSpacing: 1.5
                    renderType: Text.NativeRendering
                }

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    text: "Session"
                    color: root.cOnBackground
                    font.family: root.titleFont
                    font.pixelSize: 22
                    font.weight: Font.DemiBold
                    renderType: Text.NativeRendering
                }
            }

            // Live session telemetry bar (consumes PowerMenuController stats)
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    text: powerMenu.userName + "@" + powerMenu.hostName + "  ·  up " + powerMenu.uptimeString
                    color: root.cTextMuted
                    font.family: root.mainFont
                    font.pixelSize: 13
                    renderType: Text.NativeRendering
                }

                RowLayout {
                    visible: powerMenu.batteryPercent >= 0
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 4

                    Text {
                        text: "·"
                        color: root.cTextMuted
                        font.family: root.mainFont
                        font.pixelSize: 13
                    }

                    SessionIcon {
                        Layout.alignment: Qt.AlignVCenter
                        name: powerMenu.batteryCharging ? "bolt" : "battery"
                        size: 13
                        strokeWidth: 1.8
                        color: root.cPrimary
                    }

                    Text {
                        Layout.alignment: Qt.AlignVCenter
                        text: powerMenu.batteryPercent + "%"
                        color: root.cTextMuted
                        font.family: root.mainFont
                        font.pixelSize: 13
                        renderType: Text.NativeRendering
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    text: "·  " + root.currentTimeStr
                    color: root.cOnBackground
                    font.family: root.mainFont
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    renderType: Text.NativeRendering
                }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                horizontalAlignment: Text.AlignHCenter
                text: "Arrow keys or hotkeys to navigate, Enter to select  ·  Esc to cancel"
                color: Qt.rgba(root.cOnBackground.r, root.cOnBackground.g, root.cOnBackground.b, 0.65)
                font.family: root.mainFont
                font.pixelSize: 13
                renderType: Text.NativeRendering
            }
        }

        // ── Signature 4x2 Morphing Action Grid ──
        GridLayout {
            columns: 4
            columnSpacing: 15
            rowSpacing: 15

            SessionActionButton {
                id: sessionLock
                actionId: "lock"
                iconName: "lock"
                buttonText: "Lock"
                keyHint: "L"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.lockSession();
                }
                KeyNavigation.right: sessionSleep
                KeyNavigation.down: sessionHibernate
            }
            SessionActionButton {
                id: sessionSleep
                actionId: "sleep"
                iconName: "moon"
                buttonText: "Sleep"
                keyHint: "S"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.suspendSession();
                }
                KeyNavigation.left: sessionLock
                KeyNavigation.right: sessionLogout
                KeyNavigation.down: sessionShutdown
            }
            SessionActionButton {
                id: sessionLogout
                actionId: "logout"
                iconName: "logout"
                buttonText: "Logout"
                keyHint: "E"
                requiresConfirm: true
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.logoutSession();
                }
                KeyNavigation.left: sessionSleep
                KeyNavigation.right: sessionTaskManager
                KeyNavigation.down: sessionReboot
            }
            SessionActionButton {
                id: sessionTaskManager
                actionId: "taskmanager"
                iconName: "pulse"
                buttonText: "Task Manager"
                keyHint: "T"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.launchTaskManager();
                }
                KeyNavigation.left: sessionLogout
                KeyNavigation.down: sessionFirmwareReboot
            }

            SessionActionButton {
                id: sessionHibernate
                actionId: "hibernate"
                iconName: "hibernate"
                buttonText: "Hibernate"
                keyHint: "H"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.hibernateSystem();
                }
                KeyNavigation.up: sessionLock
                KeyNavigation.right: sessionShutdown
            }
            SessionActionButton {
                id: sessionShutdown
                actionId: "shutdown"
                iconName: "power"
                buttonText: "Shutdown"
                keyHint: "P"
                destructive: true
                requiresConfirm: true
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.shutdownSystem();
                }
                KeyNavigation.left: sessionHibernate
                KeyNavigation.right: sessionReboot
                KeyNavigation.up: sessionSleep
            }
            SessionActionButton {
                id: sessionReboot
                actionId: "reboot"
                iconName: "refresh"
                buttonText: "Reboot"
                keyHint: "R"
                destructive: true
                requiresConfirm: true
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.rebootSystem();
                }
                KeyNavigation.left: sessionShutdown
                KeyNavigation.right: sessionFirmwareReboot
                KeyNavigation.up: sessionLogout
            }
            SessionActionButton {
                id: sessionFirmwareReboot
                actionId: "firmware"
                iconName: "firmware"
                buttonText: "Reboot to firmware settings"
                keyHint: "F"
                destructive: true
                requiresConfirm: true
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.rebootToFirmware();
                }
                KeyNavigation.up: sessionTaskManager
                KeyNavigation.left: sessionReboot
            }
        }

        // ── Animated Spatial Tooltip & Inline 2-Tap Confirmation Pill ──
        Rectangle {
            id: descriptionLabel
            Layout.alignment: Qt.AlignHCenter
            color: root.pendingConfirmId !== ""
                   ? (root.pendingConfirmDestructive ? root.cDanger : root.cWarning)
                   : root.cTooltip
            radius: 17
            clip: true
            implicitHeight: descriptionLabelText.implicitHeight + 18
            implicitWidth: descriptionLabelText.implicitWidth + 32

            Behavior on implicitWidth {
                NumberAnimation {
                    duration: root.durElementMove
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.bezierSpatial
                }
            }
            Behavior on color {
                ColorAnimation { duration: 150 }
            }

            Text {
                id: descriptionLabelText
                anchors.centerIn: parent
                text: root.pendingConfirmId !== ""
                      ? ("Confirm " + root.pendingConfirmLabel + " — press Enter or click again · Esc")
                      : (root.activeKeyHint !== ""
                         ? (root.subtitle + "   [" + root.activeKeyHint + "]")
                         : root.subtitle)
                color: root.pendingConfirmId !== ""
                       ? (root.pendingConfirmDestructive ? root.cOnDanger : root.cCrust)
                       : root.cOnTooltip
                font.family: root.mainFont
                font.pixelSize: 14
                font.weight: root.pendingConfirmId !== "" ? Font.DemiBold : Font.Medium
                renderType: Text.NativeRendering
            }
        }
    }
}
