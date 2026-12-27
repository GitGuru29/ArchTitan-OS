import QtQuick
import QtQuick.Window
import QtCore
import ArchTitan.TitanUI

Window {
    id: hud
    title: "titan-workspace-hud"
    width: Screen.width
    height: Screen.height
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false

    Settings {
        id: preferences
        category: "WorkspaceHud"
        property bool guideDismissed: false
    }

    function openHud() {
        hyprland.setOverviewOpen(true)
        visible = true
        requestActivate()
        overview.item.resetSelection()
        overview.item.forceActiveFocus()
    }
    function closeHud() {
        visible = false
        hyprland.setOverviewOpen(false)
    }
    function toggleHud() {
        if (visible) closeHud()
        else openHud()
    }

    Rectangle {
        anchors.fill: parent
        color: TitanTheme.crust
        Image {
            anchors.fill: parent
            source: hud.visible ? hyprland.wallpaper : ""
            sourceSize: Qt.size(1440, 900)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
        }
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0; color: Qt.rgba(0, 0, 0, 0.54) }
                GradientStop { position: 0.36; color: Qt.rgba(0, 0, 0, 0.26) }
                GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.56) }
            }
        }
        MouseArea {
            anchors.fill: parent
            onClicked: hud.closeHud()
        }
    }

    Loader {
        id: overview
        anchors.fill: parent
        active: hud.visible
        focus: true
        sourceComponent: WorkspaceGrid {
            guideVisible: guide.visible
            onDismiss: hud.closeHud()
        }
    }

    Rectangle {
        id: guide
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Math.round(hud.height * 0.05)
        visible: !preferences.guideDismissed && hud.height >= 460 && hud.width >= width + 30
        width: hints.width + 38
        height: 56
        radius: 17
        color: TitanTheme.alphaColor(TitanTheme.mantle,
                  typeof AppearanceSettings !== "undefined" && !AppearanceSettings.glassmorphism ? 1 : 0.91)
        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.32)
        MouseArea { anchors.fill: parent }

        component Hint: Text {
            anchors.verticalCenter: parent.verticalCenter
            font.family: TitanTheme.fontFamily
            font.pixelSize: 15
            font.weight: TitanTheme.weightSemiBold
            color: TitanTheme.textHigh
        }
        component Key: Rectangle {
            required property string label
            anchors.verticalCenter: parent.verticalCenter
            width: keyText.width + 20
            height: 30
            radius: 8
            color: TitanTheme.surface1
            border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.25)
            Hint { id: keyText; anchors.horizontalCenter: parent.horizontalCenter; text: parent.label }
        }
        Row {
            id: hints
            anchors.centerIn: parent
            height: parent.height
            spacing: 12
            Hint {
                text: "󰌌"
                font.family: TitanTheme.monoFamily
                font.pixelSize: 25
                color: TitanTheme.accentLight
            }
            Hint { text: "Switch workspaces with" }
            Key { label: "Super" }
            Hint { text: "+" }
            Key { label: "Tab" }
            Item { width: 10; height: 1 }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 72
                height: 32
                radius: 10
                color: ok.containsMouse ? TitanTheme.accentHover : TitanTheme.accent
                Accessible.role: Accessible.Button
                Accessible.name: "Got it"
                Accessible.onPressAction: preferences.guideDismissed = true
                Hint { anchors.horizontalCenter: parent.horizontalCenter; text: "Got it"; color: TitanTheme.textOnAccent }
                MouseArea {
                    id: ok
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: preferences.guideDismissed = true
                }
            }
        }
    }
}
