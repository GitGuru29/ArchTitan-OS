import QtQuick
import QtQuick.Layouts
import ArchTitan.TitanUI

ColumnLayout {
    id: root
    property string icon: ""
    property string title: ""
    property string hint: ""
    spacing: 8

    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.icon
        font.family: "Symbols Nerd Font"
        font.pixelSize: 32
        color: TitanTheme.textLow
        opacity: 0.6
        visible: root.icon !== ""
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.title
        font.family: "Inter, sans-serif"
        font.pixelSize: 15
        font.weight: Font.DemiBold
        color: TitanTheme.textHigh
        visible: root.title !== ""
    }
    Text {
        Layout.alignment: Qt.AlignHCenter
        text: root.hint
        font.family: "Inter, sans-serif"
        font.pixelSize: 11
        color: TitanTheme.textLow
        visible: root.hint !== ""
        horizontalAlignment: Text.AlignHCenter
    }
}
