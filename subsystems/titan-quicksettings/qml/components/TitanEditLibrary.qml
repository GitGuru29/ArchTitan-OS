import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanEditLibrary — Section 3 Edit Controls Toolbar & Add-Widget Library.
 *
 * Provides visible edit-mode indicator, Add Controls drawer for hidden widgets,
 * Reduced Motion accessibility toggle, and Save / Cancel / Reset (with confirmation).
 */
Rectangle {
    id: root

    property bool showAddDrawer: false
    property bool confirmReset: false

    readonly property var hiddenKeys:   (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.hiddenWidgets : []
    readonly property var catalog:      (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.widgetCatalog : []
    readonly property bool reducedMot:  (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.reducedMotion : false

    Layout.fillWidth: true
    implicitHeight: editCol.implicitHeight + 16
    radius: TitanTheme.radiusCard
    color: TitanTheme.accentFill
    border.width: 1
    border.color: TitanTheme.borderActive

    function labelForKey(key) {
        for (let i = 0; i < catalog.length; ++i) {
            if (catalog[i].key === key) return catalog[i].name + " · " + catalog[i].category
        }
        return key
    }

    ColumnLayout {
        id: editCol
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: 8
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TitanIcon { name: "grid"; size: 15; color: TitanTheme.violetBright }

            Text {
                Layout.fillWidth: true
                text: root.confirmReset
                    ? "Reset Control Center layout to defaults?"
                    : "Edit Controls — reorder, remove, or add widgets (normal toggles paused)"
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                font.weight: Font.Medium
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            // Add Controls toggle (shows badge if hidden widgets exist)
            Rectangle {
                visible: !root.confirmReset
                Layout.preferredHeight: 26
                Layout.preferredWidth: addRow.implicitWidth + 16
                radius: 8
                color: root.showAddDrawer ? TitanTheme.violet : TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderHover

                RowLayout {
                    id: addRow
                    anchors.centerIn: parent
                    spacing: 4
                    TitanIcon { name: "plus"; size: 11; color: TitanTheme.accentFg }
                    Text {
                        text: "Add" + (root.hiddenKeys.length > 0 ? (" (" + root.hiddenKeys.length + ")") : "")
                        font.family: TitanTheme.fontFamily; font.pixelSize: 11; font.weight: Font.Medium; color: TitanTheme.accentFg
                        renderType: Text.NativeRendering
                    }
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.showAddDrawer = !root.showAddDrawer }
            }

            // Reset button (with confirmation)
            Rectangle {
                Layout.preferredHeight: 26
                Layout.preferredWidth: root.confirmReset ? 96 : 56
                radius: 8
                color: root.confirmReset ? TitanTheme.danger : TitanTheme.bgInset
                border.width: 1
                border.color: root.confirmReset ? TitanTheme.dangerRim : TitanTheme.borderCard

                Text {
                    anchors.centerIn: parent
                    text: root.confirmReset ? "Confirm Reset" : "Reset"
                    font.family: TitanTheme.fontFamily; font.pixelSize: 11; font.weight: Font.Medium
                    color: root.confirmReset ? "#FFFFFF" : TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }
                MouseArea {
                    anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (!root.confirmReset) {
                            root.confirmReset = true
                        } else {
                            root.confirmReset = false
                            if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.resetDefaults()
                        }
                    }
                }
            }

            // Cancel button
            Rectangle {
                Layout.preferredHeight: 26
                Layout.preferredWidth: 58
                radius: 8
                color: TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                Text { anchors.centerIn: parent; text: "Cancel"; font.family: TitanTheme.fontFamily; font.pixelSize: 11; color: TitanTheme.textSecondary; renderType: Text.NativeRendering }
                MouseArea {
                    anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.confirmReset = false
                        root.showAddDrawer = false
                        if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.cancelEdit()
                    }
                }
            }

            // Save button
            Rectangle {
                visible: !root.confirmReset
                Layout.preferredHeight: 26
                Layout.preferredWidth: 58
                radius: 8
                color: TitanTheme.violet

                Text { anchors.centerIn: parent; text: "Save"; font.family: TitanTheme.fontFamily; font.pixelSize: 11; font.weight: Font.DemiBold; color: TitanTheme.accentFg; renderType: Text.NativeRendering }
                MouseArea {
                    anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.showAddDrawer = false
                        if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.saveEdit()
                    }
                }
            }
        }

        // Expandable Add Controls Library + Reduced Motion toggle
        Flow {
            visible: root.showAddDrawer && !root.confirmReset
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: root.hiddenKeys
                Rectangle {
                    width: wLbl.implicitWidth + 24
                    height: 26
                    radius: TitanTheme.radiusPill
                    color: TitanTheme.bgInset
                    border.width: 1
                    border.color: TitanTheme.borderHover

                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 5
                        TitanIcon { name: "plus"; size: 11; color: TitanTheme.violetBright }
                        Text { id: wLbl; text: root.labelForKey(modelData); font.pixelSize: 11; color: TitanTheme.textPrimary; renderType: Text.NativeRendering }
                    }

                    MouseArea {
                        anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                        onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.addWidget(modelData)
                    }
                }
            }

            // Reduced Motion accessibility chip
            Rectangle {
                width: rmLbl.implicitWidth + 20
                height: 26
                radius: TitanTheme.radiusPill
                color: root.reducedMot ? TitanTheme.violet : TitanTheme.bgInset
                border.width: 1
                border.color: TitanTheme.borderCard

                Text {
                    id: rmLbl
                    anchors.centerIn: parent
                    text: root.reducedMot ? "Reduced Motion: On" : "Reduced Motion: Off"
                    font.pixelSize: 11
                    color: root.reducedMot ? TitanTheme.accentFg : TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.setReducedMotion(!root.reducedMot)
                }
            }

            Text {
                visible: root.hiddenKeys.length === 0
                text: "All widgets are currently visible on the panel."
                font.pixelSize: 11
                color: TitanTheme.textSecondary
                verticalAlignment: Text.AlignVCenter
                height: 26
                renderType: Text.NativeRendering
            }
        }
    }
}

