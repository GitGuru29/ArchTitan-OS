import QtQuick
import ArchTitan.TitanUI

Item {
    id: footer
    required property bool previewOpen
    signal togglePreview()
    readonly property var result: spotlight.results[spotlight.selectedIndex] || ({})
    readonly property string type: result.type || ""
    height: 44

    Rectangle {
        width: parent.width
        height: 1
        color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.23)
    }

    component Hint: Text {
        anchors.verticalCenter: parent.verticalCenter
        color: TitanTheme.textMid
        font.family: TitanTheme.fontFamily
        font.pixelSize: 13
    }

    Row {
        x: 12
        height: parent.height
        spacing: 28
        visible: footer.type !== ""
        Hint { text: "↑ ↓   Navigate" }
        Hint {
            text: "↵   " + (footer.type === "calc" || footer.type === "clipboard" ? "Copy"
                  : footer.type === "command" || footer.result.audioIcon === "mic" ? "Run" : "Open")
        }
    }
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 12
        height: parent.height
        spacing: 18
        visible: footer.width > 405 && footer.type !== ""
        Hint {
            visible: footer.type === "app" && footer.width > 520
            text: footer.result.pinned ? "Ctrl P   Unpin" : "Ctrl P   Pin"
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: spotlight.togglePinCurrent()
            }
        }
        Hint {
            visible: !footer.result.audioIcon || footer.previewOpen
            text: footer.previewOpen ? "Esc   Back" : "Ctrl I   Preview"
            MouseArea {
                anchors.fill: parent
                anchors.margins: -5
                cursorShape: Qt.PointingHandCursor
                onClicked: footer.togglePreview()
            }
        }
    }
}
