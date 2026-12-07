import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanInboxView — Inline Violet-Glass Notification Center (100% Vector Icons).
 */
ColumnLayout {
    id: root

    signal closeRequested()

    readonly property bool dndActive: (typeof notifServer !== "undefined" && notifServer) ? notifServer.dndActive : false
    readonly property int totalCount: (typeof notifServer !== "undefined" && notifServer) ? notifServer.totalCount : 0

    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            radius: 9
            color: backMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
            border.width: 1
            border.color: TitanTheme.borderCard

            TitanIcon { anchors.centerIn: parent; name: "chevron-left"; size: 14; color: TitanTheme.textPrimary }
            MouseArea { id: backMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.closeRequested() }
        }

        Text {
            Layout.fillWidth: true
            text: "Notifications" + (root.totalCount > 0 ? (" (" + root.totalCount + ")") : "")
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeTitle
            font.weight: Font.DemiBold
            color: TitanTheme.textPrimary
            renderType: Text.NativeRendering
        }

        // DND pill toggle
        Rectangle {
            Layout.preferredHeight: 28
            Layout.preferredWidth: dndRow.implicitWidth + 18
            radius: TitanTheme.radiusPill
            color: root.dndActive ? TitanTheme.accentFill : TitanTheme.bgCard
            border.width: 1
            border.color: root.dndActive ? TitanTheme.borderActive : TitanTheme.borderCard

            RowLayout {
                id: dndRow
                anchors.centerIn: parent
                spacing: 6
                TitanIcon { name: "dnd"; size: 13; color: root.dndActive ? TitanTheme.violetBright : TitanTheme.textMuted }
                Text { text: root.dndActive ? "DND On" : "DND Off"; font.family: TitanTheme.fontFamily; font.pixelSize: 11; color: TitanTheme.textPrimary; renderType: Text.NativeRendering }
            }

            MouseArea {
                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof notifServer !== "undefined" && notifServer) notifServer.toggleDnd()
            }
        }

        Rectangle {
            visible: root.totalCount > 0
            Layout.preferredHeight: 28
            Layout.preferredWidth: 74
            radius: TitanTheme.radiusPill
            color: clrMa.containsMouse ? TitanTheme.dangerFill : TitanTheme.bgCard
            border.width: 1
            border.color: clrMa.containsMouse ? TitanTheme.dangerRim : TitanTheme.borderCard

            Text { anchors.centerIn: parent; text: "Clear All"; font.family: TitanTheme.fontFamily; font.pixelSize: 11; color: clrMa.containsMouse ? TitanTheme.danger : TitanTheme.textSecondary; renderType: Text.NativeRendering }
            MouseArea {
                id: clrMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof notifServer !== "undefined" && notifServer) notifServer.clearAll()
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        ListView {
            id: notifList
            anchors.fill: parent
            visible: root.totalCount > 0
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: (typeof notifModel !== "undefined" && notifModel) ? notifModel : null

            delegate: Rectangle {
                width: notifList.width
                implicitHeight: nCol.implicitHeight + 20
                radius: 14
                color: cardMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
                border.width: 1
                border.color: cardMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

                MouseArea {
                    id: cardMa
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        if (model.itemCount > 1 && typeof notifServer !== "undefined" && notifServer)
                            notifServer.toggleExpanded(index)
                    }
                }

                ColumnLayout {
                    id: nCol
                    anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                    anchors.margins: 10
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 28; Layout.preferredHeight: 28; radius: 9
                            color: TitanTheme.accentFill
                            border.width: 1; border.color: TitanTheme.borderCard
                            TitanIcon { anchors.centerIn: parent; name: "bell"; size: 14; color: TitanTheme.violetBright }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: model.appName || "System"
                            font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeBody; font.weight: Font.DemiBold
                            color: TitanTheme.textPrimary; elide: Text.ElideRight; renderType: Text.NativeRendering
                        }

                        Text {
                            text: model.dateStr || ""
                            font.family: TitanTheme.monoFamily; font.pixelSize: TitanTheme.sizeCaption
                            color: TitanTheme.textMuted; renderType: Text.NativeRendering
                        }

                        Rectangle {
                            Layout.preferredWidth: 22; Layout.preferredHeight: 22; radius: 7
                            color: xMa.containsMouse ? TitanTheme.dangerFill : "transparent"
                            TitanIcon { anchors.centerIn: parent; name: "close"; size: 11; color: xMa.containsMouse ? TitanTheme.danger : TitanTheme.textMuted }
                            MouseArea {
                                id: xMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: (m) => {
                                    m.accepted = true
                                    if (typeof notifServer !== "undefined" && notifServer) notifServer.dismissAt(index)
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true; Layout.leftMargin: 36
                        visible: (model.summary || "").length > 0
                        text: model.summary || ""
                        font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeBody; font.weight: Font.Medium
                        color: TitanTheme.textPrimary; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }

                    Text {
                        Layout.fillWidth: true; Layout.leftMargin: 36
                        visible: (model.body || "").length > 0
                        text: model.body || ""
                        font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeSmall
                        color: TitanTheme.textSecondary; wrapMode: Text.WordWrap; maximumLineCount: 3; elide: Text.ElideRight
                        renderType: Text.NativeRendering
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
                font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeTitle; font.weight: Font.Medium
                color: TitanTheme.textSecondary; renderType: Text.NativeRendering
            }
        }
    }
}
