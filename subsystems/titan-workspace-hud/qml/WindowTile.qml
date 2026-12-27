import QtQuick
import QtQuick.Controls
import ArchTitan.TitanUI

Item {
    id: tile
    required property var client
    property bool miniature: false
    property bool selected: false
    signal chosen()
    signal closed()
    signal dragging(point point)
    signal released()
    signal cancelled()

    readonly property string caption: client.label || client.title || "Window"
    readonly property bool highlighted: !miniature && (selected || pointer.containsMouse)
    readonly property bool live: typeof shell !== "undefined" && (!miniature || !client.thumbnail)
    readonly property bool glass: typeof AppearanceSettings === "undefined" || AppearanceSettings.glassmorphism !== false
    Accessible.role: Accessible.Button
    Accessible.ignored: miniature
    Accessible.name: caption + " " + client.title
    Accessible.onPressAction: chosen()

    Rectangle {
        id: picture
        width: tile.miniature ? parent.width : parent.width * 0.94
        height: tile.miniature ? parent.height : parent.height - 58
        anchors.horizontalCenter: parent.horizontalCenter
        y: tile.miniature ? 0 : 5
        radius: tile.miniature ? 4 : 14
        color: TitanTheme.alphaColor(TitanTheme.crust, tile.glass ? 0.93 : 1)
        border.width: tile.highlighted ? 3 : 1
        border.color: tile.highlighted ? TitanTheme.accentLight : TitanTheme.alphaColor(TitanTheme.textHigh, 0.25)

        Image {
            id: liveImage
            anchors.fill: parent
            anchors.margins: tile.miniature ? 2 : 5
            source: tile.live ? "image://toplevel/" + encodeURIComponent(tile.client.class || "")
                                 + "|" + encodeURIComponent(tile.client.title) + "|" + tile.client.address : ""
            sourceSize: tile.miniature ? Qt.size(220, 130) : Qt.size(760, 480)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: false
        }
        Image {
            id: snapshot
            anchors.fill: liveImage
            source: tile.client.thumbnail && liveImage.status !== Image.Ready ? tile.client.thumbnail : ""
            sourceSize: liveImage.sourceSize
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: false
        }
        Column {
            anchors.centerIn: parent
            spacing: 10
            visible: liveImage.status !== Image.Ready && snapshot.status !== Image.Ready
            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(tile.miniature ? 28 : 58, picture.width * 0.5, picture.height * 0.5)
                height: width
                sourceSize: Qt.size(64, 64)
                source: parent.visible ? tile.client.icon : ""
                fillMode: Image.PreserveAspectFit
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !tile.miniature && picture.height >= 88
                width: picture.width * 0.84
                horizontalAlignment: Text.AlignHCenter
                text: tile.client.title || tile.caption
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.family: TitanTheme.fontFamily
                font.pixelSize: 15
                color: TitanTheme.textMid
            }
        }
    }

    Rectangle {
        id: pill
        visible: !tile.miniature
        anchors.horizontalCenter: parent.horizontalCenter
        y: picture.y + picture.height + 12
        height: 35
        width: label.width + 62
        radius: height / 2
        color: TitanTheme.alphaColor(TitanTheme.mantle, tile.glass ? 0.90 : 1)
        border.color: tile.highlighted ? TitanTheme.accentLight : TitanTheme.alphaColor(TitanTheme.textHigh, 0.22)

        Image {
            anchors.verticalCenter: parent.verticalCenter
            x: 15
            source: pill.visible ? tile.client.icon : ""
            sourceSize: Qt.size(20, 20)
        }
        Text {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            x: 43
            width: Math.max(0, Math.min(implicitWidth, picture.width - 72))
            text: tile.caption
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: TitanTheme.textHigh
            font.family: TitanTheme.fontFamily
            font.pixelSize: 15
            font.weight: TitanTheme.weightSemiBold
        }
    }

    MouseArea {
        id: pointer
        anchors.fill: parent
        enabled: !tile.miniature
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        hoverEnabled: true
        preventStealing: true
        cursorShape: moving ? Qt.ClosedHandCursor : Qt.PointingHandCursor
        property point start
        property bool moving: false
        ToolTip.visible: containsMouse && !pressed && tile.client.title !== "" && !tile.miniature
        ToolTip.delay: 750
        ToolTip.text: tile.client.title
        onPressed: mouse => {
            moving = false
            start = Qt.point(mouse.x, mouse.y)
        }
        onPositionChanged: mouse => {
            if (!(mouse.buttons & Qt.LeftButton)) return
            if (Math.hypot(mouse.x - start.x, mouse.y - start.y) >= 9) moving = true
            if (moving) tile.dragging(Qt.point(mouse.x, mouse.y))
        }
        onReleased: mouse => {
            if (moving) tile.released()
            else if (containsMouse && mouse.button === Qt.MiddleButton) tile.closed()
            else if (containsMouse) tile.chosen()
            moving = false
        }
        onCanceled: {
            if (moving) tile.cancelled()
            moving = false
        }
    }
}
