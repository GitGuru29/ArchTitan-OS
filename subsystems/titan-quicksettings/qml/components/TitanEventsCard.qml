import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanEventsCard — Upcoming Calendar Events (.ics) + ArchTitan OS Identity Badge.
 *
 * Displays real upcoming events from configured local .ics providers; when none
 * is configured, renders a clean, actionable empty state (zero fabricated events).
 */
Rectangle {
    id: root

    property bool editMode: false
    property bool canMoveUp: false
    property bool canMoveDown: false
    property string sizeMode: "standard"

    signal moveUpRequested()
    signal moveDownRequested()
    signal removeRequested()

    readonly property bool hasCalendar: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.calendarConfigured : false
    readonly property var events:       (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.events : []
    readonly property string osVer:     (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.osVersion : "v3.4-R1"

    Layout.fillWidth: true
    implicitHeight: sizeMode === "compact" ? 108 : 132
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: editMode ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        // Left: Upcoming Events
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TitanIcon { name: "calendar"; size: 17; color: TitanTheme.violetBright }

                Text {
                    Layout.fillWidth: true
                    text: "Upcoming Events"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeHeading
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }

                Text {
                    visible: !root.editMode
                    text: root.hasCalendar ? "Refresh" : "Link .ics →"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    font.weight: Font.Medium
                    color: linkMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.violetBright
                    renderType: Text.NativeRendering

                    MouseArea {
                        id: linkMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (typeof ccCtrl !== "undefined" && ccCtrl) {
                                if (root.hasCalendar) ccCtrl.refreshEvents()
                                else ccCtrl.linkCalendarFile()
                            }
                        }
                    }
                }
            }

            // Real event rows
            ColumnLayout {
                visible: root.events.length > 0
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: root.events.slice(0, 2)

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 7
                            Layout.preferredHeight: 7
                            radius: 4
                            color: index === 0 ? TitanTheme.violetBright : TitanTheme.textMuted
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0

                            Text {
                                text: (modelData.dateLabel || "") + "  " + (modelData.timeLabel || "")
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: TitanTheme.sizeCaption
                                color: TitanTheme.textMuted
                                renderType: Text.NativeRendering
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modelData.title || ""
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeBody
                                font.weight: Font.Medium
                                color: TitanTheme.textPrimary
                                elide: Text.ElideRight
                                renderType: Text.NativeRendering
                            }
                        }
                    }
                }
            }

            // Clean, truthful empty state (no fake events!)
            Item {
                visible: root.events.length === 0
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        text: root.hasCalendar ? "No upcoming events" : "No calendar provider linked"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: Font.Medium
                        color: TitanTheme.textSecondary
                        renderType: Text.NativeRendering
                    }

                    Text {
                        text: root.hasCalendar
                              ? "Your schedule is clear."
                              : "Link a local .ics file to show upcoming events."
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                        color: TitanTheme.textMuted
                        renderType: Text.NativeRendering
                    }
                }
            }
        }

        // Hairline vertical divider
        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            color: TitanTheme.divider
        }

        // Right: ArchTitan OS Emblem & Version Badge (plus Edit Mode card controls)
        ColumnLayout {
            Layout.preferredWidth: 108
            Layout.fillHeight: true
            spacing: 4

            RowLayout {
                visible: root.editMode
                Layout.alignment: Qt.AlignRight
                spacing: 3
                Rectangle {
                    visible: root.canMoveUp
                    width: 20; height: 20; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-up"; size: 11; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveUpRequested() }
                }
                Rectangle {
                    visible: root.canMoveDown
                    width: 20; height: 20; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-down"; size: 11; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveDownRequested() }
                }
                Rectangle {
                    width: 20; height: 20; radius: 6; color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "close"; size: 10; color: TitanTheme.danger }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.removeRequested() }
                }
            }

            Item { Layout.fillHeight: true }

            TitanIcon {
                Layout.alignment: Qt.AlignHCenter
                name: "logo"
                size: 36
                color: TitanTheme.violetBright
                filled: true
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "ArchTitan OS"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeBody
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: root.osVer
                font.family: TitanTheme.monoFamily
                font.pixelSize: TitanTheme.sizeCaption
                color: TitanTheme.textMuted
                renderType: Text.NativeRendering
            }

            Item { Layout.fillHeight: true }
        }
    }
}

