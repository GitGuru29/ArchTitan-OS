import QtQuick
import ArchTitan.TitanUI

Rectangle {
    id: root
    property string icon: ""
    property bool active: false
    property int iconSize: 16
    signal clicked()

    width: 34; height: 34; radius: 10
    color: ma.containsMouse ? Qt.rgba(1,1,1,0.08) : "transparent"
    border.width: active ? 1 : 0
    border.color: Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.28)
    Behavior on color { ColorAnimation { duration: 100 } }
    scale: ma.pressed ? 0.96 : 1.0
    Behavior on scale { NumberAnimation { duration: 80 } }

    Text {
        anchors.centerIn: parent
        text: root.icon
        font.family: "Symbols Nerd Font"
        font.pixelSize: root.iconSize
        color: root.active ? TitanTheme.accent : (ma.containsMouse ? TitanTheme.textHigh : TitanTheme.textMid)
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
