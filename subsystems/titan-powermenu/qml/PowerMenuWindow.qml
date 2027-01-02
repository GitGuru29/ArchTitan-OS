import QtQuick
import QtQuick.Window
import QtQuick.Layouts

/**
 * titan-powermenu — Session overlay matching the live Quickshell (ii) session screen.
 * Uses the shell's generated Material You palette and exact layout/keyboard model.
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

    readonly property color cPrimary: powerMenu.sessionTheme["primary"] || "#67d3ff"
    readonly property color cOnPrimary: powerMenu.sessionTheme["onPrimary"] || "#003546"
    readonly property color cSecondaryContainer: powerMenu.sessionTheme["secondaryContainer"] || "#004d64"
    readonly property color cSecondaryContainerActive: powerMenu.sessionTheme["secondaryContainerActive"] || "#3c7c96"
    readonly property color cOnBackground: powerMenu.sessionTheme["onBackground"] || "#e2e1ef"
    readonly property color cTooltip: powerMenu.sessionTheme["inverseSurface"] || "#e2e1ef"
    readonly property color cOnTooltip: powerMenu.sessionTheme["inverseOnSurface"] || "#2e303a"
    readonly property color cScrim: powerMenu.sessionTheme["scrim"] || Qt.rgba(0.067, 0.075, 0.11, 0.95)
    readonly property string mainFont: powerMenu.sessionTheme["mainFont"] || "Google Sans Flex"
    readonly property string titleFont: powerMenu.sessionTheme["titleFont"] || mainFont
    readonly property string iconFont: powerMenu.sessionTheme["iconFont"] || "Material Symbols Rounded"

    // Appearance.animation.elementMoveFast (expressiveEffects: 200ms)
    readonly property int durFast: 200
    readonly property list<real> bezierEffects: [0.34, 0.80, 0.34, 1.00, 1, 1]
    // Appearance.animation.elementMove (expressiveDefaultSpatial: 500ms)
    readonly property int durElementMove: 500
    readonly property list<real> bezierSpatial: [0.38, 1.21, 0.22, 1.00, 1, 1]

    function openPowerMenu() {
        closeTimer.stop();
        powerMenu.refreshTheme();
        powerMenuOpen = true;
        visible = true;
        requestActivate();
        Qt.callLater(function() {
            sessionLock.forceActiveFocus();
            root.subtitle = sessionLock.buttonText;
        });
    }

    function closePowerMenu() {
        powerMenuOpen = false;
        closeTimer.restart();
    }

    Timer {
        id: closeTimer
        interval: 90
        onTriggered: {
            if (!root.powerMenuOpen)
                root.visible = false;
        }
    }

    component SessionActionButton: Item {
        id: button

        property string buttonIcon: ""
        property string buttonText: ""
        property bool keyboardDown: false
        property real size: 120

        signal triggered()

        readonly property bool emphasized: activeFocus || downArea.pressed || keyboardDown
        readonly property bool highlighted: emphasized || downArea.containsMouse

        activeFocusOnTab: true
        Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
        implicitWidth: size
        implicitHeight: size
        width: size
        height: size

        onActiveFocusChanged: if (activeFocus) root.subtitle = buttonText

        function triggerAction() {
            button.triggered();
        }

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                keyboardDown = true
                button.triggerAction()
                event.accepted = true
            }
        }
        Keys.onReleased: (event) => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                keyboardDown = false
                event.accepted = true
            }
        }

        Rectangle {
            id: buttonBackground
            anchors.fill: parent
            radius: button.emphasized ? button.size / 2 : 30
            color: downArea.pressed || button.keyboardDown
                   ? root.cSecondaryContainerActive
                   : (button.highlighted ? root.cPrimary : root.cSecondaryContainer)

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

            Text {
                anchors.fill: parent
                text: button.buttonIcon
                color: button.highlighted ? root.cOnPrimary : root.cOnBackground
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.family: root.iconFont
                font.pixelSize: 45
                font.weight: Font.Normal
                font.hintingPreference: Font.PreferNoHinting
                font.variableAxes: ({ "FILL": 0, "opsz": 45 })
                renderType: Text.NativeRendering

                Behavior on color {
                    ColorAnimation {
                        duration: root.durFast
                        easing.type: Easing.BezierSpline
                        easing.bezierCurve: root.bezierEffects
                    }
                }
            }
        }

        MouseArea {
            id: downArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: root.subtitle = button.buttonText
            onClicked: {
                button.forceActiveFocus();
                button.triggerAction();
            }
        }
    }

    // Full-screen backdrop; click anywhere to cancel
    Rectangle {
        anchors.fill: parent
        color: root.cScrim
        visible: root.powerMenuOpen

        MouseArea {
            anchors.fill: parent
            onClicked: root.closePowerMenu()
        }
    }

    ColumnLayout {
        id: contentColumn
        anchors.centerIn: parent
        spacing: 15
        visible: root.powerMenuOpen

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Escape) {
                root.closePowerMenu();
                event.accepted = true;
            }
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 0

            Text {
                Layout.alignment: Qt.AlignHCenter
                horizontalAlignment: Text.AlignHCenter
                text: "Session"
                color: root.cOnBackground
                font.family: root.titleFont
                font.pixelSize: 22
                font.variableAxes: ({ "wght": 550 })
                renderType: Text.NativeRendering
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                horizontalAlignment: Text.AlignHCenter
                text: "Arrow keys to navigate, Enter to select\nEsc or click anywhere to cancel"
                color: root.cOnBackground
                font.family: root.mainFont
                font.pixelSize: 16
                font.variableAxes: ({ "wght": 450, "wdth": 100 })
                renderType: Text.NativeRendering
            }
        }

        GridLayout {
            columns: 4
            columnSpacing: 15
            rowSpacing: 15

            SessionActionButton {
                id: sessionLock
                buttonIcon: "lock"
                buttonText: "Lock"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.lockSession();
                }
                KeyNavigation.right: sessionSleep
                KeyNavigation.down: sessionHibernate
            }
            SessionActionButton {
                id: sessionSleep
                buttonIcon: "dark_mode"
                buttonText: "Sleep"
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
                buttonIcon: "logout"
                buttonText: "Logout"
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
                buttonIcon: "browse_activity"
                buttonText: "Task Manager"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.launchTaskManager();
                }
                KeyNavigation.left: sessionLogout
                KeyNavigation.down: sessionFirmwareReboot
            }

            SessionActionButton {
                id: sessionHibernate
                buttonIcon: "downloading"
                buttonText: "Hibernate"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.hibernateSystem();
                }
                KeyNavigation.up: sessionLock
                KeyNavigation.right: sessionShutdown
            }
            SessionActionButton {
                id: sessionShutdown
                buttonIcon: "power_settings_new"
                buttonText: "Shutdown"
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
                buttonIcon: "restart_alt"
                buttonText: "Reboot"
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
                buttonIcon: "settings_applications"
                buttonText: "Reboot to firmware settings"
                onTriggered: {
                    root.closePowerMenu();
                    powerMenu.rebootToFirmware();
                }
                KeyNavigation.up: sessionTaskManager
                KeyNavigation.left: sessionReboot
            }
        }

        Rectangle {
            id: descriptionLabel
            Layout.alignment: Qt.AlignHCenter
            color: root.cTooltip
            radius: 17
            clip: true
            implicitHeight: descriptionLabelText.implicitHeight + 10 * 2
            implicitWidth: descriptionLabelText.implicitWidth + 15 * 2

            Behavior on implicitWidth {
                NumberAnimation {
                    duration: root.durElementMove
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.bezierSpatial
                }
            }

            Text {
                id: descriptionLabelText
                anchors.centerIn: parent
                text: root.subtitle
                color: root.cOnTooltip
                font.family: root.mainFont
                font.pixelSize: 15
                font.variableAxes: ({ "wght": 450, "wdth": 100 })
                renderType: Text.NativeRendering
            }
        }
    }
}
