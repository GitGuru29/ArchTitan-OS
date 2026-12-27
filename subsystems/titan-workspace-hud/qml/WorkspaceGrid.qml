import QtQuick
import QtQuick.Controls
import ArchTitan.TitanUI

Item {
    id: overview
    required property bool guideVisible
    signal dismiss()
    property int selectedId: 0
    property int selectedWindow: -1
    readonly property var spaces: hyprland.workspaces
    readonly property int selected: {
        const wanted = selectedId || hyprland.activeWorkspace
        const index = spaces.findIndex(space => space.id === wanted)
        return index >= 0 ? index : spaces.findIndex(space => space.id === hyprland.activeWorkspace)
    }
    readonly property var current: spaces[selected] || null
    readonly property var windows: current ? current.windows : []
    readonly property int newId: {
        let id = 1
        for (const space of spaces) {
            if (space.id !== id) break
            ++id
        }
        return id
    }
    readonly property int cardWidth: Math.round(Math.max(144, Math.min(330, width * 0.20, height * 0.36)))
    readonly property int cardHeight: Math.round(cardWidth * 0.48)
    readonly property int gap: Math.round(cardWidth * 0.105)

    function resetSelection() {
        selectedId = 0
        selectedWindow = -1
        Qt.callLater(revealWorkspace)
    }
    function revealWorkspace() {
        if (selected >= 0) strip.positionViewAtIndex(selected, ListView.Contain)
    }
    function inspect(index) {
        if (!spaces.length) return
        selectedId = spaces[(index + spaces.length) % spaces.length].id
        selectedWindow = -1
        revealWorkspace()
    }
    function switchTo(id) {
        hyprland.switchToWorkspace(id)
        dismiss()
    }
    function focusClient(win) {
        hyprland.focusWindow(win.address)
        dismiss()
    }
    function moveClient(address, target) {
        if (current && target !== current.id) hyprland.moveWindowToWorkspace(address, target)
    }
    function selectWindow(index) {
        selectedWindow = Math.max(-1, Math.min(index, windows.length - 1))
        if (selectedWindow >= 0) tiles.positionViewAtIndex(selectedWindow, GridView.Contain)
    }
    onSelectedChanged: Qt.callLater(revealWorkspace)
    onWindowsChanged: {
        if (selectedWindow >= windows.length) selectedWindow = -1
    }

    Keys.onPressed: event => {
        const key = event.key
        event.accepted = true
        if (key === Qt.Key_Escape) dismiss()
        else if (key >= Qt.Key_0 && key <= Qt.Key_9) switchTo(key === Qt.Key_0 ? 10 : key - Qt.Key_0)
        else if (key === Qt.Key_Plus || key === Qt.Key_Equal) switchTo(newId)
        else if (key === Qt.Key_Return || key === Qt.Key_Enter || key === Qt.Key_Space) {
            if (windows[selectedWindow]) focusClient(windows[selectedWindow])
            else if (current) switchTo(current.id)
        } else if (key === Qt.Key_Backtab) {
            selectWindow(selectedWindow < 0 ? windows.length - 1 : selectedWindow - 1)
        } else if (key === Qt.Key_Tab) {
            selectWindow(selectedWindow + 1 === windows.length ? -1 : selectedWindow + 1)
        } else if (key === Qt.Key_Down) {
            selectWindow(selectedWindow < 0 ? 0 : selectedWindow + tiles.columns)
        } else if (key === Qt.Key_Up) {
            selectWindow(selectedWindow - tiles.columns)
        } else if (key === Qt.Key_Left || key === Qt.Key_Right) {
            const step = key === Qt.Key_Left ? -1 : 1
            if (selectedWindow < 0) inspect(selected + step)
            else selectWindow((selectedWindow + step + windows.length) % windows.length)
        } else event.accepted = false
    }

    ListView {
        id: strip
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.round(parent.height * 0.063)
        width: Math.min(parent.width - 136, count * (overview.cardWidth + spacing) - spacing)
        height: overview.cardHeight + 44
        orientation: ListView.Horizontal
        spacing: overview.gap
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: overview.spaces
        currentIndex: overview.selected
        keyNavigationEnabled: false
        delegate: WorkspaceCard {
            required property int index
            required property var modelData
            width: overview.cardWidth
            height: strip.height
            workspace: modelData
            selected: index === overview.selected
            onChosen: overview.switchTo(modelData.id)
            onInspected: overview.inspect(index)
            onMoved: address => overview.moveClient(address, modelData.id)
        }
        WheelHandler {
            onWheel: event => {
                const change = event.angleDelta.y || event.angleDelta.x
                if (change) overview.inspect(overview.selected + (change > 0 ? -1 : 1))
                event.accepted = true
            }
        }
    }

    Rectangle {
        id: add
        x: strip.x + strip.width + Math.min(overview.gap, 19)
        y: strip.y + (overview.cardHeight - height) / 2
        width: 42
        height: width
        radius: 21
        color: addDrop.containsDrag || addMouse.containsMouse ? TitanTheme.accent : Qt.rgba(1, 1, 1, 0.15)
        border.color: Qt.rgba(1, 1, 1, 0.35)
        Accessible.role: Accessible.Button
        Accessible.name: "New workspace " + overview.newId
        Accessible.onPressAction: overview.switchTo(overview.newId)
        Text {
            anchors.centerIn: parent
            text: "+"
            font.family: TitanTheme.fontFamily
            font.pixelSize: 25
            color: "white"
        }
        MouseArea {
            id: addMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: overview.switchTo(overview.newId)
        }
        DropArea {
            id: addDrop
            anchors.fill: parent
            keys: ["titan-window"]
            onDropped: drop => {
                overview.moveClient(drop.source.address, overview.newId)
                drop.acceptProposedAction()
            }
        }
    }

    GridView {
        id: tiles
        readonly property int columns: Math.max(1, Math.min(count, count <= 4 ? 2 : 3,
                                                     Math.floor(overview.width / 330)))
        readonly property int rows: Math.max(1, Math.ceil(count / columns))
        readonly property int topEdge: strip.y + strip.height + Math.round(overview.height * 0.035)
        readonly property int room: Math.max(110, overview.height - topEdge
                                    - (overview.guideVisible ? 74 + overview.height * 0.05 : 20))
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.max(148, Math.min(cellWidth * 0.52 + 56, room / Math.min(rows, 2)))
        width: Math.floor(Math.min(overview.width * 0.82, columns * 760))
        height: Math.min(rows * cellHeight, room)
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.round(topEdge + (room - height) / 2)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: overview.windows
        currentIndex: overview.selectedWindow
        keyNavigationEnabled: false
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
        delegate: WindowTile {
            required property int index
            required property var modelData
            width: tiles.cellWidth
            height: tiles.cellHeight
            client: modelData
            selected: index === overview.selectedWindow
            onChosen: overview.focusClient(modelData)
            onClosed: hyprland.closeWindow(modelData.address)
            onDragging: (point) => {
                const pos = mapToItem(overview, point.x, point.y)
                ghost.x = pos.x - ghost.width / 2
                ghost.y = pos.y - ghost.height / 2
                ghost.address = modelData.address
                ghost.icon = modelData.icon
                ghost.Drag.active = true
            }
            onReleased: ghost.Drag.drop()
            onCancelled: ghost.Drag.cancel()
        }
    }
    Text {
        anchors.centerIn: tiles
        visible: overview.current !== null && !tiles.count
        text: "No windows on this workspace"
        color: "white"
        font.family: TitanTheme.fontFamily
        font.pixelSize: 17
        style: Text.Raised
        styleColor: "black"
    }

    Rectangle {
        id: ghost
        property string address
        property string icon
        width: 70
        height: 54
        radius: 12
        color: TitanTheme.base
        border.color: TitanTheme.accentLight
        visible: Drag.active
        Drag.keys: ["titan-window"]
        Drag.hotSpot: Qt.point(width / 2, height / 2)
        Image { anchors.centerIn: parent; source: ghost.icon; sourceSize: Qt.size(32, 32) }
    }
}
