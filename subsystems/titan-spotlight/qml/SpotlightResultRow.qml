import QtQuick
import QtQuick.Shapes
import ArchTitan.TitanUI

Item {
    id: row
    required property var modelItem
    required property bool isSelected
    required property color modeAccent
    signal hovered()
    signal activated()

    readonly property string glyph: modelItem.audioIcon || ""
    readonly property bool quick: modelItem.section === "Quick actions"
    readonly property bool topHit: modelItem.section === "Top hit"

    Text {
        x: 12
        height: visible ? 35 : 0
        verticalAlignment: Text.AlignVCenter
        visible: row.modelItem.isFirstInSection === true
        text: row.modelItem.section || ""
        textFormat: Text.PlainText
        color: TitanTheme.textMid
        font.family: TitanTheme.fontFamily
        font.pixelSize: 14
        font.weight: TitanTheme.weightSemiBold
    }

    Rectangle {
        id: button
        anchors.bottom: parent.bottom
        width: parent.width
        height: parent.height - (row.modelItem.isFirstInSection ? 35 : 0)
        radius: 13
        color: TitanTheme.alphaColor(row.modeAccent, row.isSelected ? 0.25 : 0)
        border.color: TitanTheme.alphaColor(row.modeAccent, row.isSelected ? 0.85 : 0)
        Accessible.role: Accessible.ListItem
        Accessible.name: row.modelItem.title || ""
        Accessible.selected: row.isSelected
        Accessible.onPressAction: row.activated()

        Item {
            id: icon
            x: 15
            anchors.verticalCenter: parent.verticalCenter
            width: row.topHit ? 42 : 36
            height: width

            Loader {
                active: row.glyph !== ""
                anchors.fill: parent
                sourceComponent: Rectangle {
                    radius: width * 0.29
                    readonly property color tint: row.glyph === "mic" ? TitanTheme.danger
                                                 : row.glyph === "mixer" ? TitanTheme.success
                                                 : row.glyph === "headphones" ? TitanTheme.info : row.modeAccent
                    gradient: Gradient {
                        GradientStop { position: 0; color: Qt.lighter(tint, 1.04) }
                        GradientStop { position: 1; color: Qt.darker(tint, 1.28) }
                    }
                    Shape {
                        anchors.centerIn: parent
                        width: 24
                        height: 24
                        scale: row.topHit ? 1.10 : 0.9
                        ShapePath {
                            strokeWidth: 1.9
                            capStyle: ShapePath.RoundCap
                            joinStyle: ShapePath.RoundJoin
                            strokeColor: "white"
                            fillColor: "transparent"
                            PathSvg {
                                path: {
                                    switch (row.glyph) {
                                    case "speaker": return "M2 9 H6 L12 4 V20 L6 15 H2 Z M16 8 Q20 12 16 16 M19 5 Q26 12 19 19"
                                    case "headphones": return "M2 16 V12 A10 10 0 0 1 22 12 V16 M2 14 H6 V21 H4 Q2 21 2 19 Z M22 14 H18 V21 H20 Q22 21 22 19 Z"
                                    case "mic": return "M9 11 V5 A3 3 0 0 1 15 5 V6 M5 10 V11 Q5 13 6 14 M19 10 V11 A7 7 0 0 1 9 17 M12 18 V22 M9 22 H15 M3 21 L21 3"
                                    default: return "M4 3 V9 M4 13 V21 M2 9 H6 V13 H2 Z M12 3 V14 M12 18 V21 M10 14 H14 V18 H10 Z M20 3 V7 M20 11 V21 M18 7 H22 V11 H18 Z"
                                    }
                                }
                            }
                        }
                    }
                }
            }
            Image {
                id: appIcon
                anchors.fill: parent
                visible: !row.glyph && status === Image.Ready
                source: !row.glyph && row.modelItem.icon ? "image://icon/" + row.modelItem.icon : ""
                sourceSize: Qt.size(48, 48)
                fillMode: Image.PreserveAspectFit
            }
            Text {
                anchors.centerIn: parent
                visible: !row.glyph && !appIcon.visible
                text: (row.modelItem.title || "?").substring(0, 1).toUpperCase()
                color: TitanTheme.textHigh
                font.family: TitanTheme.fontFamily
                font.pixelSize: 20
            }
        }
        Column {
            x: icon.x + icon.width + 15
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, parent.width - x - 50)
            spacing: 2
            Text {
                width: parent.width
                text: row.modelItem.title || ""
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: TitanTheme.textHigh
                font.family: TitanTheme.fontFamily
                font.pixelSize: row.topHit ? 17 : 16
                font.weight: TitanTheme.weightSemiBold
            }
            Text {
                visible: !row.quick && text.length > 0
                width: parent.width
                text: row.modelItem.subtitle || ""
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: TitanTheme.textMid
                font.family: TitanTheme.fontFamily
                font.pixelSize: 14
            }
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 19
            anchors.verticalCenter: parent.verticalCenter
            text: row.isSelected ? "↵" : row.modelItem.pinned ? "★" : ""
            font.pixelSize: row.isSelected ? 22 : 15
            color: row.isSelected ? TitanTheme.textHigh : TitanTheme.textMid
        }
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onPositionChanged: row.hovered()
            onClicked: row.activated()
        }
    }
}
