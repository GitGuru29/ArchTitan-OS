import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Effects
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * SpotlightCard — ArchTitan Liquid Glass Command Surface.
 *
 * Reacts live to both:
 *  - ArchTitan Settings > Appearance > Glassmorphism (`AppearanceSettings.glassmorphism`)
 *  - Quick Settings > Liquid Glass opacity slider (`TitanTheme.glassOpacity`)
 *
 * When Liquid Glass is enabled, the card uses genuine frosted translucency with
 * refractive Fresnel edges so Hyprland's compositor blur shines through cleanly.
 * When disabled, it falls back to a crisp high-density Obsidian surface with drop shadow.
 */
Item {
    id: cardRoot
    width: 720

    readonly property int headerHeight: 56
    readonly property int footerHeight: 34
    readonly property int expandedBodyHeight: 410
    readonly property bool isExpanded: spotlight.expanded
    readonly property int cornerRadius: 20

    // Live Liquid Glass state driven by ArchTitan Settings + Quick Settings slider
    readonly property bool liquidGlass: (typeof AppearanceSettings !== "undefined" && AppearanceSettings && AppearanceSettings.glassmorphism !== undefined)
                                        ? AppearanceSettings.glassmorphism
                                        : true
    // Map TitanTheme.glassOpacity (0.05..1.0, default 0.35) into readable Liquid Glass alpha (0.34..0.88)
    readonly property real glassAlpha: liquidGlass
                                       ? Math.max(0.34, Math.min(0.88, TitanTheme.glassOpacity * 1.15))
                                       : 0.96

    readonly property color modeAccent: {
        if (spotlight.isClipboardMode) return TitanTheme.mauve;
        if (spotlight.hasCalcResult) return TitanTheme.teal;
        if (spotlight.isCommandMode) return TitanTheme.peach;
        if (spotlight.isFileMode) return TitanTheme.info;
        return TitanTheme.accent;
    }

    height: isExpanded ? (headerHeight + 1 + expandedBodyHeight + footerHeight) : headerHeight

    Behavior on height {
        NumberAnimation {
            duration: 180
            easing.type: TitanTheme.easingEmphasis
        }
    }

    property alias input: searchHeader
    signal closeRequested()

    // Keyboard-first pointer guard
    property bool pointerHoverActive: false
    property real lastPointerX: -1
    property real lastPointerY: -1

    function lockPointerHover() {
        pointerHoverActive = false;
    }

    Connections {
        target: spotlight
        function onQueryChanged() { cardRoot.lockPointerHover(); }
        function onResultsChanged() { cardRoot.lockPointerHover(); }
    }

    // ── Solid-Mode Elevation Shadow (disabled during Liquid Glass so Hyprland
    //    ignore_alpha blur never produces a foggy rectangular shadow halo) ───
    Rectangle {
        id: solidShadowHost
        anchors.fill: parent
        radius: cardRoot.cornerRadius
        visible: !cardRoot.liquidGlass
        color: TitanTheme.isDark
               ? TitanTheme.alphaColor(TitanTheme.crust, 0.96)
               : TitanTheme.alphaColor(TitanTheme.surface0, 0.98)

        layer.enabled: visible
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: TitanTheme.scrim
            shadowBlur: 1.0
            shadowVerticalOffset: 16
            shadowHorizontalOffset: 0
            autoPaddingEnabled: true
        }
    }

    // ── Main Liquid Glass / Obsidian Surface Container ───────────────────────
    Rectangle {
        id: surfaceCard
        anchors.fill: parent
        radius: cardRoot.cornerRadius
        clip: true
        color: "transparent"

        // 1. Base Frosted Glass Tint Gradient (genuinely translucent for Hyprland Kawase blur)
        Rectangle {
            anchors.fill: parent
            radius: surfaceCard.radius
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: TitanTheme.isDark
                           ? TitanTheme.alphaColor(TitanTheme.mantle, cardRoot.liquidGlass ? Math.max(0.30, cardRoot.glassAlpha * 0.88) : 0.95)
                           : TitanTheme.alphaColor(TitanTheme.surface0, cardRoot.liquidGlass ? Math.max(0.45, cardRoot.glassAlpha * 0.94) : 0.98)
                }
                GradientStop {
                    position: 1.0
                    color: TitanTheme.isDark
                           ? TitanTheme.alphaColor(TitanTheme.crust, cardRoot.liquidGlass ? Math.min(0.92, cardRoot.glassAlpha * 1.15) : 0.97)
                           : TitanTheme.alphaColor(TitanTheme.base, cardRoot.liquidGlass ? Math.min(0.94, cardRoot.glassAlpha * 1.08) : 0.98)
                }
            }
        }

        // 2. Smooth Liquid Glass Optical Top-Down Sheen (pure linear reflection, zero hard-cut shapes)
        Rectangle {
            anchors.fill: parent
            radius: surfaceCard.radius
            visible: cardRoot.liquidGlass
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.09 : 0.35)
                }
                GradientStop {
                    position: 0.22
                    color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.02 : 0.10)
                }
                GradientStop {
                    position: 1.0
                    color: "transparent"
                }
            }
        }

        // 3. Tactile Micro-Grain Texture (subtle frosted glass texture in Liquid Glass mode)
        Image {
            anchors.fill: parent
            anchors.margins: 8
            source: "qrc:/assets/noise.png"
            fillMode: Image.Tile
            opacity: cardRoot.liquidGlass ? 0.022 : 0.0
            visible: cardRoot.liquidGlass && status === Image.Ready
        }

        // 4. Outer Refractive Fresnel Rim
        Rectangle {
            anchors.fill: parent
            radius: surfaceCard.radius
            color: "transparent"
            border.width: 1
            border.color: cardRoot.liquidGlass
                          ? (TitanTheme.isDark
                             ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.22)
                             : TitanTheme.alphaColor(TitanTheme.textHigh, 0.65))
                          : (TitanTheme.isDark
                             ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                             : TitanTheme.borderStrong)
            z: 10
        }

        // 5. Inner Recessed Bevel Contour (gives real glass thickness)
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            radius: Math.max(4, surfaceCard.radius - 1)
            visible: cardRoot.liquidGlass
            color: "transparent"
            border.width: 1
            border.color: TitanTheme.isDark
                          ? TitanTheme.alphaColor(TitanTheme.crust, 0.42)
                          : TitanTheme.alphaColor(TitanTheme.border, 0.35)
            z: 9
        }

        // 6. Top Specular Glass Refraction Highlight
        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - surfaceCard.radius * 2
            height: 1
            z: 11
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.5; color: TitanTheme.alphaColor(TitanTheme.textHigh, cardRoot.liquidGlass ? (TitanTheme.isDark ? 0.36 : 0.80) : (TitanTheme.isDark ? 0.16 : 0.50)) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // ── 1. Top Search Header (56px) ──────────────────────────────────────
        SpotlightInput {
            id: searchHeader
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: cardRoot.headerHeight
            modeAccent: cardRoot.modeAccent

            onEscapePressed: cardRoot.closeRequested()
            onReturnPressed: spotlight.activateCurrent()
            onSecondaryReturnPressed: spotlight.secondaryActivateCurrent()
            onUpPressed: {
                cardRoot.lockPointerHover();
                spotlight.selectUp();
            }
            onDownPressed: {
                cardRoot.lockPointerHover();
                spotlight.selectDown();
            }
            onPageUpPressed: {
                cardRoot.lockPointerHover();
                spotlight.selectPageUp();
            }
            onPageDownPressed: {
                cardRoot.lockPointerHover();
                spotlight.selectPageDown();
            }
        }

        // ── 2. Clean 1px Glass Hairline Divider ──────────────────────────────
        Rectangle {
            id: topDivider
            anchors.top: searchHeader.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: TitanTheme.alphaColor(TitanTheme.textHigh, cardRoot.liquidGlass ? (TitanTheme.isDark ? 0.12 : 0.22) : (TitanTheme.isDark ? 0.08 : 0.12))
            visible: cardRoot.height > cardRoot.headerHeight + 4
        }

        // ── 3. Split Body: Left Results List + Right Quick Look Pane ─────────
        Item {
            id: splitBody
            anchors.top: topDivider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footerBar.top
            opacity: cardRoot.isExpanded ? 1.0 : 0.0
            visible: cardRoot.height > cardRoot.headerHeight + 12

            Behavior on opacity {
                NumberAnimation { duration: 130; easing.type: TitanTheme.easingStandard }
            }

            readonly property bool hasResults: spotlight.results && spotlight.results.length > 0

            // Left Results Column (54%)
            Item {
                id: leftPane
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                width: splitBody.hasResults ? Math.round(parent.width * 0.54) : parent.width

                HoverHandler {
                    onPointChanged: {
                        const dx = Math.abs(point.position.x - cardRoot.lastPointerX);
                        const dy = Math.abs(point.position.y - cardRoot.lastPointerY);
                        if (dx > 2 || dy > 2) {
                            cardRoot.lastPointerX = point.position.x;
                            cardRoot.lastPointerY = point.position.y;
                            cardRoot.pointerHoverActive = true;
                        }
                    }
                }

                ListView {
                    id: resultsList
                    anchors.fill: parent
                    anchors.topMargin: 6
                    anchors.bottomMargin: 6
                    clip: true
                    spacing: 2
                    boundsBehavior: Flickable.StopAtBounds
                    highlightMoveDuration: 80
                    model: spotlight.results || []
                    currentIndex: spotlight.selectedIndex
                    visible: splitBody.hasResults

                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                        width: 5
                        contentItem: Rectangle {
                            implicitWidth: 3
                            radius: 2
                            color: TitanTheme.alphaColor(TitanTheme.textMid, 0.35)
                        }
                        background: Item {}
                    }

                    Connections {
                        target: spotlight
                        function onSelectedIndexChanged() {
                            if (resultsList.count > 0 && spotlight.selectedIndex >= 0) {
                                resultsList.currentIndex = spotlight.selectedIndex;
                                resultsList.positionViewAtIndex(spotlight.selectedIndex, ListView.Contain);
                            }
                        }
                    }

                    delegate: SpotlightResultRow {
                        width: resultsList.width
                        rowIndex: index
                        modelItem: modelData
                        modeAccent: cardRoot.modeAccent
                        isSelected: index === spotlight.selectedIndex
                        allowHoverSelect: cardRoot.pointerHoverActive
                        onHovered: {
                            if (cardRoot.pointerHoverActive) {
                                spotlight.selectedIndex = index;
                            }
                        }
                        onActivated: spotlight.activate(index)
                    }
                }

                // Clean Empty State
                Column {
                    anchors.centerIn: parent
                    spacing: 8
                    visible: !splitBody.hasResults

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: spotlight.isClipboardMode ? "󰅍" : "󰍉"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 28
                        color: TitanTheme.textLow
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: spotlight.isClipboardMode ? "Clipboard is Empty" : "No Results Found"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: spotlight.isClipboardMode
                              ? "Copy anything to see it here"
                              : "Try an app, file (~/), math (255 to hex), or >cmd"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeCaption
                        color: TitanTheme.textLow
                    }
                }
            }

            // Vertical 1px Hairline Divider
            Rectangle {
                id: verticalDivider
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: leftPane.right
                width: 1
                color: TitanTheme.alphaColor(TitanTheme.textHigh, cardRoot.liquidGlass ? (TitanTheme.isDark ? 0.10 : 0.18) : (TitanTheme.isDark ? 0.07 : 0.10))
                visible: splitBody.hasResults
            }

            // Right Quick Look Preview Pane (46%)
            SpotlightPreviewPane {
                id: previewPane
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: verticalDivider.right
                anchors.right: parent.right
                modeAccent: cardRoot.modeAccent
                liquidGlass: cardRoot.liquidGlass
                glassAlpha: cardRoot.glassAlpha
                visible: splitBody.hasResults
            }
        }

        // ── 4. Bottom Footer Bar (34px) ──────────────────────────────────────
        SpotlightFooter {
            id: footerBar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: cardRoot.footerHeight
            modeAccent: cardRoot.modeAccent
            opacity: cardRoot.isExpanded ? 1.0 : 0.0
            visible: cardRoot.height > cardRoot.headerHeight + cardRoot.footerHeight

            Behavior on opacity {
                NumberAnimation { duration: 120; easing.type: TitanTheme.easingStandard }
            }
        }
    }
}
