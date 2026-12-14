import QtQuick
import ArchTitan.TitanUI

/* TitanGalleryBody — the component showcase content, without a Window.
 * Reused by TitanGallery (interactive) and the offscreen screenshot harness. */
Item {
    id: root

    Rectangle { anchors.fill: parent; color: TitanTheme.bgPanel }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: col.implicitHeight + TitanTheme.space6 * 2
        clip: true

        Column {
            id: col
            width: parent.width - TitanTheme.space6 * 2
            x: TitanTheme.space6
            y: TitanTheme.space6
            spacing: TitanTheme.space4

            Text {
                text: "TITAN DESIGN LANGUAGE"
                color: TitanTheme.textHigh
                font.family: TitanTheme.monoFamily
                font.pixelSize: TitanTheme.sizeDisplay
                font.bold: true
            }
            Row {
                spacing: TitanTheme.space2
                TitanBadge { text: "TDL 3.0 Spatial Glass"; tone: "info" }
                TitanBadge { text: TitanTheme.isDark ? "Spatial Obsidian" : "Spatial Daylight Frost"; tone: "success" }
                TitanBadge { text: ThemeBackend.name; tone: "neutral" }
            }

            TitanCard {
                width: parent.width
                title: "Vivid Category Iconography"
                subtitle: "TitanIconBadge — Color-coded 2-stop gradient squircle badges"
                Row {
                    spacing: TitanTheme.space4
                    Repeater {
                        model: [
                            { cat: "appearance", glyph: "\uF53F", label: "Appearance" },
                            { cat: "display",    glyph: "\uF108", label: "Display" },
                            { cat: "network",    glyph: "\uF1EB", label: "Network" },
                            { cat: "audio",      glyph: "\uF028", label: "Audio" },
                            { cat: "power",      glyph: "\uF0E7", label: "Power" },
                            { cat: "security",   glyph: "\uF132", label: "Security" },
                            { cat: "system",     glyph: "\uF085", label: "System" },
                            { cat: "about",      glyph: "\uF05A", label: "About" }
                        ]
                        delegate: Column {
                            spacing: 6
                            TitanIconBadge {
                                anchors.horizontalCenter: parent.horizontalCenter
                                size: 34
                                category: modelData.cat
                                glyph: modelData.glyph
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.label
                                color: TitanTheme.textMid
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: TitanTheme.sizeCaption
                            }
                        }
                    }
                }
            }

            TitanCard {
                width: parent.width
                title: "Desktop & Search"
                subtitle: "TitanSearchField · TitanSegmentedControl · TitanReticle · TitanToast"
                Column {
                    spacing: TitanTheme.space3
                    Row {
                        spacing: TitanTheme.space4
                        TitanSearchField {
                            width: 280
                            placeholderText: "Search apps or files..."
                        }
                        TitanSegmentedControl {
                            model: ["All", "System", "Media", "Tools"]
                            currentIndex: 0
                        }
                    }
                    Row {
                        spacing: TitanTheme.space4
                        Rectangle {
                            width: 220
                            height: 64
                            radius: TitanTheme.radiusCard
                            color: TitanTheme.bg2
                            border.width: 1
                            border.color: TitanTheme.borderSubtle

                            TitanReticle {
                                color: TitanTheme.accent
                                bracketLength: 12
                                bracketThickness: 2
                                pulsing: true
                            }

                            Text {
                                anchors.centerIn: parent
                                text: "HUD Reticle Target"
                                font.family: TitanTheme.monoFamily
                                font.pixelSize: TitanTheme.sizeCaption
                                color: TitanTheme.accent
                            }
                        }

                        TitanToast {
                            text: "System updated successfully"
                            tone: "success"
                            opened: true
                        }
                    }
                }
            }

            TitanCard {
                width: parent.width
                title: "Buttons & badges"
                subtitle: "TitanButton · TitanBadge"
                Row {
                    spacing: TitanTheme.space3
                    TitanButton { text: "Primary"; glyph: "" }
                    TitanButton { text: "Secondary"; variant: "secondary" }
                    TitanButton { text: "Ghost"; variant: "ghost" }
                    TitanButton { text: "Danger"; variant: "danger" }
                }
            }

            TitanCard {
                width: parent.width
                title: "Controls"
                subtitle: "TitanSwitch · TitanSlider · TitanProgress"
                Column {
                    spacing: TitanTheme.space3
                    Row {
                        spacing: TitanTheme.space3
                        TitanSwitch { checked: true }
                        TitanSwitch { checked: false }
                    }
                    TitanSlider { width: 320; value: 0.62 }
                    TitanProgress { width: 320; value: 0.4 }
                }
            }

            TitanCard {
                width: parent.width
                title: "Tiles & pills"
                subtitle: "TitanToggleTile · TitanPill"
                Row {
                    spacing: TitanTheme.space3
                    TitanToggleTile { glyph: "\uF1EB"; label: "Wi-Fi"; checked: true }
                    TitanToggleTile { glyph: "\uF293"; label: "Bluetooth"; checked: false }
                    TitanToggleTile { glyph: "\uF028"; label: "Audio"; checked: true }
                    Column {
                        spacing: TitanTheme.space2
                        TitanPill { active: true; Text { text: "Active"; color: TitanTheme.accent; font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeBody } }
                        TitanPill { Text { text: "Idle"; color: TitanTheme.textMid; font.family: TitanTheme.fontFamily; font.pixelSize: TitanTheme.sizeBody } }
                    }
                }
            }

            TitanGlassPanel {
                width: parent.width
                implicitHeight: 56
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: TitanTheme.space3
                    TitanSidebarItem { width: 180; glyph: "\uF53F"; badgeCategory: "appearance"; label: "Appearance"; active: true }
                    TitanSidebarItem { width: 180; glyph: "\uF108"; badgeCategory: "display"; label: "Display"; active: false }
                    TitanSidebarItem { width: 180; glyph: "\uF1EB"; badgeCategory: "network"; label: "Network"; active: false }
                }
            }

            TitanCard {
                width: parent.width
                title: "States & feedback"
                subtitle: "TitanSpinner · TitanSkeleton · TitanEmptyState · TitanErrorState"
                Row {
                    spacing: TitanTheme.space4
                    Column {
                        spacing: TitanTheme.space2
                        TitanSpinner { size: 28 }
                        TitanSkeleton { width: 160; height: 14 }
                        TitanSkeleton { width: 110; height: 14 }
                    }
                    TitanEmptyState {
                        width: 240
                        title: "No notifications"
                        description: "You're all caught up."
                    }
                    TitanErrorState {
                        width: 240
                        description: "Check your connection and retry."
                    }
                }
            }
        }
    }
}
