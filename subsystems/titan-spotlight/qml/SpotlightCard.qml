import QtQuick
import QtQuick.Controls
import ArchTitan.TitanUI

Rectangle {
    id: card
    property alias input: searchHeader
    property int availableHeight: 520
    property bool previewOpen: false
    signal closeRequested()

    readonly property bool liquidGlass: typeof AppearanceSettings === "undefined"
                                        || AppearanceSettings.glassmorphism !== false
    readonly property real glassAlpha: liquidGlass ? 0.78 + 0.22 * TitanTheme.glassOpacity : 1
    readonly property color modeAccent: spotlight.isClipboardMode ? TitanTheme.mauve
                                        : spotlight.hasCalcResult ? TitanTheme.teal
                                        : spotlight.isCommandMode ? TitanTheme.peach
                                        : spotlight.isFileMode ? TitanTheme.info : TitanTheme.accent
    readonly property color rule: TitanTheme.alphaColor(TitanTheme.textHigh, 0.23)
    readonly property int inset: width < 480 ? 12 : 20
    readonly property int headerHeight: searchHeader.height + inset * 2
    readonly property int resultHeight: {
        const rows = spotlight.results
        const available = Math.max(72, availableHeight - headerHeight - footer.height - 8)
        if (previewOpen) return Math.min(378, available)
        if (!rows.length) return Math.min(104, available)
        // Stop on a complete row. More matches remain reachable by scrolling or Tab.
        let h = 0
        const count = rows[0].audioIcon === "speaker" && rows[0].section === "Top hit" ? 4 : 5
        for (let i = 0; i < Math.min(count, rows.length); ++i) {
            const next = h + rowHeight(rows[i])
            if (next > available && h) break
            h = next
        }
        return Math.min(h, available)
    }
    function rowHeight(item) {
        return (item.isFirstInSection ? 35 : 0)
                + (item.section === "Top hit" ? 62 : item.section === "Quick actions" ? 46 : 55)
    }
    function togglePreview() {
        if (spotlight.results.length) previewOpen = !previewOpen
        searchHeader.inputItem.forceActiveFocus()
    }

    height: headerHeight + (spotlight.expanded ? resultHeight + footer.height + 8 : 0)
    radius: 23
    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.39)
    gradient: Gradient {
        GradientStop { position: 0; color: TitanTheme.alphaColor(TitanTheme.surface0, card.glassAlpha) }
        GradientStop { position: 1; color: TitanTheme.alphaColor(TitanTheme.mantle, card.glassAlpha) }
    }

    SpotlightInput {
        id: searchHeader
        x: card.inset
        y: card.inset
        width: card.width - 2 * x
        modeAccent: card.modeAccent
        onEscapePressed: {
            if (card.previewOpen) card.togglePreview()
            else card.closeRequested()
        }
        onReturnPressed: spotlight.activateCurrent()
        onSecondaryReturnPressed: spotlight.secondaryActivateCurrent()
        onUpPressed: spotlight.selectUp()
        onDownPressed: spotlight.selectDown()
        onPageUpPressed: spotlight.selectPageUp()
        onPageDownPressed: spotlight.selectPageDown()
        onPreviewPressed: card.togglePreview()
    }

    Item {
        x: card.inset
        y: card.headerHeight
        width: card.width - x * 2
        height: card.resultHeight
        visible: spotlight.expanded

        Rectangle { width: parent.width; height: 1; color: card.rule }

        ListView {
            id: results
            width: details.active ? (card.width < 630 ? 0 : parent.width * 0.52) : parent.width
            height: parent.height
            visible: width > 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: spotlight.results
            currentIndex: spotlight.selectedIndex
            highlightFollowsCurrentItem: false
            keyNavigationEnabled: false
            ScrollBar.vertical: ScrollBar { width: 5; policy: ScrollBar.AsNeeded }

            delegate: SpotlightResultRow {
                required property int index
                required property var modelData
                width: results.width
                height: card.rowHeight(modelData)
                modelItem: modelData
                isSelected: index === spotlight.selectedIndex
                modeAccent: card.modeAccent
                onHovered: spotlight.selectedIndex = index
                onActivated: spotlight.activate(index)
            }

            Connections {
                target: spotlight
                function onQueryChanged() { card.previewOpen = false }
                function onSelectedIndexChanged() {
                    results.positionViewAtIndex(spotlight.selectedIndex, ListView.Contain)
                }
                function onResultsChanged() {
                    if (!spotlight.results.length) card.previewOpen = false
                    Qt.callLater(results.revealSelection)
                }
            }
            function revealSelection() {
                if (count) positionViewAtIndex(spotlight.selectedIndex, ListView.Contain)
            }
        }
        Loader {
            id: details
            active: card.previewOpen && spotlight.expanded
            x: results.width
            width: parent.width - x
            height: parent.height
            sourceComponent: SpotlightPreviewPane {
                modeAccent: card.modeAccent
                liquidGlass: card.liquidGlass
                glassAlpha: card.glassAlpha
            }
        }
        Text {
            visible: !results.count
            anchors.centerIn: parent
            text: spotlight.searchingFiles ? "Searching files…" : spotlight.isClipboardMode
                  ? "No clipboard matches" : spotlight.isCommandMode ? "Type a command" : "No matches"
            font.family: TitanTheme.fontFamily
            font.pixelSize: 15
            color: TitanTheme.textMid
        }
    }

    SpotlightFooter {
        id: footer
        x: card.inset
        width: card.width - x * 2
        anchors.bottom: parent.bottom
        visible: spotlight.expanded
        previewOpen: card.previewOpen
        onTogglePreview: card.togglePreview()
    }
}
