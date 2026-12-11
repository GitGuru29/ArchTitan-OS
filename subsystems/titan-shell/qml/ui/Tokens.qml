pragma Singleton
import QtQuick
import ArchTitan.TitanUI

// Unified Titan UI tokens (foundation). Use these for new/refactored surfaces.
// Existing panels may still use legacy TitanTheme names; migrate gradually.
QtObject {
    // Spacing (8pt rhythm)
    readonly property int sp2: 2
    readonly property int sp4: 4
    readonly property int sp8: 8
    readonly property int sp12: 12
    readonly property int sp16: 16
    readonly property int sp20: 20
    readonly property int sp24: 24
    readonly property int sp32: 32

    // Radius scale
    readonly property int radiusSm: 8
    readonly property int radiusMd: 12
    readonly property int radiusLg: 16
    readonly property int radiusXl: 20

    // Motion
    readonly property int animFast: 120
    readonly property int animMed: 160
    readonly property int animSlow: 220

    // Typography
    readonly property string fontUi: "Inter, Noto Sans, sans-serif"
    readonly property string fontMono: "JetBrainsMono Nerd Font, monospace"
    readonly property string fontIcon: "Symbols Nerd Font"

    // Semantic colors (map to existing TitanTheme)
    readonly property color surface: TitanTheme.bg0
    readonly property color surfaceAlt: TitanTheme.bg2
    readonly property color surfaceCard: Qt.rgba(TitanTheme.textHigh.r, TitanTheme.textHigh.g, TitanTheme.textHigh.b, 0.05)
    readonly property color surfaceHover: Qt.rgba(TitanTheme.textHigh.r, TitanTheme.textHigh.g, TitanTheme.textHigh.b, 0.09)
    readonly property color textHigh: TitanTheme.textHigh
    readonly property color textMid: TitanTheme.textMid
    readonly property color textLow: TitanTheme.textLow
    readonly property color accent: TitanTheme.accent
    readonly property color border: Qt.rgba(1, 1, 1, 0.08)
    readonly property color borderStrong: Qt.rgba(TitanTheme.accent.r, TitanTheme.accent.g, TitanTheme.accent.b, 0.28)
    readonly property color danger: TitanTheme.danger

    function alpha(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
}
