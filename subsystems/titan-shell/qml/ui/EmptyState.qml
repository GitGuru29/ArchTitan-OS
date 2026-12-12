import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: root
    property string icon: ""
    property string title: ""
    property string hint: ""
    spacing: Tokens.sp8

    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.icon
        font.family: Tokens.fontIcon
        font.pixelSize: 32
        color: Tokens.textMuted
        opacity: 0.6
        visible: root.icon !== ""
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.title
        font.family: Tokens.fontUi
        font.pixelSize: Tokens.sizeTitle
        font.weight: Font.DemiBold
        color: Tokens.textPrimary
        visible: root.title !== ""
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.hint
        font.family: Tokens.fontUi
        font.pixelSize: Tokens.sizeSmall
        color: Tokens.textMuted
        visible: root.hint !== ""
        horizontalAlignment: Text.AlignHCenter
    }
}
