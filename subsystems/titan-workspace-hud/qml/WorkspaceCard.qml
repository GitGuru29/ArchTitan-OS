import QtQuick
import ArchTitan.TitanUI

Item {
    id: card
    required property var workspace
    required property bool selected
    signal chosen()
    signal inspected()
    signal moved(string address)

    Accessible.role: Accessible.ListItem
    Accessible.name: workspace.id + " " + workspace.name
    Accessible.selected: selected
    Accessible.onPressAction: chosen()

    Rectangle {
        id: frame
        width: parent.width
        height: parent.height - 44
        radius: 14
        color: TitanTheme.mantle
        Image {
            anchors.fill: parent
            anchors.margins: 3
            source: hyprland.wallpaper
            sourceSize: Qt.size(360, 200)
            asynchronous: true
            cache: false
            fillMode: Image.PreserveAspectCrop
            clip: true
        }

        Item {
            anchors.fill: parent
            anchors.margins: 11
            Repeater {
                model: card.workspace.windows.slice(0, 4)
                delegate: WindowTile {
                    required property var modelData
                    client: modelData
                    miniature: true
                    x: Math.round(modelData.rxN * parent.width)
                    y: Math.round(modelData.ryN * parent.height)
                    width: Math.round(modelData.rwN * parent.width)
                    height: Math.round(modelData.rhN * parent.height)
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: !card.selected && !mouse.containsMouse ? Qt.rgba(0, 0, 0, 0.18) : "transparent"
            border.width: dropArea.containsDrag || card.selected ? 4 : 1
            border.color: dropArea.containsDrag ? TitanTheme.success : card.selected
                          ? TitanTheme.accentLight : Qt.rgba(1, 1, 1, 0.34)
        }
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: frame.height + 8
        height: 24
        spacing: 9
        Rectangle {
            height: parent.height
            width: Math.max(31, number.width + 12)
            radius: 12
            color: card.selected ? TitanTheme.accent : "transparent"
            Text {
                id: number
                anchors.centerIn: parent
                text: card.workspace.id
                color: card.selected ? TitanTheme.textOnAccent : "white"
                font.family: TitanTheme.fontFamily
                font.weight: TitanTheme.weightBold
                font.pixelSize: 15
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: card.workspace.name
            textFormat: Text.PlainText
            width: Math.min(implicitWidth, card.width - 90)
            elide: Text.ElideRight
            font.family: TitanTheme.fontFamily
            font.pixelSize: 16
            font.weight: TitanTheme.weightSemiBold
            color: "white"
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.6)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: card.workspace.hasAudio
            text: "󰕾"
            font.family: TitanTheme.monoFamily
            font.pixelSize: 15
            color: "white"
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: {
            if (!card.selected && !pressed) hoverDelay.restart()
        }
        onExited: hoverDelay.stop()
        onClicked: card.chosen()
        Timer {
            id: hoverDelay
            interval: 130
            onTriggered: if (mouse.containsMouse && !dropArea.containsDrag) card.inspected()
        }
    }
    DropArea {
        id: dropArea
        anchors.fill: parent
        keys: ["titan-window"]
        onDropped: drop => {
            card.moved(drop.source.address)
            drop.acceptProposedAction()
        }
    }
}
