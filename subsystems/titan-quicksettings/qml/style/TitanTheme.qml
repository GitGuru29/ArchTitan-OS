pragma Singleton
import QtQuick
import ArchTitan.TitanUI as TDL

/**
 * TitanTheme — ArchTitan OS "Titan Control Deck" Liquid Glass Design Tokens.
 *
 * 100% native ArchTitan design language sourced directly from ArchTitan.TitanUI:
 * reacts live to wallpaper-adaptive accents, dark/light mode, and the system-wide
 * Liquid Glass transparency slider.
 */
QtObject {
    readonly property bool isDark:       TDL.TitanTheme.isDark
    readonly property real glassOpacity: TDL.TitanTheme.glassOpacity
    readonly property real glassFactor:  TDL.TitanTheme.glassFactor

    readonly property string fontFamily: TDL.TitanTheme.fontFamily
    readonly property string monoFamily: TDL.TitanTheme.monoFamily

    // ── Live Liquid Glass Surfaces ──────────────────────────────────────────
    // Scales smoothly across the full 10%–95% Liquid Glass range while staying
    // crisp and legible in both dark obsidian and frosted porcelain light modes.
    readonly property real deckAlpha: isDark
        ? Math.max(0.24, Math.min(0.92, 0.18 + glassOpacity * 0.78))
        : Math.max(0.58, Math.min(0.96, 0.54 + glassOpacity * 0.44))

    readonly property color bgDeck: isDark
        ? Qt.rgba(TDL.TitanTheme.crust.r, TDL.TitanTheme.crust.g, TDL.TitanTheme.crust.b, deckAlpha)
        : Qt.rgba(0.96, 0.97, 0.99, deckAlpha)

    readonly property color bgDeckTopSheen: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.06)
        : Qt.rgba(1.0, 1.0, 1.0, 0.45)

    readonly property color bgCard: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.055)
        : Qt.rgba(1.0, 1.0, 1.0, 0.62)

    readonly property color bgCardHover: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.095)
        : Qt.rgba(1.0, 1.0, 1.0, 0.80)

    readonly property color bgCardPressed: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.14)
        : Qt.rgba(0.90, 0.93, 0.97, 0.90)

    readonly property color bgPill: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.07)
        : Qt.rgba(0.0, 0.0, 0.0, 0.06)

    readonly property color bgTrack: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.12)
        : Qt.rgba(0.0, 0.0, 0.0, 0.12)

    // ── Specular Hairline Borders ───────────────────────────────────────────
    readonly property color borderDeck: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.16)
        : Qt.rgba(0.0, 0.0, 0.0, 0.12)

    readonly property color borderTopSpec: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.28)
        : Qt.rgba(1.0, 1.0, 1.0, 0.92)

    readonly property color borderCard: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.09)
        : Qt.rgba(0.0, 0.0, 0.0, 0.08)

    readonly property color borderHover: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.22)
        : Qt.rgba(0.0, 0.0, 0.0, 0.18)

    readonly property color divider: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.08)
        : Qt.rgba(0.0, 0.0, 0.0, 0.08)

    // ── Adaptive ArchTitan Accent & Semantic Palette ────────────────────────
    readonly property color accent:       TDL.TitanTheme.accent
    readonly property color accentFg:     TDL.TitanTheme.accentFg
    readonly property color accentFill:   Qt.rgba(accent.r, accent.g, accent.b, isDark ? 0.16 : 0.14)
    readonly property color accentFillHover: Qt.rgba(accent.r, accent.g, accent.b, isDark ? 0.24 : 0.22)
    readonly property color accentRim:    Qt.rgba(accent.r, accent.g, accent.b, isDark ? 0.62 : 0.55)
    readonly property color accentSubtle: Qt.rgba(accent.r, accent.g, accent.b, isDark ? 0.28 : 0.24)

    readonly property color success:      TDL.TitanTheme.success
    readonly property color successFill:  Qt.rgba(success.r, success.g, success.b, isDark ? 0.16 : 0.14)
    readonly property color successRim:   Qt.rgba(success.r, success.g, success.b, 0.45)

    readonly property color warning:      TDL.TitanTheme.warning
    readonly property color danger:       TDL.TitanTheme.danger
    readonly property color dangerFill:   Qt.rgba(danger.r, danger.g, danger.b, isDark ? 0.20 : 0.16)
    readonly property color dangerRim:    Qt.rgba(danger.r, danger.g, danger.b, 0.55)
    readonly property color teal:         TDL.TitanTheme.teal

    // ── Typography ──────────────────────────────────────────────────────────
    readonly property color textPrimary:   TDL.TitanTheme.textHigh
    readonly property color textSecondary: TDL.TitanTheme.textMid
    readonly property color textMuted:     TDL.TitanTheme.textLow

    readonly property int sizeTitle:   14
    readonly property int sizeHeading: 13
    readonly property int sizeBody:    12
    readonly property int sizeSmall:   11
    readonly property int sizeCaption: 10

    // ── Architectural Geometry ──────────────────────────────────────────────
    readonly property int radiusDeck:   18
    readonly property int radiusCard:   13
    readonly property int radiusTile:   12
    readonly property int radiusButton: 11
    readonly property int radiusPill:   99
    readonly property int deckPadding:  14
    readonly property int spacing:      10
}
