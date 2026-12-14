import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanHeaderStrip — ArchTitan OS Control Center Top Identity & Utility Bar.
 *
 * Left:   Circular ArchTitan "A" emblem + online dot + User Identity + "Rise, Titan."
 * Right:  Live Date & Time + Notifications bell (w/ unread dot) + Settings gear
 */
RowLayout {
    id: root

    property int unreadCount: 0
    property bool inboxOpen: false
    property bool calendarOpen: false

    signal identityClicked()
    signal telemetryClicked(string tab)
    signal calendarClicked()
    signal notificationsClicked()
    signal settingsClicked()

    readonly property string userTitle: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.displayName : "ArchTitan"

    property string dateLabel: Qt.formatDate(new Date(), "ddd, MMM d")
    property string timeLabel: Qt.formatTime(new Date(), "h:mm AP")

    Timer {
        interval: 15000
        running: root.visible
        repeat: true
        onTriggered: {
            const now = new Date()
            root.dateLabel = Qt.formatDate(now, "ddd, MMM d")
            root.timeLabel = Qt.formatTime(now, "h:mm AP")
        }
    }

    Layout.fillWidth: true
    spacing: 14

    // ── 1. Titan Identity (Logo + Name + Tagline) ────────────────────────────
    Item {
        Layout.preferredWidth: identRow.implicitWidth
        Layout.preferredHeight: 54

        RowLayout {
            id: identRow
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            // Circular ArchTitan "A" emblem with glowing indigo border + green online dot
            Item {
                Layout.preferredWidth: 50
                Layout.preferredHeight: 50

                Rectangle {
                    anchors.fill: parent
                    radius: 25
                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: TitanTheme.isDark ? Qt.rgba(0.28, 0.22, 0.56, 0.55) : TitanTheme.accentFill
                        }
                        GradientStop {
                            position: 1.0
                            color: TitanTheme.isDark ? Qt.rgba(0.08, 0.07, 0.16, 0.90) : Qt.rgba(1, 1, 1, 0.94)
                        }
                    }
                    border.width: 1.5
                    border.color: identMa.containsMouse ? TitanTheme.borderActive : TitanTheme.borderPanel

                    Image {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: -1
                        width: 30
                        height: 26
                        source: Qt.resolvedUrl("../assets/archtitan-logo-mark.png")
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        mipmap: true
                    }
                }

                // Online status dot
                Rectangle {
                    width: 11
                    height: 11
                    radius: 6
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 1
                    anchors.bottomMargin: 1
                    color: TitanTheme.online
                    border.width: 2
                    border.color: TitanTheme.bgPanel
                }
            }

            ColumnLayout {
                spacing: 1

                RowLayout {
                    spacing: 6

                    Text {
                        text: root.userTitle
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        color: TitanTheme.textPrimary
                        renderType: Text.NativeRendering
                    }

                    TitanIcon {
                        name: "crown"
                        size: 13
                        color: TitanTheme.gold
                        filled: true
                    }
                }

                Text {
                    text: "Titan Identity"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                Text {
                    text: "Rise, Titan."
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    font.italic: true
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }
            }
        }

        MouseArea {
            id: identMa
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.identityClicked()
        }
    }

    Item { Layout.fillWidth: true }

    // ── 2. Date / Time + Notifications Bell + Settings Gear ──────────────────
    RowLayout {
        spacing: 12

        // Clickable Date & Time -> opens ArchTitan Calendar
        Rectangle {
            Layout.preferredWidth: dtCol.implicitWidth + 14
            Layout.preferredHeight: 38
            radius: 10
            color: root.calendarOpen ? TitanTheme.accentFill
                 : (dtMa.containsMouse ? TitanTheme.bgCardHover : "transparent")
            border.width: (root.calendarOpen || dtMa.containsMouse) ? 1 : 0
            border.color: root.calendarOpen ? TitanTheme.borderActive : TitanTheme.borderHover

            ColumnLayout {
                id: dtCol
                anchors.centerIn: parent
                spacing: 0

                Text {
                    Layout.alignment: Qt.AlignRight
                    text: root.dateLabel
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: root.calendarOpen ? TitanTheme.violetBright : TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }

                Text {
                    Layout.alignment: Qt.AlignRight
                    text: root.timeLabel
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }
            }

            MouseArea {
                id: dtMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.calendarClicked()
            }
        }

        // Notifications button
        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            radius: 11
            color: root.inboxOpen ? TitanTheme.accentFill
                 : (bellMa.containsMouse ? TitanTheme.bgCardHover : "transparent")
            border.width: (root.inboxOpen || bellMa.containsMouse) ? 1 : 0
            border.color: root.inboxOpen ? TitanTheme.borderActive : TitanTheme.borderHover

            TitanIcon {
                anchors.centerIn: parent
                name: "bell"
                size: 18
                color: root.inboxOpen ? TitanTheme.violetBright : TitanTheme.textPrimary
            }

            // Unread violet indicator pip
            Rectangle {
                visible: root.unreadCount > 0
                width: 8
                height: 8
                radius: 4
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.topMargin: 6
                anchors.rightMargin: 6
                color: TitanTheme.violet
                border.width: 1.5
                border.color: TitanTheme.bgPanel
            }

            MouseArea {
                id: bellMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.notificationsClicked()
            }
        }

        // Settings button
        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            radius: 11
            color: gearMa.containsMouse ? TitanTheme.bgCardHover : "transparent"
            border.width: gearMa.containsMouse ? 1 : 0
            border.color: TitanTheme.borderHover

            TitanIcon {
                anchors.centerIn: parent
                name: "settings"
                size: 18
                color: gearMa.containsMouse ? TitanTheme.violetBright : TitanTheme.textPrimary
            }

            MouseArea {
                id: gearMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.settingsClicked()
            }
        }
    }
}

