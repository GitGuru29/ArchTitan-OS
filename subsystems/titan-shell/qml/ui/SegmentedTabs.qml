import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    property var items: []        // [{label: "..."}] or ["..."]
    property int activeIndex: 0
    signal selected(int index)

    implicitHeight: 34
    radius: Tokens.radiusSm
    color: Tokens.bgInset
    border.width: 1
    border.color: Tokens.borderCard

    readonly property real segW: items.length > 0 ? (width - 6) / items.length : width

    Rectangle {
        id: pill
        y: 3
        x: 3 + root.activeIndex * root.segW
        width: root.segW
        height: parent.height - 6
        radius: Math.max(4, root.radius - 2)
        color: Tokens.accentFill
        border.width: 1
        border.color: Tokens.borderActive
        Behavior on x { NumberAnimation { duration: Tokens.animMed; easing.type: Easing.OutCubic } }
    }

    Row {
        anchors.fill: parent
        anchors.margins: 3
        Repeater {
            model: root.items
            delegate: Item {
                width: root.segW
                height: parent.height
                property string label: (typeof modelData === "string") ? modelData : (modelData.label || "")
                Text {
                    anchors.centerIn: parent
                    text: label
                    color: root.activeIndex === index ? Tokens.textPrimary : Tokens.textSecondary
                    font.family: Tokens.fontUi
                    font.pixelSize: Tokens.sizeSmall
                    font.weight: root.activeIndex === index ? Font.DemiBold : Font.Medium
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.selected(index)
                }
            }
        }
    }
}
