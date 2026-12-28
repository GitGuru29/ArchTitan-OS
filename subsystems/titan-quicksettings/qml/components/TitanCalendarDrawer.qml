import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../style"

/**
 * TitanCalendarDrawer — ArchTitan OS Native Interactive Calendar & Event Manager.
 *
 * Left:  Full interactive monthly calendar grid with event-indicator dots.
 * Right: Selected day agenda / All Upcoming list + native Add Event form
 *        persisted atomically to ~/.config/archtitan/events.json (plus optional .ics import).
 */
Rectangle {
    id: root

    property bool openAddForm: false
    property string initialDateIso: ""
    signal closeRequested()

    property int viewYear:  (new Date()).getFullYear()
    property int viewMonth: (new Date()).getMonth() // 0..11
    property string selectedIso: formatIso(new Date())
    property bool showAllUpcoming: false
    property bool showForm: false
    property bool formAllDay: false
    property string formError: ""
    property int eventsRev: 0

    function applyInitialSelection() {
        if (initialDateIso && initialDateIso.length === 10) {
            selectedIso = initialDateIso
            const p = initialDateIso.split("-")
            if (p.length === 3) {
                viewYear = parseInt(p[0])
                viewMonth = parseInt(p[1]) - 1
            }
            showAllUpcoming = false
        }
    }

    onInitialDateIsoChanged: applyInitialSelection()

    onOpenAddFormChanged: {
        if (openAddForm) {
            showForm = true
            titleField.forceActiveFocus()
        }
    }

    Component.onCompleted: {
        applyInitialSelection()
        if (openAddForm) {
            showForm = true
            titleField.forceActiveFocus()
        }
    }

    Connections {
        target: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl : null
        function onEventsChanged() {
            root.eventsRev++
        }
    }

    function pad2(n) { return n < 10 ? ("0" + n) : ("" + n) }

    function formatIso(d) {
        return d.getFullYear() + "-" + pad2(d.getMonth() + 1) + "-" + pad2(d.getDate())
    }

    readonly property string todayIso: formatIso(new Date())

    function prettySelectedDate() {
        const parts = selectedIso.split("-")
        if (parts.length !== 3) return selectedIso
        const d = new Date(parseInt(parts[0]), parseInt(parts[1]) - 1, parseInt(parts[2]))
        return Qt.formatDate(d, "ddd, MMM d, yyyy")
    }

    function monthTitle() {
        const d = new Date(viewYear, viewMonth, 1)
        return Qt.formatDate(d, "MMMM yyyy")
    }

    function prevMonth() {
        if (viewMonth === 0) { viewMonth = 11; viewYear -= 1 }
        else { viewMonth -= 1 }
    }

    function nextMonth() {
        if (viewMonth === 11) { viewMonth = 0; viewYear += 1 }
        else { viewMonth += 1 }
    }

    function jumpToday() {
        const now = new Date()
        viewYear = now.getFullYear()
        viewMonth = now.getMonth()
        selectedIso = formatIso(now)
        showAllUpcoming = false
    }

    function buildMonthCells(y, m) {
        const first = new Date(y, m, 1)
        // Monday = 0 .. Sunday = 6
        const startOffset = (first.getDay() + 6) % 7
        const startDate = new Date(y, m, 1 - startOffset)
        const cells = []
        for (let i = 0; i < 42; ++i) {
            const d = new Date(startDate.getFullYear(), startDate.getMonth(), startDate.getDate() + i)
            cells.push({
                day: d.getDate(),
                iso: formatIso(d),
                inMonth: d.getMonth() === m
            })
        }
        return cells
    }

    readonly property var monthCells: buildMonthCells(viewYear, viewMonth)

    readonly property var displayedEvents: {
        // Bind to eventsRev so list refreshes live on add/delete/import
        const _rev = root.eventsRev
        if (typeof ccCtrl === "undefined" || !ccCtrl) return []
        return root.showAllUpcoming ? ccCtrl.events : ccCtrl.eventsForDate(root.selectedIso)
    }

    function submitNewEvent() {
        const t = titleField.text.trim()
        if (t.length === 0) {
            formError = "Enter an event title"
            titleField.forceActiveFocus()
            return
        }
        if (!formAllDay) {
            const tm = timeField.text.trim()
            if (!/^\d{1,2}:\d{2}$/.test(tm)) {
                formError = "Use 24h time like 09:30 or 14:00 (or select All Day)"
                timeField.forceActiveFocus()
                return
            }
        }
        if (typeof ccCtrl !== "undefined" && ccCtrl) {
            const ok = ccCtrl.addEvent(t, root.selectedIso, timeField.text.trim(), root.formAllDay, notesField.text.trim())
            if (ok) {
                titleField.text = ""
                notesField.text = ""
                formError = ""
                showForm = false
                openAddForm = false
            } else {
                formError = "Could not save event"
            }
        }
    }

    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: TitanTheme.borderCard
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        // ── Top Bar ──────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Rectangle {
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
                radius: 10
                color: backMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                TitanIcon { anchors.centerIn: parent; name: "chevron-left"; size: 15; color: TitanTheme.textPrimary }
                MouseArea {
                    id: backMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.openAddForm = false
                        root.closeRequested()
                    }
                }
            }

            TitanIcon { name: "calendar"; size: 19; color: TitanTheme.violetBright }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    text: "ArchTitan Calendar"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeTitle
                    font.weight: Font.DemiBold
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }

                Text {
                    text: "Native schedule · ~/.config/archtitan/events.json"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }
            }

            // Today jump button
            Rectangle {
                Layout.preferredHeight: 28
                Layout.preferredWidth: todayTxt.implicitWidth + 18
                radius: 9
                color: todayMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                Text {
                    id: todayTxt
                    anchors.centerIn: parent
                    text: "Today"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    font.weight: Font.Medium
                    color: TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }
                MouseArea {
                    id: todayMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.jumpToday()
                }
            }

            // Optional .ics import button
            Rectangle {
                Layout.preferredHeight: 28
                Layout.preferredWidth: icsTxt.implicitWidth + 18
                radius: 9
                color: icsMa.containsMouse ? TitanTheme.accentFill : TitanTheme.bgInset
                border.width: 1
                border.color: icsMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard

                Text {
                    id: icsTxt
                    anchors.centerIn: parent
                    text: "Import .ics"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    font.weight: Font.Medium
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }
                MouseArea {
                    id: icsMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.linkCalendarFile()
                }
            }
        }

        // ── Main Two-Column Calendar + Agenda Workspace ──────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14

            // ── LEFT: Interactive Monthly Grid ───────────────────────────────
            Rectangle {
                Layout.preferredWidth: 348
                Layout.fillHeight: true
                radius: 14
                color: TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    // Month Header + Prev / Next
                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            Layout.fillWidth: true
                            text: root.monthTitle()
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeTitle
                            font.weight: Font.DemiBold
                            color: TitanTheme.textPrimary
                            renderType: Text.NativeRendering
                        }

                        Rectangle {
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 26
                            radius: 8
                            color: pmMa.containsMouse ? TitanTheme.bgCardHover : "transparent"
                            TitanIcon { anchors.centerIn: parent; name: "chevron-left"; size: 13; color: TitanTheme.textPrimary }
                            MouseArea { id: pmMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.prevMonth() }
                        }

                        Rectangle {
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 26
                            radius: 8
                            color: nmMa.containsMouse ? TitanTheme.bgCardHover : "transparent"
                            TitanIcon { anchors.centerIn: parent; name: "chevron-right"; size: 13; color: TitanTheme.textPrimary }
                            MouseArea { id: nmMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.nextMonth() }
                        }
                    }

                    // Weekday Names
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 7
                        columnSpacing: 4

                        Repeater {
                            model: ["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]
                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: modelData
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: TitanTheme.textMuted
                                renderType: Text.NativeRendering
                            }
                        }
                    }

                    // 6x7 Day Cells
                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 7
                        columnSpacing: 4
                        rowSpacing: 4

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
                                radius: 10
                                color: isSelected ? TitanTheme.violet
                                     : (dayMa.containsMouse ? TitanTheme.bgCardHover : "transparent")
                                border.width: isToday && !isSelected ? 1.3 : 0
                                border.color: TitanTheme.cyan

                                ColumnLayout {
                                    anchors.centerIn: parent
                                    spacing: 2

                                    Text {
                                        Layout.alignment: Qt.AlignHCenter
                                        text: modelData.day
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 12
                                        font.weight: (isSelected || isToday) ? Font.DemiBold : Font.Normal
                                        color: isSelected ? TitanTheme.accentFg
                                             : (modelData.inMonth ? TitanTheme.textPrimary : Qt.rgba(0.58, 0.64, 0.72, 0.38))
                                        renderType: Text.NativeRendering
                                    }

                                    Rectangle {
                                        Layout.alignment: Qt.AlignHCenter
                                        width: 5
                                        height: 5
                                        radius: 2.5
                                        visible: hasEv
                                        color: isSelected ? TitanTheme.accentFg : TitanTheme.cyan
                                    }
                                }

                                MouseArea {
                                    id: dayMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        root.selectedIso = modelData.iso
                                        root.showAllUpcoming = false
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ── RIGHT: Selected Day Agenda + Native Event Creator ────────────
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                // Agenda Header + Filter + Add Event Button
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        Text {
                            text: root.showAllUpcoming ? "All Upcoming Events" : root.prettySelectedDate()
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeHeading
                            font.weight: Font.DemiBold
                            color: TitanTheme.textPrimary
                            elide: Text.ElideRight
                            renderType: Text.NativeRendering
                        }

                        Text {
                            text: root.displayedEvents.length + (root.displayedEvents.length === 1 ? " event" : " events")
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 10
                            color: TitanTheme.textMuted
                            renderType: Text.NativeRendering
                        }
                    }

                    // Day / All toggle pill
                    Rectangle {
                        Layout.preferredHeight: 26
                        Layout.preferredWidth: tabTxt.implicitWidth + 16
                        radius: 8
                        color: root.showAllUpcoming ? TitanTheme.accentFill : TitanTheme.bgInset
                        border.width: 1
                        border.color: root.showAllUpcoming ? TitanTheme.borderHover : TitanTheme.borderCard

                        Text {
                            id: tabTxt
                            anchors.centerIn: parent
                            text: root.showAllUpcoming ? "Selected Day" : "All Upcoming"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            color: TitanTheme.textSecondary
                            renderType: Text.NativeRendering
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.showAllUpcoming = !root.showAllUpcoming
                        }
                    }

                    // + Add Event button
                    Rectangle {
                        Layout.preferredHeight: 26
                        Layout.preferredWidth: addEvRow.implicitWidth + 16
                        radius: 8
                        color: root.showForm ? TitanTheme.bgInset : TitanTheme.violet
                        border.width: 1
                        border.color: root.showForm ? TitanTheme.borderHover : TitanTheme.borderActive

                        RowLayout {
                            id: addEvRow
                            anchors.centerIn: parent
                            spacing: 4
                            TitanIcon { name: root.showForm ? "close" : "plus"; size: 11; color: root.showForm ? TitanTheme.textPrimary : TitanTheme.accentFg }
                            Text {
                                text: root.showForm ? "Close" : "Add Event"
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: root.showForm ? TitanTheme.textPrimary : TitanTheme.accentFg
                                renderType: Text.NativeRendering
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.showForm = !root.showForm
                                root.formError = ""
                                if (root.showForm) titleField.forceActiveFocus()
                            }
                        }
                    }
                }

                // ── Inline Native Add Event Form ─────────────────────────────
                Rectangle {
                    visible: root.showForm
                    Layout.fillWidth: true
                    implicitHeight: formCol.implicitHeight + 20
                    radius: 13
                    color: TitanTheme.bgInset
                    border.width: 1
                    border.color: TitanTheme.borderHover

                    ColumnLayout {
                        id: formCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 10
                        spacing: 8

                        Text {
                            text: "New event for " + root.prettySelectedDate()
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: TitanTheme.violetBright
                            renderType: Text.NativeRendering
                        }

                        // Title input
                        TextField {
                            id: titleField
                            Layout.fillWidth: true
                            Layout.preferredHeight: 32
                            placeholderText: "Event title (e.g. Architecture Review, Gym, Release)"
                            placeholderTextColor: TitanTheme.textMuted
                            color: TitanTheme.textPrimary
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 12
                            selectByMouse: true
                            leftPadding: 10
                            rightPadding: 10
                            background: Rectangle {
                                radius: 8
                                color: TitanTheme.bgCard
                                border.width: 1
                                border.color: titleField.activeFocus ? TitanTheme.borderActive : TitanTheme.borderCard
                            }
                            Keys.onReturnPressed: root.submitNewEvent()
                        }

                        // Time selector row (All Day vs HH:MM + quick presets)
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Rectangle {
                                Layout.preferredHeight: 26
                                Layout.preferredWidth: 58
                                radius: 7
                                color: root.formAllDay ? TitanTheme.violet : TitanTheme.bgCard
                                border.width: 1
                                border.color: root.formAllDay ? TitanTheme.borderActive : TitanTheme.borderCard
                                Text {
                                    anchors.centerIn: parent
                                    text: "All Day"
                                    font.family: TitanTheme.fontFamily; font.pixelSize: 10; font.weight: Font.Medium
                                    color: root.formAllDay ? TitanTheme.accentFg : TitanTheme.textSecondary
                                    renderType: Text.NativeRendering
                                }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.formAllDay = true }
                            }

                            Rectangle {
                                Layout.preferredHeight: 26
                                Layout.preferredWidth: 52
                                radius: 7
                                color: !root.formAllDay ? TitanTheme.violet : TitanTheme.bgCard
                                border.width: 1
                                border.color: !root.formAllDay ? TitanTheme.borderActive : TitanTheme.borderCard
                                Text {
                                    anchors.centerIn: parent
                                    text: "Time"
                                    font.family: TitanTheme.fontFamily; font.pixelSize: 10; font.weight: Font.Medium
                                    color: !root.formAllDay ? TitanTheme.accentFg : TitanTheme.textSecondary
                                    renderType: Text.NativeRendering
                                }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.formAllDay = false }
                            }

                            TextField {
                                id: timeField
                                visible: !root.formAllDay
                                Layout.preferredWidth: 68
                                Layout.preferredHeight: 26
                                text: "09:00"
                                placeholderText: "HH:MM"
                                placeholderTextColor: TitanTheme.textMuted
                                color: TitanTheme.textPrimary
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                selectByMouse: true
                                background: Rectangle {
                                    radius: 7
                                    color: TitanTheme.bgCard
                                    border.width: 1
                                    border.color: timeField.activeFocus ? TitanTheme.borderActive : TitanTheme.borderCard
                                }
                                Keys.onReturnPressed: root.submitNewEvent()
                            }

                            // Quick time presets
                            Repeater {
                                model: !root.formAllDay ? ["09:00", "14:00", "18:00"] : []
                                Rectangle {
                                    Layout.preferredHeight: 24
                                    Layout.preferredWidth: 44
                                    radius: 6
                                    color: timeField.text === modelData ? TitanTheme.accentFill : "transparent"
                                    border.width: 1
                                    border.color: TitanTheme.borderCard
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData
                                        font.family: TitanTheme.monoFamily; font.pixelSize: 10
                                        color: TitanTheme.textMuted
                                        renderType: Text.NativeRendering
                                    }
                                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: timeField.text = modelData }
                                }
                            }

                            Item { Layout.fillWidth: true }
                        }

                        // Optional notes input + Save button
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            TextField {
                                id: notesField
                                Layout.fillWidth: true
                                Layout.preferredHeight: 30
                                placeholderText: "Notes (optional)"
                                placeholderTextColor: TitanTheme.textMuted
                                color: TitanTheme.textPrimary
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                                selectByMouse: true
                                leftPadding: 10
                                rightPadding: 10
                                background: Rectangle {
                                    radius: 8
                                    color: TitanTheme.bgCard
                                    border.width: 1
                                    border.color: notesField.activeFocus ? TitanTheme.borderActive : TitanTheme.borderCard
                                }
                                Keys.onReturnPressed: root.submitNewEvent()
                            }

                            Rectangle {
                                Layout.preferredHeight: 30
                                Layout.preferredWidth: 92
                                radius: 8
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0.0; color: TitanTheme.gradControlStart }
                                    GradientStop { position: 1.0; color: TitanTheme.gradControlEnd }
                                }
                                border.width: 1
                                border.color: TitanTheme.borderActive

                                Text {
                                    anchors.centerIn: parent
                                    text: "Save Event"
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                    color: TitanTheme.accentFg
                                    renderType: Text.NativeRendering
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.submitNewEvent()
                                }
                            }
                        }

                        Text {
                            visible: root.formError.length > 0
                            text: root.formError
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 10
                            color: TitanTheme.danger
                            renderType: Text.NativeRendering
                        }
                    }
                }

                // ── Scrollable Events List ───────────────────────────────────
                ListView {
                    id: evList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
                    model: root.displayedEvents

                    delegate: Rectangle {
                        width: evList.width
                        height: evRow.implicitHeight + 18
                        radius: 12
                        color: TitanTheme.bgInset
                        border.width: 1
                        border.color: TitanTheme.borderCard

                        RowLayout {
                            id: evRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: 12
                            anchors.rightMargin: 10
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                                radius: 4
                                color: modelData.source === "ics" ? TitanTheme.cyan : TitanTheme.violetBright
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    spacing: 6
                                    Text {
                                        text: (root.showAllUpcoming ? ((modelData.dateLabel || "") + " · ") : "") + (modelData.timeLabel || "")
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 10
                                        color: TitanTheme.textSecondary
                                        renderType: Text.NativeRendering
                                    }
                                    Rectangle {
                                        visible: modelData.source === "ics"
                                        width: 28; height: 14; radius: 4
                                        color: TitanTheme.accentFill
                                        Text { anchors.centerIn: parent; text: ".ics"; font.family: TitanTheme.monoFamily; font.pixelSize: 8; color: TitanTheme.cyan }
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.title || ""
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: TitanTheme.sizeHeading
                                    font.weight: Font.Medium
                                    color: TitanTheme.textPrimary
                                    elide: Text.ElideRight
                                    renderType: Text.NativeRendering
                                }

                                Text {
                                    visible: (modelData.notes || "").length > 0
                                    Layout.fillWidth: true
                                    text: modelData.notes || ""
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 10
                                    color: TitanTheme.textMuted
                                    elide: Text.ElideRight
                                    renderType: Text.NativeRendering
                                }
                            }

                            // Delete button (for ArchTitan native local events)
                            Rectangle {
                                visible: modelData.source === "local"
                                Layout.preferredWidth: 26
                                Layout.preferredHeight: 26
                                radius: 8
                                color: delMa.containsMouse ? TitanTheme.dangerFill : "transparent"

                                TitanIcon {
                                    anchors.centerIn: parent
                                    name: "close"
                                    size: 12
                                    color: delMa.containsMouse ? TitanTheme.danger : TitanTheme.textMuted
                                }

                                MouseArea {
                                    id: delMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.deleteEvent(modelData.id)
                                }
                            }
                        }
                    }

                    // Clean empty state when no events exist for this day
                    Item {
                        visible: evList.count === 0 && !root.showForm
                        anchors.fill: parent

                        ColumnLayout {
                            anchors.centerIn: parent
                            spacing: 6

                            TitanIcon { Layout.alignment: Qt.AlignHCenter; name: "calendar"; size: 28; color: TitanTheme.textMuted }
                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: root.showAllUpcoming ? "No upcoming events scheduled" : "No events on this day"
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeBody
                                font.weight: Font.Medium
                                color: TitanTheme.textSecondary
                                renderType: Text.NativeRendering
                            }
                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: "Click + Add Event above to schedule an event."
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeSmall
                                color: TitanTheme.textMuted
                                renderType: Text.NativeRendering
                            }
                        }
                    }
                }
            }
        }
    }
}

