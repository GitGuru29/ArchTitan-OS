import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanTile — Architectural Liquid Glass Connectivity / Mode Toggle Card.
 *
 * Active state uses ArchTitan's signature translucent accent tint + crisp 1px
 * glowing accent rim + accent icon badge (zero solid mobile bubbles).
 */
Rectangle {
    id: root

    property string icon: ""
    property string title: ""
    property string subtitle: ""
    property bool active: false
    property bool showChevron: false

    signal toggled()
    signal chevronClicked()

    implicitHeight: 62
    radius: TitanTheme.radiusCard
    clip: true
    activeFocusOnTab: true

    color: {
        if (active) {
            return tileMa.pressed ? TitanTheme.accentSubtle
                 : (tileMa.containsMouse ? TitanTheme.accentFillHover : TitanTheme.accentFill)
        }
        return tileMa.pressed ? TitanTheme.bgCardPressed
             : (tileMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
    }
    border.width: 1
    border.color: active ? TitanTheme.accentRim
                : (activeFocus || tileMa.containsMouse ? TitanTheme.borderHover : TitanTheme.borderCard)

    Behavior on color { ColorAnimation { duration: 150; easing.type: Easing.OutCubic } }
    Behavior on border.color { ColorAnimation { duration: 150; easing.type: Easing.OutCubic } }

    // Top specular glass highlight inside active tile
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        height: 1
        color: root.active
            ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.45)
            : Qt.rgba(1, 1, 1, TitanTheme.isDark ? 0.08 : 0.45)
    }

    Keys.onReturnPressed: root.toggled()
    Keys.onSpacePressed: root.toggled()

    MouseArea {
        id: tileMa
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled()
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 11
        anchors.rightMargin: root.showChevron ? 6 : 11
        spacing: 10

        // Crisp icon badge (subtle glass ring when inactive, glowing accent tint when active)
        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            radius: 10
            color: root.active
                ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.22)
                : TitanTheme.bgPill
            border.width: 1
            border.color: root.active
                ? Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.45)
                : Qt.rgba(1, 1, 1, TitanTheme.isDark ? 0.06 : 0.10)

            Behavior on color { ColorAnimation { duration: 150 } }

            Text {
                anchors.centerIn: parent
                text: root.icon
                font.family: TitanTheme.monoFamily
                font.pixelSize: 16
                color: root.active ? TitanTheme.accent : TitanTheme.textSecondary
                renderType: Text.NativeRendering
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            Text {
                Layout.fillWidth: true
                text: root.subtitle
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                font.weight: Font.Normal
                color: root.active
                    ? Qt.rgba(TitanTheme.textPrimary.r, TitanTheme.textPrimary.g, TitanTheme.textPrimary.b, 0.80)
                    : TitanTheme.textMuted
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }
        }

        // Optional inline sub-drawer chevron (e.g., Wi-Fi network picker)
        Rectangle {
            visible: root.showChevron
            Layout.preferredWidth: 26
            Layout.preferredHeight: 36
            radius: 8
            color: chevMa.containsMouse ? TitanTheme.bgCardHover : "transparent"

            Text {
                anchors.centerIn: parent
                text: "\uf054" // chevron-right
                font.family: TitanTheme.monoFamily
                font.pixelSize: 11
                color: chevMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary
                renderType: Text.NativeRendering
            }

            MouseArea {
                id: chevMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: (mouse) => {
                    mouse.accepted = true
                    root.chevronClicked()
                }
            }
        }
    }
}
