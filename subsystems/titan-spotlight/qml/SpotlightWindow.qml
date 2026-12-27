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
    title: "titan-spotlight"

    property bool spotlightOpen: false

    function openSpotlight() {
        closeTimer.stop();
        spotlightOpen = true;
        visible = true;
        requestActivate();
        Qt.callLater(function () {
            card.input.syncFromController();
            card.input.inputItem.forceActiveFocus();
        });
    }

    function closeSpotlight() {
        if (!spotlightOpen && !visible) return;
        spotlightOpen = false;
        closeTimer.restart();
    }

    function toggleSpotlight() {
        if (spotlightOpen) closeSpotlight();
        else openSpotlight();
    }

    Connections {
        target: spotlight
        function onCloseRequested() {
            root.closeSpotlight();
        }
    }

    Timer {
        id: closeTimer
        interval: 130
        onTriggered: {
            if (!root.spotlightOpen) {
                root.visible = false;
            }
        }
    }

    // Transparent click-away dismiss layer (keeps desktop sharp behind Spotlight)
    MouseArea {
        anchors.fill: parent
        onClicked: root.closeSpotlight()
    }

    // Floating Command Bar (top-anchored so expanding downward never jumps vertically)
    SpotlightCard {
        id: card
        onCloseRequested: root.closeSpotlight()

        width: Math.min(720, root.width - 32)
        availableHeight: root.height - y - 16
        x: Math.round((root.width - width) / 2)
        y: Math.round(Math.min(root.height * 0.22, Math.max(24, root.height - 455))) + (root.spotlightOpen ? 0 : -8)

        opacity: root.spotlightOpen ? 1.0 : 0.0
        scale: root.spotlightOpen ? 1.0 : 0.975
        transformOrigin: Item.Top

        Behavior on y {
            NumberAnimation {
                duration: root.spotlightOpen ? 160 : 100
                easing.type: TitanTheme.easingEmphasis
            }
        }
        Behavior on opacity {
            NumberAnimation {
                duration: root.spotlightOpen ? 140 : 90
                easing.type: TitanTheme.easingStandard
            }
        }
        Behavior on scale {
            NumberAnimation {
                duration: root.spotlightOpen ? 160 : 100
                easing.type: TitanTheme.easingEmphasis
            }
        }

        // Absorb clicks inside the card
        MouseArea {
            anchors.fill: parent
            z: -1
            preventStealing: true
        }
    }

    Item {
        anchors.fill: parent
        Keys.onEscapePressed: root.closeSpotlight()
    }
}
