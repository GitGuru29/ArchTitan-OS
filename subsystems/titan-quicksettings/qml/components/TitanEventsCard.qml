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

    signal openCalendarRequested(bool openAddForm)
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

                // Quick + Add button (opens native ArchTitan event creator)
                Rectangle {
                    visible: !root.editMode
                    Layout.preferredHeight: 22
                    Layout.preferredWidth: addLbl.implicitWidth + 14
                    radius: 7
                    color: addMa.containsMouse ? TitanTheme.violet : TitanTheme.accentFill
                    border.width: 1
                    border.color: addMa.containsMouse ? TitanTheme.borderActive : TitanTheme.borderHover

                    Text {
                        id: addLbl
                        anchors.centerIn: parent
                        text: "+ Add"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        color: addMa.containsMouse ? "#FFFFFF" : TitanTheme.violetBright
                        renderType: Text.NativeRendering
                    }

                    MouseArea {
                        id: addMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.openCalendarRequested(true)
                    }
                }

                // Open full calendar view
                Text {
                    visible: !root.editMode
                    text: "Calendar →"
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
                        onClicked: root.openCalendarRequested(false)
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

            // Clean, truthful empty state (clicking opens Calendar to add events)
            Item {
                visible: root.events.length === 0
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        text: "No upcoming events"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: Font.Medium
                        color: TitanTheme.textSecondary
                        renderType: Text.NativeRendering
                    }

                    Text {
                        text: "Click + Add or Calendar to schedule an event."
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                        color: TitanTheme.textMuted
                        renderType: Text.NativeRendering
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !root.editMode
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.openCalendarRequested(false)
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

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 96
                Layout.preferredHeight: 64
                source: Qt.resolvedUrl("../assets/archtitan-logo-full.png")
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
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

