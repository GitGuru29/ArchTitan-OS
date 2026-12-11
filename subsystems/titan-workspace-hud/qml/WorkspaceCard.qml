import QtQuick
import QtQuick.Controls
import ArchTitan.TitanUI

Rectangle {
    id: card

    property real cardWidth: 360
    property real cardHeight: 460
    property int wsId: 1
    property bool isActive: false
    property var windowList: []
    property int winCount: 0
    property bool hasAudio: false

    readonly property bool liquidGlass: (typeof AppearanceSettings !== "undefined" &&
                                         AppearanceSettings.glassmorphism !== undefined)
                                        ? AppearanceSettings.glassmorphism !== false
                                        : true

    width: cardWidth
    height: cardHeight
    radius: 12
    clip: true

    // Hierarchy: active gets a subtle accent tint; hover gives clear affordance; default is quiet.
    color: dropArea.containsDrag
           ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.18)
           : (isActive
              ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.10)
              : (cardMouse.containsMouse
                 ? Qt.rgba(TitanTheme.textHigh.r, TitanTheme.textHigh.g, TitanTheme.textHigh.b, 0.09)
                 : Qt.rgba(TitanTheme.textHigh.r, TitanTheme.textHigh.g, TitanTheme.textHigh.b, 0.045)))
    border.width: 1
    border.color: dropArea.containsDrag
                  ? TitanTheme.accentEdge
                  : (isActive ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.22)
                              : (cardMouse.containsMouse ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(1, 1, 1, 0.05)))

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    // Workspace number: strong landmark when empty, quiet backdrop when windows exist.
    Text {
        anchors.centerIn: parent
        text: wsId.toString()
        font.family: "Inter, Noto Sans, sans-serif"
        font.pixelSize: Math.min(140, cardHeight * 0.40)
        font.weight: Font.DemiBold
        color: isActive ? TitanTheme.accent : TitanTheme.textHigh
        opacity: winCount === 0 ? (isActive ? 0.72 : 0.38) : 0.10
        z: 0
        Behavior on opacity { NumberAnimation { duration: 120 } }
    }

    // Window tiles (capped to avoid clutter; progressive disclosure).
    Item {
        id: tilesArea
        anchors.fill: parent
        anchors.margins: 6
        visible: winCount > 0
        z: 2

        readonly property int maxTiles: 8

        Repeater {
            model: (windowList || []).slice(0, tilesArea.maxTiles)
            delegate: WindowTile {
                x: Math.max(2, (modelData.rxN || 0) * tilesArea.width)
                y: Math.max(2, (modelData.ryN || 0) * tilesArea.height)
                tileWidth: Math.max(28, (modelData.rwN || 0.25) * tilesArea.width - 2)
                tileHeight: Math.max(24, (modelData.rhN || 0.25) * tilesArea.height - 2)
                windowAddress: modelData.address
                appClass: modelData.class
                windowTitle: modelData.title
                iconSource: modelData.icon
                thumbnailSource: modelData.thumbnail || ""
                isFocused: modelData.isFocused || false
            }
        }

        // Overflow indicator when a workspace is crowded.
        Rectangle {
            visible: (windowList || []).length > tilesArea.maxTiles
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 4
            radius: 8
            height: 20
            width: overflowLabel.implicitWidth + 12
            color: Qt.rgba(0, 0, 0, 0.45)
            border.color: Qt.rgba(1, 1, 1, 0.08)
            border.width: 1
            z: 20

            Text {
                id: overflowLabel
                anchors.centerIn: parent
                text: "+" + ((windowList || []).length - tilesArea.maxTiles)
                font.family: "Inter, sans-serif"
                font.pixelSize: 10
                font.weight: Font.DemiBold
                color: TitanTheme.textMid
            }
        }
    }



    Rectangle {
        id: audioPill
        visible: hasAudio
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        width: 20
        height: 20
        radius: 6
        color: Qt.rgba(TitanTheme.success.r, TitanTheme.success.g, TitanTheme.success.b, 0.18)
        border.color: Qt.rgba(TitanTheme.success.r, TitanTheme.success.g, TitanTheme.success.b, 0.35)
        border.width: 1
        z: 6

        Text {
            anchors.centerIn: parent
            text: "󰕾"
            font.pixelSize: 10
            color: TitanTheme.success
        }
    }

    DropArea {
        id: dropArea
        anchors.fill: parent
        onDropped: (drop) => {
            if (drop.source && drop.source.windowAddress) {
                hyprland.moveWindowToWorkspace(drop.source.windowAddress, wsId);
            }
        }
    }

    MouseArea {
        id: cardMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        acceptedButtons: Qt.LeftButton
        onClicked: {
            hudRoot.switchWorkspace(wsId);
        }
    }
}
