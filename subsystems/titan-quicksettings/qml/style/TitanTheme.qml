pragma Singleton
import QtQuick
import ArchTitan.TitanUI as TDL

/**
 * TitanTheme — ArchTitan OS Control Center Design Tokens (TDL 3.0 Bridge).
 *
 * Pure alias over ArchTitan.TitanUI (ThemeBackend C++ precomputed tokens).
 * Zero hardcoded palette colours: stays byte-matched to ArchTitan Signature
 * (Obsidian-Indigo Liquid Glass + Electric Violet) while adapting live to
 * every theme, custom accent, light/dark mode, and glassOpacity setting.
 */
QtObject {
    readonly property bool isDark:       TDL.TitanTheme.isDark
    readonly property real glassOpacity: TDL.TitanTheme.glassOpacity

    readonly property string fontFamily: TDL.TitanTheme.fontFamily
    readonly property string monoFamily: TDL.TitanTheme.monoFamily

    // ── TDL 3.0 Liquid Glass Surfaces ───────────────────────────────────────
    readonly property real  panelAlpha:     TDL.TitanTheme.panelAlpha
    readonly property color bgPanel:        TDL.TitanTheme.bgPanel
    readonly property color bgPanelTopTint: TDL.TitanTheme.bgPanelTopTint
    readonly property color bgCard:         TDL.TitanTheme.bgCard
    readonly property color bgCardHover:    TDL.TitanTheme.bgCardHover
    readonly property color bgCardPressed:  TDL.TitanTheme.bgCardPressed
    readonly property color bgInset:        TDL.TitanTheme.bgInset
    readonly property color bgDock:         TDL.TitanTheme.bgDock
    readonly property color bgTrack:        TDL.TitanTheme.bgTrack

    // ── Adaptive Accent Illumination & Multi-Tone Gradients ─────────────────
    readonly property color violet:           TDL.TitanTheme.accent
    readonly property color violetBright:     TDL.TitanTheme.isDark ? TDL.TitanTheme.accentLight : TDL.TitanTheme.accent
    readonly property color violetDeep:       TDL.TitanTheme.accentPressed
    readonly property color indigo:           TDL.TitanTheme.darker(TDL.TitanTheme.accent, 1.18)
    readonly property color cyan:             TDL.TitanTheme.teal
    readonly property color pink:             TDL.TitanTheme.pink
    readonly property color accent:           TDL.TitanTheme.accent
    readonly property color accent2:          TDL.TitanTheme.accent2
    readonly property color accentLight:      TDL.TitanTheme.accentLight
    readonly property color accentFg:         TDL.TitanTheme.accentFg
    readonly property color accentFill:       TDL.TitanTheme.accentFill
    readonly property color accentGlow:       TDL.TitanTheme.accentGlow
    readonly property color gradControlStart: TDL.TitanTheme.gradControlStart
    readonly property color gradControlEnd:   TDL.TitanTheme.gradControlEnd
    readonly property color gradSliderStart:  TDL.TitanTheme.gradSliderStart
    readonly property color gradSliderEnd:    TDL.TitanTheme.gradSliderEnd
    readonly property color onGradControl:    TDL.TitanTheme.onGradControl

    // ── Luminous Translucent Borders ────────────────────────────────────────
    readonly property color borderPanel:   TDL.TitanTheme.borderPanel
    readonly property color borderTopSpec: TDL.TitanTheme.borderTopSpec
    readonly property color borderCard:    TDL.TitanTheme.borderCard
    readonly property color borderHover:   TDL.TitanTheme.borderHover
    readonly property color borderActive:  TDL.TitanTheme.borderActive
    readonly property color divider:       TDL.TitanTheme.divider

    // ── Semantic Status ─────────────────────────────────────────────────────
    readonly property color online:     TDL.TitanTheme.success
    readonly property color success:    TDL.TitanTheme.success
    readonly property color warning:    TDL.TitanTheme.warning
    readonly property color danger:     TDL.TitanTheme.danger
    readonly property color dangerFill: TDL.TitanTheme.dangerFill
    readonly property color dangerRim:  TDL.TitanTheme.dangerRim
    readonly property color gold:       TDL.TitanTheme.warning

    // ── High-Contrast Typography ────────────────────────────────────────────
    readonly property color textPrimary:   TDL.TitanTheme.textHigh
    readonly property color textSecondary: TDL.TitanTheme.textMid
    readonly property color textMuted:     TDL.TitanTheme.textLow

    readonly property int sizeDisplay: 16
    readonly property int sizeTitle:   14
    readonly property int sizeHeading: 13
    readonly property int sizeBody:    12
    readonly property int sizeSmall:   11
    readonly property int sizeCaption: 8

    // ── Consistent Architectural Radii ──────────────────────────────────────
    readonly property int radiusPanel: TDL.TitanTheme.radiusPanel
    readonly property int radiusCard:  TDL.TitanTheme.radiusBento
    readonly property int radiusTile:  TDL.TitanTheme.radiusTile
    readonly property int radiusSmall: 10
    readonly property int radiusPill:  99
}
