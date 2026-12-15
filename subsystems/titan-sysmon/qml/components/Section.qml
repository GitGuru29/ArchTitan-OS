import QtQuick
import QtQuick.Layouts
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * Section — Translucent smoked-glass bento card with clean header & top hairline.
 * Automatically adapts opacity to ArchTitan Liquid Glass mode.
 */
Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property string glyph: ""
    property color  accentColor: TitanTheme.accent
    property bool   liquidGlass: true
    property real   glassAlpha: 0.45
    property bool   clickable: false
    signal clicked()

    default property alias content: body.data

    color: root.liquidGlass
           ? TitanTheme.bgCard
           : (TitanTheme.isDark
              ? TitanTheme.alphaColor(TitanTheme.surface0, 0.72)
              : TitanTheme.alphaColor(TitanTheme.base, 0.92))

    radius: Tokens.radiusLg
    border.width: 1
    border.color: (root.clickable && sectionMa.containsMouse) ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    implicitWidth: 0
    implicitHeight: layout.implicitHeight + (Tokens.sp12 * 2)
    Layout.fillWidth: true
    Layout.minimumWidth: 0

    // Subtle inner top sheen hairline
    Rectangle {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 28
        height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 0.5; color: TitanTheme.alphaColor(TitanTheme.borderTopSpec, root.liquidGlass ? 0.55 : 0.25) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    MouseArea {
        id: sectionMa
        anchors.fill: parent
        enabled: root.clickable
        visible: root.clickable
        hoverEnabled: root.clickable
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    ColumnLayout {
        id: layout
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: Tokens.sp12
        }
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.maximumWidth: layout.width
            visible: root.title !== ""
            spacing: 8

            TitanIcon {
                visible: root.glyph !== ""
                glyph: root.glyph
                size: 14
                color: root.accentColor
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                text: root.title
                color: TitanTheme.textHigh
                font.family: TitanTheme.fontFamily
                font.pixelSize: 13
                font.weight: TitanTheme.weightSemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                visible: root.subtitle !== ""
                text: root.subtitle
                color: TitanTheme.textMid
                font.family: TitanTheme.monoFamily
                font.pixelSize: 11
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignRight
                Layout.minimumWidth: 0
                Layout.maximumWidth: Math.max(80, layout.width * 0.50)
                Layout.alignment: Qt.AlignVCenter
            }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.maximumWidth: layout.width
            spacing: 10
        }
    }
}
