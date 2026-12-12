import QtQuick

Rectangle {
    id: root
    property string icon: ""
    property bool active: false
    property bool danger: false
    property int iconSize: 16
    signal clicked()

    width: 34; height: 34; radius: Tokens.radiusSmall
    color: ma.containsMouse
        ? (root.danger ? Tokens.dangerFill : Tokens.bgCardHover)
        : "transparent"
    border.width: active ? 1 : 0
    border.color: Tokens.alpha(Tokens.accent, 0.35)
    Behavior on color { ColorAnimation { duration: Tokens.animFast } }
    property int iconSize: 16
    signal clicked()

    width: 34; height: 34; radius: Tokens.radiusSmall
    color: ma.containsMouse
        ? (root.danger ? Tokens.dangerFill : Tokens.bgCardHover)
        : "transparent"
    border.width: active ? 1 : 0
    border.color: Tokens.alpha(Tokens.accent, 0.35)
    Behavior on color { ColorAnimation { duration: Tokens.animFast } }
    scale: ma.pressed ? 0.96 : 1.0
    Behavior on scale { NumberAnimation { duration: 80 } }

    Text {
        anchors.centerIn: parent
        text: root.icon
        font.family: Tokens.fontIcon
        font.pixelSize: root.iconSize
        color: root.danger ? Tokens.danger
             : root.active ? Tokens.accent
             : (ma.containsMouse ? Tokens.textPrimary : Tokens.textSecondary)
        font.family: "Symbols Nerd Font"
        font.pixelSize: root.iconSize
        color: root.danger ? Tokens.danger
             : root.active ? Tokens.accent
             : (ma.containsMouse ? Tokens.textPrimary : Tokens.textSecondary)
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
