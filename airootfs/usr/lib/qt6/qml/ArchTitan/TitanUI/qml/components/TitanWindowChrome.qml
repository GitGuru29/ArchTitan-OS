import QtQuick
import QtQuick.Layouts
import ArchTitan.TitanUI

/* TitanWindowChrome — TDL 3.0 unified frameless Liquid Glass window frame.
 *
 * Supplies the shared ArchTitan Obsidian-Indigo Liquid Glass shell:
 * outer luminous border, 1px top specular highlight, subtle accent top aura,
 * draggable header bar with optional custom header slot, and unified window
 * control buttons. Zero shader/layer overhead (Hyprland provides blur).
 */
Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property string glyph: ""
    property bool showMinimize: true
    property bool showMaximize: true
    property bool showClose: true
    property bool showHeader: true
    property bool showTopAura: true
    property int headerHeight: 48
    property var targetWindow: Window.window

    property alias headerExtra: extraSlot.data
    default property alias content: bodySlot.data

    signal closeRequested()

    radius: TitanTheme.radiusPanel
    color: TitanTheme.bgPanel
    border.width: 1
    border.color: TitanTheme.borderPanel
    clip: true

    // Subtle top ambient aura
    Rectangle {
        visible: root.showTopAura
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
        height: 88
        radius: Math.max(0, root.radius - 1)
        gradient: Gradient {
            GradientStop { position: 0.0; color: TitanTheme.bgPanelTopTint }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // Crisp 1px top specular rim
    Rectangle {
        anchors {
            left: parent.left; right: parent.right; top: parent.top
            leftMargin: root.radius; rightMargin: root.radius; topMargin: 1
        }
        height: 1
        color: TitanTheme.borderTopSpec
        opacity: 0.85
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Draggable title bar
        Item {
            id: titleBar
            visible: root.showHeader
            Layout.fillWidth: true
            Layout.preferredHeight: root.headerHeight

            DragHandler {
                grabPermissions: TapHandler.CanTakeOverFromAnything
                onActiveChanged: if (active && root.targetWindow) root.targetWindow.startSystemMove()
            }

            RowLayout {
                anchors { fill: parent; leftMargin: TitanTheme.space4; rightMargin: TitanTheme.space3 }
                spacing: TitanTheme.space3

                Text {
                    visible: root.glyph !== ""
                    text: root.glyph
                    color: TitanTheme.accentLight
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 16
                }

                ColumnLayout {
                    spacing: 0
                    visible: root.title !== "" || root.subtitle !== ""
                    Text {
                        visible: root.title !== ""
                        text: root.title
                        color: TitanTheme.textHigh
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: TitanTheme.weightSemiBold
                    }
                    Text {
                        visible: root.subtitle !== ""
                        text: root.subtitle
                        color: TitanTheme.textLow
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                    }
                }

                RowLayout {
                    id: extraSlot
                    Layout.fillWidth: true
                    spacing: TitanTheme.space2
                }

                // Unified window controls
                Row {
                    spacing: 6

                    Rectangle {
                        visible: root.showMinimize
                        width: 28; height: 28; radius: 8
                        color: minHover.hovered ? TitanTheme.bgCardHover : "transparent"
                        border.width: minHover.hovered ? 1 : 0
                        border.color: TitanTheme.borderCard
                        Text {
                            anchors.centerIn: parent
                            text: "─"
                            color: TitanTheme.textMid
                            font.pixelSize: 11
                        }
                        HoverHandler { id: minHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: if (root.targetWindow) root.targetWindow.showMinimized() }
                    }

                    Rectangle {
                        visible: root.showMaximize
                        width: 28; height: 28; radius: 8
                        color: maxHover.hovered ? TitanTheme.bgCardHover : "transparent"
                        border.width: maxHover.hovered ? 1 : 0
                        border.color: TitanTheme.borderCard
                        Text {
                            anchors.centerIn: parent
                            text: "□"
                            color: TitanTheme.textMid
                            font.pixelSize: 12
                        }
                        HoverHandler { id: maxHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler {
                            onTapped: {
                                if (!root.targetWindow) return
                                if (root.targetWindow.visibility === Window.Maximized)
                                    root.targetWindow.showNormal()
                                else
                                    root.targetWindow.showMaximized()
                            }
                        }
                    }

                    Rectangle {
                        visible: root.showClose
                        width: 28; height: 28; radius: 8
                        color: closeHover.hovered ? TitanTheme.dangerFill : "transparent"
                        border.width: closeHover.hovered ? 1 : 0
                        border.color: TitanTheme.dangerRim
                        Text {
                            anchors.centerIn: parent
                            text: "✕"
                            color: closeHover.hovered ? TitanTheme.danger : TitanTheme.textMid
                            font.pixelSize: 11
                        }
                        HoverHandler { id: closeHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler {
                            onTapped: {
                                root.closeRequested()
                                if (root.targetWindow) root.targetWindow.close()
                            }
                        }
                    }
                }
            }

            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: 1
                color: TitanTheme.divider
            }
        }

        // Main app body
        Item {
            id: bodySlot
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}

