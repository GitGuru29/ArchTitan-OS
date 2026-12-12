import QtQuick

Rectangle {
    id: root
    property string label: ""
    property bool accent: false

    implicitWidth: Math.max(22, txt.implicitWidth + 10)
    implicitHeight: 20
    radius: 6
    color: accent ? Tokens.accentFill : Tokens.bgInset
    border.width: 1
    border.color: accent ? Tokens.borderActive : Tokens.borderCard

    Text {
        id: txt
        anchors.centerIn: parent
        text: root.label
        font.family: Tokens.fontMono
        font.pixelSize: Tokens.sizeCaption
        font.weight: Font.DemiBold
        color: accent ? Tokens.accent : Tokens.textSecondary
    }
}
