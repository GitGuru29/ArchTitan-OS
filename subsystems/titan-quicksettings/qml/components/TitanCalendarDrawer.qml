import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanCalendarDrawer — Compact Inline Month Grid.
 *
 * Expands cleanly above the telemetry footer when the Date pill is clicked.
 */
Rectangle {
    id: root

    property int displayYear:  new Date().getFullYear()
    property int displayMonth: new Date().getMonth() // 0..11

    readonly property var monthNames: [
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    ]
    readonly property var dayHeaders: ["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]

    readonly property int todayY: new Date().getFullYear()
    readonly property int todayM: new Date().getMonth()
    readonly property int todayD: new Date().getDate()

    readonly property var calendarCells: {
        const firstDay = new Date(displayYear, displayMonth, 1).getDay()
        const startOffset = (firstDay + 6) % 7 // Monday = 0
        const daysInMonth = new Date(displayYear, displayMonth + 1, 0).getDate()
        const cells = []
        for (let i = 0; i < startOffset; ++i) cells.push(0)
        for (let d = 1; d <= daysInMonth; ++d) cells.push(d)
        while (cells.length % 7 !== 0) cells.push(0)
        return cells
    }

    function stepMonth(delta) {
        let m = displayMonth + delta
        let y = displayYear
        if (m < 0) { m = 11; y -= 1 }
        else if (m > 11) { m = 0; y += 1 }
        displayMonth = m
        displayYear = y
    }

    Layout.fillWidth: true
    implicitHeight: calCol.implicitHeight + 20
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: TitanTheme.borderCard

    ColumnLayout {
        id: calCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10
        spacing: 6

        // Month navigation header
        RowLayout {
            Layout.fillWidth: true

            Rectangle {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                radius: 7
                color: prevMa.containsMouse ? TitanTheme.bgCardHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "\uf053"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    id: prevMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.stepMonth(-1)
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.monthNames[root.displayMonth] + " " + root.displayYear
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeBody
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                renderType: Text.NativeRendering
            }

            Rectangle {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                radius: 7
                color: nextMa.containsMouse ? TitanTheme.bgCardHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "\uf054"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    color: TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    id: nextMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.stepMonth(1)
                }
            }
        }

        // Weekday labels
        GridLayout {
            Layout.fillWidth: true
            columns: 7
            rowSpacing: 2
            columnSpacing: 2

            Repeater {
                model: root.dayHeaders
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }
            }

            Repeater {
                model: root.calendarCells
                Rectangle {
                    readonly property bool isToday: modelData > 0
                        && root.displayYear === root.todayY
                        && root.displayMonth === root.todayM
                        && modelData === root.todayD

                    Layout.fillWidth: true
                    Layout.preferredHeight: 24
                    radius: 7
                    color: isToday ? TitanTheme.accentFill : "transparent"
                    border.width: isToday ? 1 : 0
                    border.color: isToday ? TitanTheme.accentRim : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: modelData > 0 ? String(modelData) : ""
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 11
                        font.weight: isToday ? Font.Bold : Font.Normal
                        color: isToday ? TitanTheme.accent : TitanTheme.textPrimary
                        renderType: Text.NativeRendering
                    }
                }
            }
        }
    }
}
