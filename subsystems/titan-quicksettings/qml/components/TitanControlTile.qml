import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanControlTile — Left-Column Quick System Control Tile.
 *
 * Matches ArchTitan Control Center visual spec:
 *  - Active: luminous diagonal violet-indigo gradient + bright rim + white vector icon
 *  - Inactive: translucent dark-indigo glass + violet hairline + soft lavender vector icon
 *  - Edit mode: disables accidental toggles; reveals reorder, size cycle, and remove controls
 */
Rectangle {
    id: root

    property string iconName: ""
    property string title: ""
    property string subtitle: ""
    property bool active: false
    property bool disabled: false
    property bool busy: false
    property bool hasSubpanel: true
    property bool editMode: false
    property bool canMoveUp: false
    property bool canMoveDown: false
    property string sizeMode: "standard" // compact | standard | expanded

    signal clicked()
    signal subpanelClicked()
    signal moveUpRequested()
    signal moveDownRequested()
    signal cycleSizeRequested()
    signal removeRequested()

    implicitHeight: sizeMode === "compact" ? 50 : (sizeMode === "expanded" ? 72 : 60)
    radius: TitanTheme.radiusTile
    clip: true
    activeFocusOnTab: !disabled
    opacity: disabled ? 0.55 : 1.0

    scale: (!editMode && tileMa.pressed) ? 0.985 : 1.0
    Behavior on scale { NumberAnimation { duration: 100; easing.type: Easing.OutCubic } }

    // Active violet gradient vs inactive frosted dark glass
    color: active ? "transparent"
         : (tileMa.pressed && !editMode ? TitanTheme.bgCardPressed
         : (tileMa.containsMouse && !editMode ? TitanTheme.bgCardHover : TitanTheme.bgCard))

    border.width: activeFocus ? 1.5 : 1
    border.color: editMode ? TitanTheme.borderHover
                : (active ? TitanTheme.borderActive
                : (activeFocus || tileMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard))

    Behavior on border.color { ColorAnimation { duration: 140 } }

    // Luminous Indigo -> Electric Violet gradient when active
    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        visible: root.active
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0.0
                color: tileMa.containsMouse && !root.editMode
                       ? Qt.lighter(TitanTheme.gradControlStart, 1.08)
                       : TitanTheme.gradControlStart
            }
            GradientStop {
                position: 1.0
                color: tileMa.containsMouse && !root.editMode
                       ? Qt.lighter(TitanTheme.gradControlEnd, 1.08)
                       : TitanTheme.gradControlEnd
            }
        }
    }

    Keys.onReturnPressed: if (!editMode && !disabled) root.clicked()
    Keys.onSpacePressed:  if (!editMode && !disabled) root.clicked()

    MouseArea {
        id: tileMa
        anchors.fill: parent
        enabled: !root.disabled && !root.editMode
        hoverEnabled: true
        cursorShape: root.editMode ? Qt.OpenHandCursor : Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 11
        anchors.rightMargin: 6
        spacing: 8

        // Vector icon
        TitanIcon {
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            name: root.iconName
            size: 21
            color: root.active ? TitanTheme.onGradControl : TitanTheme.violetBright
        }

        // Control name + current state
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.DemiBold
                color: root.active ? TitanTheme.onGradControl : TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            Text {
                Layout.fillWidth: true
                text: root.busy ? "Updating..." : root.subtitle
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                color: root.active ? Qt.rgba(TitanTheme.onGradControl.r, TitanTheme.onGradControl.g, TitanTheme.onGradControl.b, 0.82) : TitanTheme.textMuted
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }
        }

        // Normal mode: right detail chevron
        Rectangle {
            visible: !root.editMode && root.hasSubpanel
            Layout.preferredWidth: 20
            Layout.preferredHeight: 32
            radius: 7
            color: chevMa.containsMouse ? Qt.rgba(1, 1, 1, 0.14) : "transparent"

            TitanIcon {
                anchors.centerIn: parent
                name: "chevron-right"
                size: 13
                color: root.active ? Qt.rgba(TitanTheme.onGradControl.r, TitanTheme.onGradControl.g, TitanTheme.onGradControl.b, 0.85) : TitanTheme.textMuted
            }

            MouseArea {
                id: chevMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: (mouse) => {
                    mouse.accepted = true
                    root.subpanelClicked()
                }
            }
        }

        // Edit mode controls: Move Up / Down + Size + Remove
        RowLayout {
            visible: root.editMode
            spacing: 3

            Rectangle {
                visible: root.canMoveUp
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                radius: 6
                color: upMa.containsMouse ? TitanTheme.accentFill : TitanTheme.bgInset
                TitanIcon { anchors.centerIn: parent; name: "chevron-up"; size: 11; color: TitanTheme.textPrimary }
                MouseArea { id: upMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.moveUpRequested() }
            }

            Rectangle {
                visible: root.canMoveDown
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                radius: 6
                color: dnMa.containsMouse ? TitanTheme.accentFill : TitanTheme.bgInset
                TitanIcon { anchors.centerIn: parent; name: "chevron-down"; size: 11; color: TitanTheme.textPrimary }
                MouseArea { id: dnMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.moveDownRequested() }
            }

            Rectangle {
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                radius: 6
                color: rmMa.containsMouse ? TitanTheme.dangerFill : TitanTheme.bgInset
                TitanIcon { anchors.centerIn: parent; name: "close"; size: 10; color: rmMa.containsMouse ? TitanTheme.danger : TitanTheme.textMuted }
                MouseArea { id: rmMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.removeRequested() }
            }
        }
    }
}

