import QtQuick
import ArchTitan.TitanUI

Item {
    id: gridContainer

    property string searchText: ""

    readonly property bool liquidGlass: (typeof AppearanceSettings !== "undefined" &&
                                         AppearanceSettings.glassmorphism !== undefined)
                                        ? AppearanceSettings.glassmorphism !== false
                                        : true
    readonly property int columns: 5
    readonly property int rows: 2
    // 8pt spacing rhythm for consistent visual rhythm.
    readonly property int spacing: 8
    readonly property real cellWidth: (width - padding * 2 - spacing * (columns - 1)) / columns
    readonly property real cellHeight: (height - padding * 2 - spacing * (rows - 1)) / rows
    readonly property int outerRadius: 16
    readonly property int padding: 12

    property int activeWorkspaceId: {
        var spaces = hyprland.workspaces || [];
        for (var i = 0; i < spaces.length; ++i) {
            if (spaces[i].active) return spaces[i].id;
        }
        return -1;
    }

    readonly property var filteredWorkspaces: {
        var raw = hyprland.workspaces || [];
        var query = searchText.trim().toLowerCase();
        if (!query) return raw;

        var result = [];
        for (var i = 0; i < raw.length; ++i) {
            var ws = raw[i];
            var matchesWorkspace = String(ws.id).indexOf(query) >= 0;
            var windows = [];
            var list = ws.windows || [];
            for (var j = 0; j < list.length; ++j) {
                var win = list[j];
                var haystack = ((win.title || "") + " " + (win.class || "")).toLowerCase();
                if (matchesWorkspace || haystack.indexOf(query) >= 0) windows.push(win);
            }
            if (!matchesWorkspace && windows.length === 0) continue;

            var copy = {};
            for (var key in ws) copy[key] = ws[key];
            copy.windows = windows;
            copy.windowCount = windows.length;
            result.push(copy);
        }
        return result;
    }

    readonly property int activeIndex: {
        var list = filteredWorkspaces;
        for (var i = 0; i < list.length; ++i) {
            if (list[i].id === activeWorkspaceId) return i;
        }
        return -1;
    }

    // Clean panel background (ii-overview style): dark surface, subtle border.
    Rectangle {
        id: glassSurface
        anchors.fill: parent
        radius: gridContainer.outerRadius
        color: gridContainer.liquidGlass
               ? Qt.rgba(TitanTheme.bg0.r, TitanTheme.bg0.g, TitanTheme.bg0.b, 0.88)
               : TitanTheme.bg0
        border.width: 1
        border.color: gridContainer.liquidGlass
                      ? Qt.rgba(1, 1, 1, 0.08)
                      : Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.16)

        Grid {
            id: grid
            anchors.fill: parent
            anchors.margins: gridContainer.padding
            columns: gridContainer.columns
            rows: gridContainer.rows
            columnSpacing: gridContainer.spacing
            rowSpacing: gridContainer.spacing

            Repeater {
                model: gridContainer.filteredWorkspaces
                delegate: WorkspaceCard {
                    cardWidth: gridContainer.cellWidth
                    cardHeight: gridContainer.cellHeight
                    wsId: modelData.id
                    isActive: modelData.active
                    winCount: modelData.windowCount
                    windowList: modelData.windows
                    hasAudio: modelData.hasAudio || false
                }
            }
        }

        // Active workspace indicator: clear accent border (single focal point).
        Rectangle {
            id: focusRing
            visible: gridContainer.activeIndex >= 0
            x: grid.x + (gridContainer.activeIndex % gridContainer.columns)
                * (gridContainer.cellWidth + gridContainer.spacing) - 2
            y: grid.y + Math.floor(gridContainer.activeIndex / gridContainer.columns)
                * (gridContainer.cellHeight + gridContainer.spacing) - 2
            width: gridContainer.cellWidth + 4
            height: gridContainer.cellHeight + 4
            radius: 14
            color: "transparent"
            border.color: Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.95)
            border.width: 2
            z: 20

            Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
            Behavior on y { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        }
    }
}
