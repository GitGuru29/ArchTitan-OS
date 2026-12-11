import QtQuick
import ArchTitan.TitanUI

Item {
    id: windowTile

    property string windowAddress: ""
    property string appClass: ""
    property string windowTitle: ""
    property string iconSource: ""
    property string thumbnailSource: ""
    property int tileWidth: 48
    property int tileHeight: 48
    property bool isFocused: false
    readonly property bool compact: tileWidth < 120 || tileHeight < 72

    width: tileWidth
    height: tileHeight

    scale: dragArea.drag.active ? 1.03 : 1.0
    Behavior on scale { NumberAnimation { duration: 100; easing.type: Easing.OutCubic } }

    Drag.active: dragArea.drag.active
    Drag.source: windowTile
    Drag.hotSpot.x: width / 2
    Drag.hotSpot.y: height / 2

    Rectangle {
        id: bgCard
        anchors.fill: parent
        radius: 6
        color: winThumbnail.visible ? "transparent" : Qt.rgba(TitanTheme.bg2.r, TitanTheme.bg2.g, TitanTheme.bg2.b, 0.72)
        border.width: 0
        border.color: "transparent"
        clip: true

        property int liveTick: 0
        Timer {
            interval: 2000
            running: windowTile.visible && (appClass !== "" || windowTitle !== "")
            repeat: true
            onTriggered: windowTile.liveTick++
        }
        readonly property string liveSource: (appClass !== "" || windowTitle !== "")
            ? ("image://toplevel/" + encodeURIComponent(appClass) + "|" + encodeURIComponent(windowTitle) + "|" + encodeURIComponent(windowAddress) + "?t=" + liveTick)
            : ""

        // Live toplevel preview (Wayland capture) preferred; falls back to grim thumbnail.
        Image {
            id: livePreview
            anchors.fill: parent
            anchors.margins: 1
            visible: status === Image.Ready
            source: windowTile.liveSource
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            sourceSize: Qt.size(Math.max(64, tileWidth), Math.max(64, tileHeight))
            smooth: true
            cache: false
            opacity: 0.95
        }

        Image {
            id: winThumbnail
            anchors.fill: parent
            anchors.margins: 1
            visible: !livePreview.visible && thumbnailSource !== "" && status === Image.Ready
            source: thumbnailSource !== "" ? thumbnailSource : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            sourceSize: Qt.size(Math.max(64, tileWidth), Math.max(64, tileHeight))
            smooth: true
            cache: false
            opacity: 0.95
        }

        // Subtle interaction tint over preview (like ii overview).
        Rectangle {
            anchors.fill: parent
            visible: livePreview.visible || winThumbnail.visible
            color: dragArea.pressed
                   ? Qt.rgba(0, 0, 0, 0.18)
                   : (dragArea.containsMouse ? Qt.rgba(1, 1, 1, 0.06) : "transparent")
        }

        // Fallback when no preview: centered app icon only.
        Item {
            anchors.fill: parent
            visible: !livePreview.visible && !winThumbnail.visible

            Image {
                id: appIcon
                anchors.centerIn: parent
                width: Math.max(16, Math.min(40, Math.min(parent.width, parent.height) * 0.42))
                height: width
                source: iconSource
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                smooth: true
                mipmap: true
                opacity: 0.92
            }
        }

        // Focus: subtle accent glow only (no hard border).
        Rectangle {
            anchors.fill: parent
            visible: isFocused
            color: "transparent"
            border.width: 0
            radius: 6
        }
    }

    MouseArea {
        id: dragArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        drag.target: windowTile
        drag.axis: Drag.XAndYAxis
        drag.threshold: 8
        cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.PointingHandCursor

        onPressed: windowTile.z = 100
        onReleased: {
            windowTile.z = 0;
            if (drag.active) {
                windowTile.Drag.drop();
                windowTile.x = 0;
                windowTile.y = 0;
            }
        }
        onClicked: (mouse) => {
            if (mouse.button === Qt.MiddleButton) {
                hyprland.closeWindow(windowAddress);
                return;
            }
            var parentCard = windowTile.parent ? windowTile.parent.parent : null;
            if (parentCard && parentCard.wsId !== undefined) {
                hyprland.focusWindow(windowAddress);
                hudRoot.closeHud();
            }
        }
    }
}
