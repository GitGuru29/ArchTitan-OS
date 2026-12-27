import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../style"

ColumnLayout {
    id: root

    signal closeRequested()

    readonly property bool dndActive: notifServer.dndActive
    readonly property int totalCount: notifServer.totalCount

    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 10

    component InboxButton: Button {
        id: button
        property string symbol: ""
        property bool accent: false
        property bool danger: false

        implicitWidth: Math.max(32, contentItem.implicitWidth + 20)
        implicitHeight: 32
        padding: 0
        font.family: TitanTheme.fontFamily
        font.pixelSize: 12
        font.weight: Font.Medium
        hoverEnabled: true
        Accessible.name: text

        contentItem: Text {
            text: button.symbol ? "" : button.text
            textFormat: Text.PlainText
            font: button.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            color: button.danger && button.hovered ? TitanTheme.danger
                 : button.accent ? TitanTheme.violetBright : TitanTheme.textPrimary

            TitanIcon {
                visible: button.symbol.length > 0
                anchors.centerIn: parent
                name: button.symbol
                color: parent.color
                size: 16
            }
        }
        background: Rectangle {
            radius: 10
            color: button.hovered || button.down
                ? (button.danger ? TitanTheme.dangerFill : TitanTheme.bgCardHover)
                : (button.accent ? TitanTheme.accentFill : TitanTheme.bgCard)
            border.width: button.visualFocus ? 2 : 1
            border.color: button.visualFocus ? TitanTheme.violetBright
                        : (button.accent ? TitanTheme.borderActive : TitanTheme.borderCard)
        }
        Keys.onReturnPressed: click()
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        InboxButton {
            symbol: "chevron-left"
            text: "Back"
            onClicked: root.closeRequested()
        }
        Text {
            Layout.fillWidth: true
            text: "Notifications" + (root.totalCount ? " (" + root.totalCount + ")" : "")
            font.family: TitanTheme.fontFamily
            font.pixelSize: 16
            font.weight: Font.DemiBold
            color: TitanTheme.textPrimary
            elide: Text.ElideRight
        }
        InboxButton {
            text: root.dndActive ? "Do Not Disturb on" : "Do Not Disturb"
            accent: root.dndActive
            Accessible.checkable: true
            Accessible.checked: root.dndActive
            onClicked: notifServer.toggleDnd()
        }
        InboxButton {
            visible: root.totalCount > 0
            text: "Clear all"
            danger: true
            onClicked: notifServer.clearAll()
        }
    }

    component Entry: ColumnLayout {
        id: entry
        required property double notificationId
        required property string headline
        required property string message
        required property string timeText
        required property var choices
        required property bool expanded

        Layout.fillWidth: true
        Layout.leftMargin: 36
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                Layout.fillWidth: true
                text: entry.headline
                textFormat: Text.PlainText
                font.family: TitanTheme.fontFamily
                font.pixelSize: 14
                font.weight: Font.Medium
                color: TitanTheme.textPrimary
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
            Text {
                text: entry.timeText
                font.family: TitanTheme.fontFamily
                font.pixelSize: 12
                color: TitanTheme.textMuted
            }
            InboxButton {
                visible: entry.expanded
                text: "Dismiss notification"
                symbol: "close"
                danger: true
                onClicked: notifServer.dismiss(entry.notificationId)
            }
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: entry.message
            textFormat: Text.PlainText
            font.family: TitanTheme.fontFamily
            font.pixelSize: 13
            color: TitanTheme.textSecondary
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
        }
        Flow {
            id: actionRow
            Layout.fillWidth: true
            Layout.topMargin: 4
            visible: actions.count > 0
            spacing: 6
            Repeater {
                id: actions
                model: entry.choices
                InboxButton {
                    required property var modelData
                    objectName: "notificationAction"
                    width: Math.min(implicitWidth, actionRow.width)
                    text: modelData.label
                    accent: true
                    onClicked: notifServer.invokeAction(entry.notificationId, modelData.key)
                }
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        ListView {
            id: notifList
            anchors.fill: parent
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: root.visible ? notifModel : null
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                id: card
                required property var model
                required property int index
                width: notifList.width
                implicitHeight: content.implicitHeight + 24
                radius: TitanTheme.radiusCard
                color: TitanTheme.bgCard
                border.color: TitanTheme.borderCard

                ColumnLayout {
                    id: content
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            radius: 9
                            color: TitanTheme.accentFill
                            TitanIcon { anchors.centerIn: parent; name: "bell"; size: 15; color: TitanTheme.violetBright }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: card.model.appName
                            textFormat: Text.PlainText
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            color: TitanTheme.textSecondary
                            elide: Text.ElideRight
                            TapHandler {
                                enabled: card.model.itemCount > 1
                                onTapped: notifServer.toggleExpanded(card.index)
                            }
                        }
                        InboxButton {
                            objectName: "expandGroup"
                            visible: card.model.itemCount > 1
                            text: card.model.isExpanded ? "Show latest" : "Show all " + card.model.itemCount
                            onClicked: notifServer.toggleExpanded(card.index)
                        }
                        InboxButton {
                            objectName: "dismissGroup"
                            text: card.model.itemCount > 1 ? "Dismiss group" : "Dismiss notification"
                            symbol: "close"
                            danger: true
                            onClicked: notifServer.dismissAt(card.index)
                        }
                    }

                    Entry {
                        notificationId: card.model.notifId
                        headline: card.model.summary
                        message: card.model.body
                        timeText: card.model.dateStr
                        choices: card.model.actions
                        expanded: card.model.isExpanded
                    }
                    Repeater {
                        model: card.model.isExpanded ? card.model.subItems.slice(1) : []
                        Entry {
                            required property var modelData
                            Layout.topMargin: 10
                            notificationId: modelData.id
                            headline: modelData.summary
                            message: modelData.body
                            timeText: modelData.dateStr
                            choices: modelData.actions
                            expanded: true
                        }
                    }
                }
            }
        }

        ColumnLayout {
            anchors.centerIn: parent
            visible: root.totalCount === 0
            spacing: 8
            TitanIcon { Layout.alignment: Qt.AlignHCenter; name: "bell"; size: 28; color: TitanTheme.textMuted }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "No notifications"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeTitle
                font.weight: Font.Medium
                color: TitanTheme.textSecondary
            }
        }
    }
}
