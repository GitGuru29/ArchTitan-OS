import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanInboxView — ArchTitan Liquid Glass Notification Center ("Inbox" tab).
 *
 * Clean Do Not Disturb toggle row, scrollable frosted glass notification cards
 * with group count badges & per-card dismiss, empty state, and Clear All pill.
 */
ColumnLayout {
    id: root

    readonly property bool dndActive: (typeof notifServer !== "undefined" && notifServer) ? notifServer.dndActive : false
    readonly property int totalCount: (typeof notifServer !== "undefined" && notifServer) ? notifServer.totalCount : 0

    Layout.fillWidth: true
    spacing: 10

    // Do Not Disturb toggle row
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 42
        radius: TitanTheme.radiusTile
        color: root.dndActive ? TitanTheme.accentFill : TitanTheme.bgCard
        border.width: 1
        border.color: root.dndActive ? TitanTheme.accentRim : TitanTheme.borderCard

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: if (typeof notifServer !== "undefined" && notifServer) notifServer.toggleDnd()
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 10

            Text {
                text: root.dndActive ? "\udb80\udc9b" : "\udb80\udc9a" // bell-off / bell
                font.family: TitanTheme.monoFamily
                font.pixelSize: 15
                color: root.dndActive ? TitanTheme.accent : TitanTheme.textSecondary
                renderType: Text.NativeRendering
            }

            Text {
                Layout.fillWidth: true
                text: "Do Not Disturb"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.Medium
                color: TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }

            // Minimal pill switch
            Rectangle {
                Layout.preferredWidth: 36
                Layout.preferredHeight: 20
                radius: 10
                color: root.dndActive ? TitanTheme.accent : TitanTheme.bgTrack
                Behavior on color { ColorAnimation { duration: 150 } }

                Rectangle {
                    width: 14
                    height: 14
                    radius: 7
                    anchors.verticalCenter: parent.verticalCenter
                    x: root.dndActive ? parent.width - width - 3 : 3
                    color: "#FFFFFF"
                    Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
                }
            }
        }
    }

    // Notification list or empty state
    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: root.totalCount > 0 ? Math.min(360, Math.max(120, notifList.contentHeight)) : 160

        ListView {
            id: notifList
            anchors.fill: parent
            visible: root.totalCount > 0
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: (typeof notifModel !== "undefined" && notifModel) ? notifModel : null

            delegate: Rectangle {
                id: card
                width: notifList.width
                implicitHeight: cardCol.implicitHeight + 20
                radius: TitanTheme.radiusTile
                color: cardMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
                border.width: 1
                border.color: cardMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

                Behavior on color { ColorAnimation { duration: 130 } }

                MouseArea {
                    id: cardMa
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        if (model.itemCount > 1 && typeof notifServer !== "undefined" && notifServer) {
                            notifServer.toggleExpanded(index)
                        }
                    }
                }

                ColumnLayout {
                    id: cardCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 10
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        // App badge icon
                        Rectangle {
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 26
                            radius: 8
                            color: TitanTheme.accentFill
                            border.width: 1
                            border.color: TitanTheme.accentSubtle

                            Text {
                                anchors.centerIn: parent
                                text: {
                                    const t = (model.iconType || "").toLowerCase()
                                    if (t.indexOf("term") >= 0) return "\uf120"
                                    if (t.indexOf("net") >= 0 || t.indexOf("wifi") >= 0) return "\uf1eb"
                                    if (t.indexOf("mail") >= 0 || t.indexOf("chat") >= 0) return "\uf0e0"
                                    if (t.indexOf("music") >= 0 || t.indexOf("media") >= 0) return "\uf001"
                                    return "\udb80\udc9a"
                                }
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 13
                                color: TitanTheme.accent
                                renderType: Text.NativeRendering
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: model.appName || "System"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeBody
                            font.weight: Font.DemiBold
                            color: TitanTheme.textPrimary
                            elide: Text.ElideRight
                            renderType: Text.NativeRendering
                        }

                        // Group count badge
                        Rectangle {
                            visible: (model.itemCount || 0) > 1
                            Layout.preferredWidth: countLbl.implicitWidth + 10
                            Layout.preferredHeight: 16
                            radius: 8
                            color: TitanTheme.accentFill

                            Text {
                                id: countLbl
                                anchors.centerIn: parent
                                text: String(model.itemCount)
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 10
                                font.weight: Font.Bold
                                color: TitanTheme.accent
                                renderType: Text.NativeRendering
                            }
                        }

                        Text {
                            text: model.dateStr || ""
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: TitanTheme.sizeCaption
                            color: TitanTheme.textMuted
                            renderType: Text.NativeRendering
                        }

                        // Dismiss button
                        Rectangle {
                            Layout.preferredWidth: 20
                            Layout.preferredHeight: 20
                            radius: 6
                            color: closeMa.containsMouse ? TitanTheme.dangerFill : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "\uf00d" // times
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 11
                                color: closeMa.containsMouse ? TitanTheme.danger : TitanTheme.textMuted
                                renderType: Text.NativeRendering
                            }

                            MouseArea {
                                id: closeMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: (mouse) => {
                                    mouse.accepted = true
                                    if (typeof notifServer !== "undefined" && notifServer) {
                                        notifServer.dismissAt(index)
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.leftMargin: 34
                        visible: (model.summary || "").length > 0
                        text: model.summary || ""
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: Font.Medium
                        color: TitanTheme.textPrimary
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.leftMargin: 34
                        visible: (model.body || "").length > 0
                        text: model.body || ""
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeSmall
                        color: TitanTheme.textSecondary
                        wrapMode: Text.WordWrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }
                }
            }
        }

        // Clean empty state
        ColumnLayout {
            anchors.centerIn: parent
            visible: root.totalCount === 0
            spacing: 6

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "\udb80\udc9a" // bell
                font.family: TitanTheme.monoFamily
                font.pixelSize: 24
                color: TitanTheme.textMuted
                renderType: Text.NativeRendering
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "All caught up"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.Medium
                color: TitanTheme.textSecondary
                renderType: Text.NativeRendering
            }
        }
    }

    // Clear All pill button
    Rectangle {
        visible: root.totalCount > 0
        Layout.fillWidth: true
        implicitHeight: 34
        radius: TitanTheme.radiusButton
        color: clearMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard
        border.width: 1
        border.color: clearMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

        Text {
            anchors.centerIn: parent
            text: "Clear All"
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeBody
            font.weight: Font.Medium
            color: clearMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary
            renderType: Text.NativeRendering
        }

        MouseArea {
            id: clearMa
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: if (typeof notifServer !== "undefined" && notifServer) notifServer.clearAll()
        }
    }
}
