import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanEventsCard — Live Inline Monthly Calendar + Selected Day Events + ArchTitan Badge.
 *
 * Renders the interactive monthly calendar directly inside the Control Center:
 *  - Left:  Live 6x7 month grid with Today pill, selected date ring, and cyan event dots
 *  - Right: Selected day events, quick "+ Add" button, and compact ArchTitan OS badge
 */
Rectangle {
    id: root

    property bool editMode: false
    property bool canMoveUp: false
    property bool canMoveDown: false
    property string sizeMode: "standard"

    signal openCalendarRequested(bool openAddForm, string isoDate)
    signal moveUpRequested()
    signal moveDownRequested()
    signal removeRequested()

    readonly property string osVer: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.osVersion : "v3.4-R1"

    property int viewYear:  (new Date()).getFullYear()
    property int viewMonth: (new Date()).getMonth()
    property string selectedIso: formatIso(new Date())
    property int eventsRev: 0

    Connections {
        target: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl : null
        function onEventsChanged() { root.eventsRev++ }
    }

    function pad2(n) { return n < 10 ? ("0" + n) : ("" + n) }
    function formatIso(d) { return d.getFullYear() + "-" + pad2(d.getMonth() + 1) + "-" + pad2(d.getDate()) }
    readonly property string todayIso: formatIso(new Date())

    function monthLabel() {
        return Qt.formatDate(new Date(viewYear, viewMonth, 1), "MMM yyyy")
    }

    function selectedLabel() {
        if (selectedIso === todayIso) {
            return "Today · " + Qt.formatDate(new Date(), "MMM d")
        }
        const p = selectedIso.split("-")
        if (p.length !== 3) return selectedIso
        return Qt.formatDate(new Date(parseInt(p[0]), parseInt(p[1]) - 1, parseInt(p[2])), "ddd, MMM d")
    }

    function prevMonth() {
        if (viewMonth === 0) { viewMonth = 11; viewYear -= 1 }
        else { viewMonth -= 1 }
    }

    function nextMonth() {
        if (viewMonth === 11) { viewMonth = 0; viewYear += 1 }
        else { viewMonth += 1 }
    }

    function buildCells(y, m) {
        const first = new Date(y, m, 1)
        const offset = (first.getDay() + 6) % 7 // Mon=0..Sun=6
        const start = new Date(y, m, 1 - offset)
        const out = []
        for (let i = 0; i < 42; ++i) {
            const d = new Date(start.getFullYear(), start.getMonth(), start.getDate() + i)
            out.push({ day: d.getDate(), iso: formatIso(d), inMonth: d.getMonth() === m })
        }
        return out
    }

    readonly property var monthCells: buildCells(viewYear, viewMonth)

    readonly property var dayEvents: {
        const _r = root.eventsRev
        if (typeof ccCtrl === "undefined" || !ccCtrl) return []
        const forDay = ccCtrl.eventsForDate(root.selectedIso)
        if (forDay.length > 0) return forDay
        // When viewing today with no events today, show next upcoming events instead
        return (root.selectedIso === root.todayIso) ? ccCtrl.events : []
    }

    readonly property bool showingFallbackUpcoming: {
        const _r = root.eventsRev
        if (typeof ccCtrl === "undefined" || !ccCtrl) return false
        return root.selectedIso === root.todayIso
            && ccCtrl.eventsForDate(root.todayIso).length === 0
            && ccCtrl.events.length > 0
    }

    Layout.fillWidth: true
    implicitHeight: sizeMode === "compact" ? 148 : 170
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: editMode ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 11
        anchors.rightMargin: 11
        anchors.topMargin: 9
        anchors.bottomMargin: 9
        spacing: 11

        // ── LEFT: LIVE INLINE MONTHLY CALENDAR GRID ──────────────────────────
        ColumnLayout {
            Layout.preferredWidth: 212
            Layout.fillHeight: true
            spacing: 3

            // Month title + < / > arrows
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                TitanIcon { name: "calendar"; size: 13; color: TitanTheme.violetBright }

                Text {
                    Layout.fillWidth: true
                    text: root.monthLabel()
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }

                Rectangle {
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                    radius: 6
                    color: pMa.containsMouse ? TitanTheme.bgCardHover : "transparent"
                    TitanIcon { anchors.centerIn: parent; name: "chevron-left"; size: 11; color: TitanTheme.textSecondary }
                    MouseArea { id: pMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.prevMonth() }
                }

                Rectangle {
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                    radius: 6
                    color: nMa.containsMouse ? TitanTheme.bgCardHover : "transparent"
                    TitanIcon { anchors.centerIn: parent; name: "chevron-right"; size: 11; color: TitanTheme.textSecondary }
                    MouseArea { id: nMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.nextMonth() }
                }
            }

            // Weekday initials
            GridLayout {
                Layout.fillWidth: true
                columns: 7
                columnSpacing: 1

                Repeater {
                    model: ["M", "T", "W", "T", "F", "S", "S"]
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 9
                        font.weight: Font.DemiBold
                        color: TitanTheme.textMuted
                        renderType: Text.NativeRendering
                    }
                }
            }

            // 6x7 Interactive Day Grid
            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: 7
                columnSpacing: 1
                rowSpacing: 1

                Repeater {
                    model: root.monthCells

                    Rectangle {
                        readonly property bool isSelected: modelData.iso === root.selectedIso
                        readonly property bool isToday:    modelData.iso === root.todayIso
                        readonly property bool hasEv: {
                            const _r = root.eventsRev
                            return (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.hasEventsOnDate(modelData.iso) : false
                        }

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 6
                        color: isSelected ? TitanTheme.violet
                             : (dMa.containsMouse ? TitanTheme.bgCardHover : "transparent")
                        border.width: (isToday && !isSelected) ? 1 : 0
                        border.color: TitanTheme.cyan

                        Text {
                            anchors.centerIn: parent
                            anchors.verticalCenterOffset: hasEv ? -2 : 0
                            text: modelData.day
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 10
                            font.weight: (isSelected || isToday) ? Font.DemiBold : Font.Normal
                            color: isSelected ? TitanTheme.accentFg
                                 : (modelData.inMonth ? TitanTheme.textPrimary : Qt.rgba(0.58, 0.64, 0.72, 0.34))
                            renderType: Text.NativeRendering
                        }

                        // Event dot indicator under dates that have scheduled events
                        Rectangle {
                            visible: hasEv
                            width: 3.5
                            height: 3.5
                            radius: 2
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 1.5
                            color: isSelected ? TitanTheme.accentFg : TitanTheme.cyan
                        }

                        MouseArea {
                            id: dMa
                            anchors.fill: parent
                            enabled: !root.editMode
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectedIso = modelData.iso
                            onDoubleClicked: root.openCalendarRequested(true, modelData.iso)
                        }
                    }
                }
            }
        }

        // Hairline vertical divider
        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            color: TitanTheme.divider
        }

        // ── RIGHT: SELECTED DAY SCHEDULE + QUICK "+ ADD" + ARCHTITAN BADGE ───
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6

            // Header: Selected Date + "+ Add" button (or Edit Controls)
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: root.showingFallbackUpcoming ? "Upcoming" : root.selectedLabel()
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    elide: Text.ElideRight
                    renderType: Text.NativeRendering
                }

                // Quick "+ Add" button (opens native ArchTitan event creator on selected date)
                Rectangle {
                    visible: !root.editMode
                    Layout.preferredHeight: 22
                    Layout.preferredWidth: addTxt.implicitWidth + 12
                    radius: 7
                    color: addMa.containsMouse ? TitanTheme.violet : TitanTheme.accentFill
                    border.width: 1
                    border.color: addMa.containsMouse ? TitanTheme.borderActive : TitanTheme.borderHover

                    Text {
                        id: addTxt
                        anchors.centerIn: parent
                        text: "+ Add"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        color: addMa.containsMouse ? TitanTheme.accentFg : TitanTheme.violetBright
                        renderType: Text.NativeRendering
                    }
                    MouseArea {
                        id: addMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.openCalendarRequested(true, root.selectedIso)
                    }
                }

                // Edit mode card controls
                RowLayout {
                    visible: root.editMode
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
            }

            // Events list for selected date (up to 2 rows)
            ColumnLayout {
                visible: root.dayEvents.length > 0
                Layout.fillWidth: true
                spacing: 5

                Repeater {
                    model: root.dayEvents.slice(0, 2)

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        radius: 9
                        color: evMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgInset
                        border.width: 1
                        border.color: TitanTheme.borderCard

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 7

                            Rectangle {
                                Layout.preferredWidth: 6
                                Layout.preferredHeight: 6
                                radius: 3
                                color: index === 0 ? TitanTheme.cyan : TitanTheme.violetBright
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.title || ""
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 11
                                    font.weight: Font.Medium
                                    color: TitanTheme.textPrimary
                                    elide: Text.ElideRight
                                    renderType: Text.NativeRendering
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: (root.showingFallbackUpcoming ? ((modelData.dateLabel || "") + " · ") : "") + (modelData.timeLabel || "")
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 9
                                    color: TitanTheme.textMuted
                                    elide: Text.ElideRight
                                    renderType: Text.NativeRendering
                                }
                            }
                        }

                        MouseArea {
                            id: evMa
                            anchors.fill: parent
                            enabled: !root.editMode
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.openCalendarRequested(false, root.selectedIso)
                        }
                    }
                }
            }

            // Clean empty state when selected day has no events
            Item {
                visible: root.dayEvents.length === 0
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: "No events"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: TitanTheme.textSecondary
                        renderType: Text.NativeRendering
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "Click + Add or double-click a day."
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 10
                        color: TitanTheme.textMuted
                        wrapMode: Text.WordWrap
                        renderType: Text.NativeRendering
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !root.editMode
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.openCalendarRequested(false, root.selectedIso)
                }
            }

            Item { Layout.fillHeight: true; visible: root.dayEvents.length > 0 }

            // Compact ArchTitan OS Emblem Footer Strip
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Image {
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 17
                    source: Qt.resolvedUrl("../assets/archtitan-logo-mark.png")
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }

                Text {
                    text: "ArchTitan OS"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: root.osVer
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 9
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }
            }
        }
    }
}
