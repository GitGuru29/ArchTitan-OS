import QtQuick

Rectangle {
    id: root
    property bool inset: false
    property bool hoverEnabled: false
    property bool hovered: hoverArea.containsMouse

    radius: Tokens.radiusCard
    color: inset ? Tokens.bgInset
         : (hoverEnabled && hovered ? Tokens.bgCardHover : Tokens.bgCard)
    border.width: 1
    border.color: hoverEnabled && hovered ? Tokens.borderHover : Tokens.borderCard
    Behavior on color { ColorAnimation { duration: Tokens.animFast } }
    Behavior on border.color { ColorAnimation { duration: Tokens.animFast } }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: root.hoverEnabled
        acceptedButtons: Qt.NoButton
    }
}
