import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "../style"

/**
 * TitanQuickActions — 6 Crisp Desktop Quick-Action Buttons in a Single Strip.
 *
 * Screenshot, Screen Record (red pulse while active), Caffeine, Game Mode,
 * Dark/Light Mode, and Airplane Mode.
 */
RowLayout {
    id: root

    signal closePanelRequested()

    Layout.fillWidth: true
    spacing: 8

    readonly property bool recActive:  (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.screenRecordingActive : false
    readonly property bool cafActive:  (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.caffeineActive : false
    readonly property bool gameActive: (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.gameModeActive : false
    readonly property bool darkActive: (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.themeDark : true
    readonly property bool airActive:  (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.airplaneMode : false

    component ActionKey: Rectangle {
        id: btn
        property string glyph: ""
        property string tip: ""
        property bool active: false
        property bool danger: false
        signal triggered()

        Layout.fillWidth: true
        Layout.preferredHeight: 44
        radius: TitanTheme.radiusButton
        activeFocusOnTab: true

        color: {
            if (danger) return ma.containsMouse ? TitanTheme.dangerFill : TitanTheme.dangerFill
            if (active) return ma.containsMouse ? TitanTheme.accentFillHover : TitanTheme.accentFill
            return ma.pressed ? TitanTheme.bgCardPressed
                 : (ma.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgCard)
        }
        border.width: 1
        border.color: {
            if (danger) return TitanTheme.dangerRim
            if (active) return TitanTheme.accentRim
            return (activeFocus || ma.containsMouse) ? TitanTheme.borderHover : TitanTheme.borderCard
        }

        Behavior on color { ColorAnimation { duration: 140 } }
        Behavior on border.color { ColorAnimation { duration: 140 } }

        Keys.onReturnPressed: btn.triggered()
        Keys.onSpacePressed: btn.triggered()

        Text {
            anchors.centerIn: parent
            text: btn.glyph
            font.family: TitanTheme.monoFamily
            font.pixelSize: 17
            color: btn.danger ? TitanTheme.danger
                 : (btn.active ? TitanTheme.accent
                 : (ma.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary))
            renderType: Text.NativeRendering
            Behavior on color { ColorAnimation { duration: 140 } }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: btn.triggered()
        }

        ToolTip.visible: ma.containsMouse && btn.tip.length > 0
        ToolTip.delay: 350
        ToolTip.text: btn.tip
    }

    // 1. Screenshot
    ActionKey {
        glyph: "\udb80\udd00" // camera/snip
        tip: "Screenshot"
        onTriggered: {
            root.closePanelRequested()
            if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.takeScreenshot()
        }
    }

    // 2. Screen Record
    ActionKey {
        glyph: "\udb81\udc4a" // record-rec
        tip: root.recActive ? "Stop Recording" : "Screen Record"
        danger: root.recActive
        onTriggered: {
            if (!root.recActive) root.closePanelRequested()
            if (typeof systemCtrl !== "undefined" && systemCtrl) systemCtrl.toggleScreenRecording()
        }
    }

    // 3. Caffeine
    ActionKey {
        glyph: "\uf0f4" // coffee
        tip: root.cafActive ? "Caffeine: On" : "Caffeine: Off"
        active: root.cafActive
        onTriggered: {
            if (typeof systemCtrl !== "undefined" && systemCtrl)
                systemCtrl.caffeineActive = !systemCtrl.caffeineActive
        }
    }

    // 4. Game Mode
    ActionKey {
        glyph: "\udb80\udeb4" // controller
        tip: root.gameActive ? "Game Mode: On" : "Game Mode: Off"
        active: root.gameActive
        onTriggered: {
            if (typeof systemCtrl !== "undefined" && systemCtrl)
                systemCtrl.gameModeActive = !systemCtrl.gameModeActive
        }
    }

    // 5. Dark / Light Theme
    ActionKey {
        glyph: root.darkActive ? "\uf186" : "\uf185" // moon / sun
        tip: root.darkActive ? "Dark Mode (click for Light)" : "Light Mode (click for Dark)"
        active: root.darkActive
        onTriggered: {
            if (typeof systemCtrl !== "undefined" && systemCtrl)
                systemCtrl.themeDark = !systemCtrl.themeDark
        }
    }

    // 6. Airplane Mode
    ActionKey {
        glyph: "\uf072" // plane
        tip: root.airActive ? "Airplane Mode: On" : "Airplane Mode: Off"
        active: root.airActive
        onTriggered: {
            if (typeof systemCtrl !== "undefined" && systemCtrl)
                systemCtrl.toggleAirplaneMode()
        }
    }
}
