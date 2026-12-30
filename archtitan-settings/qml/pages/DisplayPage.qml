import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import ArchTitan.TitanUI
import ArchTitanSettings

ScrollView {
    id: root
    contentWidth: -1
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    Component.onCompleted: {
        if (contentItem) {
            contentItem.boundsBehavior = Flickable.StopAtBounds
            contentItem.pixelAligned = true
            contentItem.flickDeceleration = 3200
            contentItem.maximumFlickVelocity = 2600
        }
    }

    property color textHigh: TitanTheme.textHigh
    property color textMid:  TitanTheme.textMid
    property color textLow:  TitanTheme.textLow
    property color accent:   TitanTheme.accent

    ColumnLayout {
        width: root.availableWidth
        spacing: 0

        Item { height: 20 }

        // ── Page Header ──────────────────────────────────────────
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24
            spacing: 4

            Text {
                text: "Display"
                font { pixelSize: 22; family: "Inter" }
                font.weight: Font.Bold
                color: root.textHigh
            }
        }

        Item { height: 24 }

        // ── Brightness Card ──────────────────────────────────────
        SettingsCard {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "BRIGHTNESS"
                        font { pixelSize: 10; family: "Inter" }
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.2
                        color: root.textLow
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: Math.round(DisplayManager.brightness) + "%"
                        font { pixelSize: 13; family: "Inter" }
                        font.weight: Font.DemiBold
                        color: root.accent
                    }
                }

                TitanSlider {
                    Layout.fillWidth: true
                    from: 0; to: 100; stepSize: 1
                    value: DisplayManager.brightness
                    onMoved: DisplayManager.brightness = value
                    fillColor: root.accent
                }
            }
        }

        Item { height: 16 }

        // ── Night Light Card ─────────────────────────────────────
        SettingsCard {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24

            RowLayout {
                Layout.fillWidth: true
                ColumnLayout {
                    spacing: 3
                    Text {
                        text: "Night light"
                        font { pixelSize: 13; family: "Inter" }
                        font.weight: Font.Medium
                        color: root.textHigh
                    }
                    Text {
                        text: "Reduces blue light via hyprsunset"
                        font { pixelSize: 12; family: "Inter" }
                        color: root.textLow
                    }
                }
                Item { Layout.fillWidth: true }
                TitanSwitch {
                    onColor: root.accent
                    checked: DisplayManager.nightLightEnabled
                    onCheckedChanged: DisplayManager.nightLightEnabled = checked
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: globalBorder1; Layout.topMargin: 8; Layout.bottomMargin: 8 }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    ColumnLayout {
                        spacing: 3
                        Text {
                            text: "Color temperature"
                            font { pixelSize: 13; family: "Inter" }
                            font.weight: Font.Medium
                            color: root.textHigh
                            opacity: DisplayManager.nightLightEnabled ? 1.0 : 0.4
                        }
                        Text {
                            text: "Active once night light is on"
                            font { pixelSize: 12; family: "Inter" }
                            color: root.textLow
                            opacity: DisplayManager.nightLightEnabled ? 1.0 : 0.4
                        }
                    }
                    Item { Layout.fillWidth: true }

                    RowLayout {
                        spacing: 8
                        opacity: DisplayManager.nightLightEnabled ? 1.0 : 0.4

                        Rectangle {
                            width: 14; height: 14; radius: 7
                            color: Qt.hsla(0.08, 0.7, 0.5, 1.0)
                        }

                        Text {
                            text: DisplayManager.nightLightTemp + "K"
                            font { pixelSize: 13; family: "Inter" }
                            font.weight: Font.DemiBold
                            color: root.textHigh
                        }
                    }
                }

                TitanSlider {
                    Layout.fillWidth: true
                    from: 1000; to: 6500; stepSize: 100
                    value: DisplayManager.nightLightTemp
                    onMoved: DisplayManager.nightLightTemp = value
                    enabled: DisplayManager.nightLightEnabled
                    opacity: DisplayManager.nightLightEnabled ? 1.0 : 0.4
                    fillColor: Qt.hsla(0.08, 0.7, 0.5, 1.0)
                }
            }
        }

        Item { height: 16 }

        // ── Display Info Card ────────────────────────────────────
        SettingsCard {
            Layout.fillWidth: true
            Layout.leftMargin: 24; Layout.rightMargin: 24

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 14

                Text {
                    text: "DISPLAY INFO"
                    font { pixelSize: 10; family: "Inter" }
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.2
                    color: root.textLow
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Repeater {
                        model: [
                            { label: "MONITOR",      value: DisplayManager.monitorName !== "" ? DisplayManager.monitorName : "Primary" },
                            { label: "RESOLUTION",   value: DisplayManager.resolution                     },
                            { label: "REFRESH RATE", value: DisplayManager.refreshRate.toFixed(1) + " Hz" }
                        ]
                        delegate: Rectangle {
                            Layout.fillWidth: true; height: 72; radius: 10
                            color: globalBg3; border.width: 1; border.color: globalBorder1

                            ColumnLayout {
                                anchors { fill: parent; margins: 14 }
                                spacing: 4

                                Text {
                                    text: modelData.label
                                    font { pixelSize: 9; family: "Inter" }
                                    font.weight: Font.DemiBold
                                    font.letterSpacing: 1.2
                                    color: root.textLow
                                }

                                Text {
                                    text: modelData.value
                                    font { pixelSize: 20; family: "Inter" }
                                    font.weight: Font.Bold
                                    color: root.textHigh
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: globalBorder1 }

                RowLayout {
                    Layout.fillWidth: true
                    ColumnLayout {
                        spacing: 3
                        Text {
                            text: "Display scale"
                            font { pixelSize: 13; family: "Inter" }
                            font.weight: Font.Medium
                            color: root.textHigh
                        }
                        Text {
                            text: "Hyprland monitor scale factor (applies with 15s revert safeguard)"
                            font { pixelSize: 12; family: "Inter" }
                            color: root.textLow
                        }
                    }
                    Item { Layout.fillWidth: true }

                    RowLayout {
                        spacing: 12
                        TitanSlider {
                            Layout.preferredWidth: 160; from: 0.5; to: 3.0; stepSize: 0.25
                            value: DisplayManager.pendingScale
                            enabled: !DisplayManager.confirmPending
                            onMoved: DisplayManager.pendingScale = value
                            fillColor: root.accent
                        }
                        Text {
                            text: DisplayManager.pendingScale.toFixed(2) + "×"
                            font { pixelSize: 13; family: "Inter" }
                            font.weight: Font.DemiBold
                            color: root.accent
                        }
                        TitanButton {
                            text: "Apply scale"
                            variant: "secondary"
                            enabled: !DisplayManager.confirmPending
                                     && Math.abs(DisplayManager.pendingScale - DisplayManager.scaleFactor) > 0.01
                            onClicked: DisplayManager.applyPendingScale()
                        }
                    }
                }

                Rectangle {
                    visible: DisplayManager.confirmPending
                    Layout.fillWidth: true
                    implicitHeight: confirmRow.implicitHeight + 20
                    radius: 10
                    color: TitanTheme.bgTrack
                    border.width: 1
                    border.color: TitanTheme.warning

                    RowLayout {
                        id: confirmRow
                        anchors { fill: parent; margins: 10 }
                        spacing: 12

                        Text {
                            text: "Keep scale " + DisplayManager.scaleFactor.toFixed(2) + "× on "
                                  + (DisplayManager.monitorName !== "" ? DisplayManager.monitorName : "display")
                                  + "? Reverting in " + DisplayManager.revertSecondsLeft + "s"
                            font { pixelSize: 12; family: "Inter"; weight: Font.Medium }
                            color: root.textHigh
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        TitanButton {
                            text: "Revert"
                            variant: "secondary"
                            onClicked: DisplayManager.revertScaleChange()
                        }

                        TitanButton {
                            text: "Keep Changes"
                            variant: "primary"
                            onClicked: DisplayManager.confirmScaleChange()
                        }
                    }
                }
            }
        }

        Item { height: 28 }
    }
}
