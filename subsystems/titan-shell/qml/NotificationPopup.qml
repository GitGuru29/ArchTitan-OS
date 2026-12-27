import QtQuick
import QtQuick.Window
import "qrc:/quicksettings/qml/style"

Window {
    id: popup
    width: 360
    height: content.implicitHeight + 28
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    property double notificationId: 0
    signal finished()

    function present(id, appName, summary, body) {
        application.text = appName || "System"
        headline.text = summary
        message.text = body
        if (notificationId !== id) hideTimer.restart()
        notificationId = id
        visible = true
    }

    Timer { id: hideTimer; interval: 5000; onTriggered: popup.finished() }

    Rectangle {
        anchors.fill: parent
        radius: TitanTheme.radiusCard
        color: TitanTheme.bgPanel
        border.color: TitanTheme.borderPanel

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                shell.showQuicksettingsNotifs()
                popup.finished()
            }
        }

        Column {
            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            spacing: 5

            component Line: Text {
                width: parent.width
                textFormat: Text.PlainText
                visible: text.length > 0
                font.family: TitanTheme.fontFamily
                font.pixelSize: 13
                color: TitanTheme.textSecondary
                wrapMode: Text.Wrap
                maximumLineCount: 1
                elide: Text.ElideRight
            }
            Line { id: application; width: parent.width - 30; color: TitanTheme.violetBright; font.weight: Font.Medium }
            Line { id: headline; color: TitanTheme.textPrimary; font.pixelSize: 14; font.weight: Font.DemiBold }
            Line { id: message; maximumLineCount: 2 }
        }

        MouseArea {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 5
            width: 32
            height: 32
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: notifServer.dismiss(popup.notificationId)
            Text {
                anchors.centerIn: parent
                text: "×"
                font.pixelSize: 18
                color: parent.containsMouse ? TitanTheme.danger : TitanTheme.textMuted
            }
        }
    }
}
