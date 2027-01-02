import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import ArchTitan.TitanUI

/**
 * titan-powermenu — TDL 3.0 Liquid Glass 4x2 session & power overlay.
 * Uses ArchTitan.TitanUI (TitanTheme) obsidian glass surfaces, signature
 * multi-tone gradient selection, vector icons, and 2-tap confirmation pill.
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

    readonly property int durFast: 200
    readonly property list<real> bezierEffects: [0.34, 0.80, 0.34, 1.00, 1, 1]
    readonly property int durElementMove: 500
    readonly property list<real> bezierSpatial: [0.38, 1.21, 0.22, 1.00, 1, 1]

    // TDL 3.0 translucent glass levels that let wallpaper glow cleanly underneath
    readonly property real panelFillAlpha: TitanTheme.isDark
        ? Math.min(0.56, 0.24 + TitanTheme.glassOpacity * 0.45)
        : Math.min(0.68, 0.36 + TitanTheme.glassOpacity * 0.40)
    readonly property real tileFillAlpha: TitanTheme.isDark
        ? Math.min(0.52, 0.20 + TitanTheme.glassOpacity * 0.38)
        : Math.min(0.64, 0.34 + TitanTheme.glassOpacity * 0.34)
    readonly property color panelGlassFill: TitanTheme.alphaColor(TitanTheme.isDark ? TitanTheme.crust : TitanTheme.bgPanel, panelFillAlpha)
    readonly property color tileGlassFill: TitanTheme.alphaColor(TitanTheme.isDark ? TitanTheme.surface0 : TitanTheme.bgCard, tileFillAlpha)
    readonly property color tileGlassPressed: TitanTheme.alphaColor(TitanTheme.isDark ? TitanTheme.surface1 : TitanTheme.bgCardPressed, Math.min(0.75, tileFillAlpha + 0.18))
    readonly property color pillGlassFill: TitanTheme.alphaColor(TitanTheme.isDark ? TitanTheme.surface0 : TitanTheme.bgCard, Math.min(0.72, tileFillAlpha + 0.20))
    readonly property color scrimGlassFill: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.16 : 0.06)

    function openPowerMenu() {
        closeTimer.stop();
        powerMenu.refreshTheme();
        pendingConfirmId = "";
        pendingConfirmLabel = "";
        pendingConfirmDestructive = false;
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

    component SessionActionButton: Item {
        id: button

        property string actionId: ""
        property string iconName: "power"
        property string buttonText: ""
        property string keyHint: ""
        property bool destructive: false
        property bool requiresConfirm: false
        property bool keyboardDown: false
        property real size: 118

        signal triggered()

        readonly property bool isArmed: root.pendingConfirmId !== "" && root.pendingConfirmId === actionId
        readonly property bool emphasized: activeFocus || downArea.pressed || keyboardDown || isArmed
        readonly property bool highlighted: emphasized || downArea.containsMouse

        readonly property color dangerFg: TitanTheme.isAccessible("#FFFFFF", TitanTheme.danger, 4.5)
                                          ? "#FFFFFF"
                                          : TitanTheme.crust
        readonly property color iconTint: {
            if (!button.highlighted) return TitanTheme.textHigh;
            return button.destructive ? dangerFg : TitanTheme.onGradControl;
        }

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
            radius: button.emphasized ? button.size / 2 : TitanTheme.radiusPanel
            color: {
                if (downArea.pressed || button.keyboardDown) return root.tileGlassPressed;
                if (button.highlighted) return button.destructive ? TitanTheme.danger : "transparent";
                return root.tileGlassFill;
            }
            border.width: (button.highlighted && !button.destructive && !button.isArmed) ? 0 : (button.isArmed ? 2 : 1)
            border.color: {
                if (button.isArmed) return button.destructive ? TitanTheme.dangerRim : TitanTheme.borderHover;
                if (button.highlighted) return button.destructive ? TitanTheme.danger : TitanTheme.borderHover;
                return TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.18 : 0.22);
            }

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

            // TDL 3.0 Signature Multi-Tone Gradient when non-destructive action is highlighted
            Rectangle {
                visible: button.highlighted && !button.destructive && !(downArea.pressed || button.keyboardDown)
                anchors.fill: parent
                radius: buttonBackground.radius
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: TitanTheme.gradControlStart }
                    GradientStop { position: 1.0; color: TitanTheme.gradControlEnd }
                }
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.22)
            }

            SessionIcon {
                anchors.centerIn: parent
                name: button.iconName
                size: 40
                strokeWidth: 2.0
                color: button.iconTint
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

    // Light translucent scrim so desktop wallpaper shines cleanly underneath
    Rectangle {
        anchors.fill: parent
        color: root.scrimGlassFill
        opacity: root.powerMenuOpen ? 1.0 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 130; easing.type: TitanTheme.easingStandard }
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

    // Centered TDL 3.0 Translucent Liquid Glass Surface
    Rectangle {
        id: glassStage
        anchors.centerIn: parent
        width: contentColumn.implicitWidth + 44
        height: contentColumn.implicitHeight + 44
        radius: TitanTheme.radiusPanel
        color: root.panelGlassFill
        border.width: 1
        border.color: root.pendingConfirmId !== ""
                      ? (root.pendingConfirmDestructive ? TitanTheme.dangerRim : TitanTheme.borderHover)
                      : TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.22 : 0.35)
        clip: true

        opacity: root.powerMenuOpen ? 1.0 : 0.0
        scale: root.powerMenuOpen ? 1.0 : 0.96
        transformOrigin: Item.Center

        Behavior on opacity {
            NumberAnimation { duration: 140; easing.type: TitanTheme.easingStandard }
        }
        Behavior on scale {
            NumberAnimation { duration: 160; easing.type: TitanTheme.easingEmphasis }
        }

        // Soft TDL 3.0 top ambient aura inside glass shell
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
            height: 84
            radius: Math.max(0, glassStage.radius - 1)
            gradient: Gradient {
                GradientStop { position: 0.0; color: TitanTheme.bgPanelTopTint }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // Absorb clicks on panel background so scrim does not dismiss
        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: contentColumn
            anchors.centerIn: parent
            spacing: 18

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

            // Clean 4x2 TDL 3.0 Expressive Action Grid
            GridLayout {
                columns: 4
                columnSpacing: 14
                rowSpacing: 14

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

            // Animated TDL 3.0 Status / 2-Tap Confirmation Pill
            Rectangle {
                id: descriptionLabel
                Layout.alignment: Qt.AlignHCenter
                color: {
                    if (root.pendingConfirmId !== "") {
                        return root.pendingConfirmDestructive ? TitanTheme.dangerFill : root.tileGlassPressed;
                    }
                    return root.pillGlassFill;
                }
                border.width: 1
                border.color: {
                    if (root.pendingConfirmId !== "") {
                        return root.pendingConfirmDestructive ? TitanTheme.dangerRim : TitanTheme.warning;
                    }
                    return TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.20 : 0.25);
                }
                radius: TitanTheme.radiusPill
                clip: true
                implicitHeight: descriptionLabelText.implicitHeight + 16
                implicitWidth: descriptionLabelText.implicitWidth + 30

                Behavior on implicitWidth {
                    NumberAnimation {
                        duration: root.durElementMove
                        easing.type: Easing.BezierSpline
                        easing.bezierCurve: root.bezierSpatial
                    }
                }
                Behavior on color { ColorAnimation { duration: 150 } }
                Behavior on border.color { ColorAnimation { duration: 150 } }

                Text {
                    id: descriptionLabelText
                    anchors.centerIn: parent
                    text: root.pendingConfirmId !== ""
                          ? ("Confirm " + root.pendingConfirmLabel + " — press Enter or click again")
                          : (root.activeKeyHint !== ""
                             ? (root.subtitle + "  ·  " + root.activeKeyHint)
                             : root.subtitle)
                    color: root.pendingConfirmId !== ""
                           ? (root.pendingConfirmDestructive ? TitanTheme.danger : TitanTheme.warning)
                           : TitanTheme.textHigh
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 13
                    font.weight: root.pendingConfirmId !== "" ? TitanTheme.weightBold : TitanTheme.weightSemiBold
                    renderType: Text.NativeRendering
                }
            }
        }
    }
}
