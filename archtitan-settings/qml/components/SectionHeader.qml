import QtQuick
import QtQuick.Layouts
import ArchTitan.TitanUI
import ArchTitanSettings

Item {
    property string text: ""
    height: 32
    Layout.fillWidth: true

    Row {
        anchors { left: parent.left; verticalCenter: parent.verticalCenter }
        spacing: 10

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: parent.parent.text.toUpperCase()
            font { pixelSize: 10; family: "Inter" }
            font.weight: Font.DemiBold
            font.letterSpacing: 1.2
            color: TitanTheme.textLow
        }
    }
}
