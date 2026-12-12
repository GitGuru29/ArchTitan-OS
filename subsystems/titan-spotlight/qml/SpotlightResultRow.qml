import QtQuick
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * SpotlightResultRow — ArchTitan Liquid Glass result row with glowing beacon bar
 * and translucent horizontal selection gradient (no harsh solid fills).
 */
Item {
    id: rowContainer
    width: parent ? parent.width : 360

    property int rowIndex: 0
    property bool isSelected: false
    property bool allowHoverSelect: true
    property var modelItem: null
    property color modeAccent: TitanTheme.accent

    signal activated()
    signal hovered()

    readonly property bool showHeader: modelItem && modelItem.isFirstInSection === true && (modelItem.section || "").length > 0
    readonly property int headerH: showHeader ? (rowIndex === 0 ? 22 : 28) : 0
    readonly property int rowH: 48

    height: headerH + rowH

    // ── Section Header ───────────────────────────────────────────────────────
    Item {
        id: sectionHeader
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: rowContainer.headerH
        visible: rowContainer.showHeader

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 18
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 5
            text: (rowContainer.modelItem && rowContainer.modelItem.section) ? rowContainer.modelItem.section.toUpperCase() : ""
            font.family: TitanTheme.fontFamily
            font.pixelSize: 10
            font.weight: TitanTheme.weightBold
            font.letterSpacing: 0.9
            color: TitanTheme.alphaColor(TitanTheme.textMid, 0.65)
        }
    }

    // ── Luminous Liquid Glass Selection Row ──────────────────────────────────
    Rectangle {
        id: rowRoot
        anchors.top: sectionHeader.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 10
        anchors.rightMargin: 8
        height: rowContainer.rowH
        radius: 12

        color: (!rowContainer.isSelected && rowMouse.containsMouse && rowContainer.allowHoverSelect)
               ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.06)
               : "transparent"

        // Clean elevated frosted-glass selection surface (Raycast / Linear grade)
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            opacity: rowContainer.isSelected ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: 80; easing.type: TitanTheme.easingStandard } }

            color: TitanTheme.isDark
                   ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.09)
                   : TitanTheme.alphaColor(rowContainer.modeAccent, 0.12)
            border.width: 1
            border.color: TitanTheme.isDark
                          ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                          : TitanTheme.alphaColor(rowContainer.modeAccent, 0.28)
        }

        // Signature 3px luminous vertical beacon bar on left edge of active row
        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 3
            height: rowContainer.isSelected ? 22 : 0
            radius: 2
            color: rowContainer.modeAccent
            opacity: rowContainer.isSelected ? 1.0 : 0.0

            Behavior on height { NumberAnimation { duration: 130; easing.type: TitanTheme.easingEmphasis } }
            Behavior on opacity { NumberAnimation { duration: 100 } }
        }

        Row {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 12
            spacing: 12

            // 1. Clean Native Icon (zero milky overlay)
            Item {
                id: iconSlot
                anchors.verticalCenter: parent.verticalCenter
                width: 32
                height: 32

                readonly property bool isRealIconType: rowContainer.modelItem && (rowContainer.modelItem.type === "app")

                Image {
                    id: appIcon
                    anchors.centerIn: parent
                    width: 28
                    height: 28
                    source: (iconSlot.isRealIconType && rowContainer.modelItem && rowContainer.modelItem.icon)
                            ? ("image://icon/" + rowContainer.modelItem.icon) : ""
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                    asynchronous: true
                    visible: status === Image.Ready
                }

                Rectangle {
                    anchors.fill: parent
                    radius: 9
                    visible: !appIcon.visible
                    color: rowContainer.isSelected
                           ? TitanTheme.alphaColor(rowContainer.modeAccent, 0.22)
                           : TitanTheme.alphaColor(TitanTheme.textHigh, 0.06)
                    border.width: 1
                    border.color: rowContainer.isSelected
                                  ? TitanTheme.alphaColor(rowContainer.modeAccent, 0.48)
                                  : TitanTheme.alphaColor(TitanTheme.textHigh, 0.10)

                    Text {
                        anchors.centerIn: parent
                        text: {
                            if (!rowContainer.modelItem) return "󰀻";
                            const t = rowContainer.modelItem.type;
                            if (t === "calc") return "󰃬";
                            if (t === "command") return "󰞷";
                            if (t === "clipboard") return "󰅍";
                            if (t === "system") return "󰒓";
                            if (t === "folder") return "󰉋";
                            if (t === "file") return "󰈙";
                            if (t === "web") return "󰖟";
                            return "󰀻";
                        }
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 15
                        color: rowContainer.isSelected ? TitanTheme.textHigh : rowContainer.modeAccent
                    }
                }
            }

            // 2. Title + Single-Line Subtitle
            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(80, parent.width - iconSlot.width - 12 - (rightMeta.width > 0 ? (rightMeta.width + 10) : 0))
                spacing: 2

                Row {
                    width: parent.width
                    spacing: 6

                    Text {
                        id: titleText
                        width: Math.min(implicitWidth, parent.width - (pinStar.visible ? 16 : 0))
                        text: rowContainer.modelItem ? (rowContainer.modelItem.title || "") : ""
                        font.family: (rowContainer.modelItem && (rowContainer.modelItem.type === "calc" || rowContainer.modelItem.type === "command"))
                                     ? TitanTheme.monoFamily : TitanTheme.fontFamily
                        font.pixelSize: 13
                        font.weight: rowContainer.isSelected ? TitanTheme.weightSemiBold : TitanTheme.weightMedium
                        color: TitanTheme.textHigh
                        elide: Text.ElideRight
                    }

                    Text {
                        id: pinStar
                        anchors.verticalCenter: parent.verticalCenter
                        visible: rowContainer.modelItem && rowContainer.modelItem.pinned === true
                        text: "★"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 10
                        color: TitanTheme.warning
                    }
                }

                Text {
                    width: parent.width
                    text: rowContainer.modelItem ? (rowContainer.modelItem.subtitle || "") : ""
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 11
                    color: rowContainer.isSelected ? TitanTheme.textMid : TitanTheme.textLow
                    elide: (rowContainer.modelItem && (rowContainer.modelItem.type === "file" || rowContainer.modelItem.type === "folder"))
                           ? Text.ElideMiddle : Text.ElideRight
                    visible: text.length > 0
                }
            }

            // 3. Right Quick-Jump (^1..^9) or Subtle Type Tag
            Row {
                id: rightMeta
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                // Active return / jump indicator
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: rowContainer.rowIndex < 9 && (rowContainer.isSelected || (rowMouse.containsMouse && rowContainer.allowHoverSelect))
                    height: 20
                    width: visible ? (jumpText.implicitWidth + 12) : 0
                    radius: 6
                    color: rowContainer.isSelected
                           ? TitanTheme.alphaColor(rowContainer.modeAccent, 0.24)
                           : TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)
                    border.width: 1
                    border.color: rowContainer.isSelected
                                  ? TitanTheme.alphaColor(rowContainer.modeAccent, 0.45)
                                  : TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)

                    Text {
                        id: jumpText
                        anchors.centerIn: parent
                        text: rowContainer.isSelected ? "⏎" : ("^" + (rowContainer.rowIndex + 1))
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 10
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }
                }

                // Minimal text tag when unselected
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !rowContainer.isSelected && rowContainer.modelItem &&
                             (rowContainer.modelItem.type === "calc" ||
                              rowContainer.modelItem.type === "command" ||
                              rowContainer.modelItem.type === "file" ||
                              rowContainer.modelItem.type === "folder" ||
                              rowContainer.modelItem.type === "system" ||
                              rowContainer.modelItem.type === "web")
                    text: rowContainer.modelItem ? (rowContainer.modelItem.badge || "") : ""
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 9
                    font.weight: TitanTheme.weightSemiBold
                    font.letterSpacing: 0.5
                    color: TitanTheme.alphaColor(TitanTheme.textLow, 0.80)
                }
            }
        }

        MouseArea {
            id: rowMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: rowContainer.hovered()
            onPositionChanged: rowContainer.hovered()
            onClicked: rowContainer.activated()
        }
    }
}
