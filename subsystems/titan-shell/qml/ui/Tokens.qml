pragma Singleton
import QtQuick
import ArchTitan.TitanUI as TDL
import "qrc:/quicksettings/qml/style" as QS

// Unified Titan UI token facade (cross-panel vocabulary).
// Source of truth: QuickSettings TitanTheme (QS). TDL used only for motion/telemetry helpers.
QtObject {
    // ── Mode / glass ────────────────────────────────────────────────────────
    readonly property bool isDark: QS.TitanTheme.isDark
    readonly property real glassOpacity: QS.TitanTheme.glassOpacity
    readonly property real panelAlpha: QS.TitanTheme.panelAlpha

    // ── Spacing (8pt rhythm) ────────────────────────────────────────────────
import ArchTitan.TitanUI

// Unified Titan UI token facade (cross-panel vocabulary).
// Source of truth: QuickSettings TitanTheme (QS). TDL used only for motion/telemetry helpers.
QtObject {
    // ── Mode / glass ────────────────────────────────────────────────────────
    readonly property bool isDark: QS.TitanTheme.isDark
    readonly property real glassOpacity: QS.TitanTheme.glassOpacity
    readonly property real panelAlpha: QS.TitanTheme.panelAlpha

    // ── Spacing (8pt rhythm) ────────────────────────────────────────────────
    readonly property int sp2: 2
    readonly property int sp4: 4
    readonly property int sp8: 8
    readonly property int sp12: 12
    readonly property int sp16: 16
    readonly property int sp20: 20
    readonly property int sp24: 24
    readonly property int sp32: 32

    // ── Radii ───────────────────────────────────────────────────────────────
    readonly property int radiusSm: 8
    readonly property int radiusSmall: QS.TitanTheme.radiusSmall
    readonly property int radiusMd: 12
    readonly property int radiusTile: QS.TitanTheme.radiusTile
    readonly property int radiusCard: QS.TitanTheme.radiusCard
    readonly property int radiusLg: 16
    readonly property int radiusPanel: QS.TitanTheme.radiusPanel
    readonly property int radiusPill: QS.TitanTheme.radiusPill

    // ── Motion ──────────────────────────────────────────────────────────────
    readonly property int animFast: 120
    readonly property int animMed: 160
    readonly property int animSlow: 220
    readonly property int easingStandard: TDL.TitanTheme.easingStandard
    readonly property int easingEmphasis: TDL.TitanTheme.easingEmphasis

    // ── Typography ──────────────────────────────────────────────────────────
    readonly property string fontUi: QS.TitanTheme.fontFamily
    readonly property string fontMono: QS.TitanTheme.monoFamily
    readonly property string fontIcon: "Symbols Nerd Font"
    readonly property int sizeDisplay: QS.TitanTheme.sizeDisplay
    readonly property int sizeTitle: QS.TitanTheme.sizeTitle
    readonly property int sizeHeading: QS.TitanTheme.sizeHeading
    readonly property int sizeBody: QS.TitanTheme.sizeBody
    readonly property int sizeSmall: QS.TitanTheme.sizeSmall
    readonly property int sizeCaption: QS.TitanTheme.sizeCaption

    // ── Surfaces (semantic) ─────────────────────────────────────────────────
    readonly property color bgPanel: QS.TitanTheme.bgPanel
    readonly property color bgPanelTopTint: QS.TitanTheme.bgPanelTopTint
    readonly property color bgCard: QS.TitanTheme.bgCard
    readonly property color bgCardHover: QS.TitanTheme.bgCardHover
    readonly property color bgCardPressed: QS.TitanTheme.bgCardPressed
    readonly property color bgInset: QS.TitanTheme.bgInset
    readonly property color bgDock: QS.TitanTheme.bgDock
    readonly property color bgTrack: QS.TitanTheme.bgTrack

    // Compat aliases used by existing panels
    readonly property color surface: QS.TitanTheme.bgPanel
    readonly property color surfaceAlt: QS.TitanTheme.bgCard
    readonly property color surfaceCard: QS.TitanTheme.bgCard
    readonly property color surfaceHover: QS.TitanTheme.bgCardHover

    // ── Text ────────────────────────────────────────────────────────────────
    readonly property color textPrimary: QS.TitanTheme.textPrimary
    readonly property color textSecondary: QS.TitanTheme.textSecondary
    readonly property color textMuted: QS.TitanTheme.textMuted
    readonly property color textHigh: QS.TitanTheme.textPrimary
    readonly property color textMid: QS.TitanTheme.textSecondary
    readonly property color textLow: QS.TitanTheme.textMuted

    // ── Accent / status ─────────────────────────────────────────────────────
    readonly property color accent: QS.TitanTheme.accent
    readonly property color accentLight: QS.TitanTheme.accentLight
    readonly property color accentDeep: QS.TitanTheme.violetDeep
    readonly property color accentFg: QS.TitanTheme.accentFg
    readonly property color accentFill: QS.TitanTheme.accentFill
    readonly property color accentGlow: QS.TitanTheme.accentGlow
    readonly property color success: QS.TitanTheme.success
    readonly property color warning: QS.TitanTheme.warning
    readonly property color danger: QS.TitanTheme.danger
    readonly property color dangerFill: QS.TitanTheme.dangerFill
    readonly property color dangerRim: QS.TitanTheme.dangerRim
    readonly property color online: QS.TitanTheme.online
    readonly property color gold: QS.TitanTheme.gold
    // Telemetry accents (from TDL for mode-specific uses)
    readonly property color info: TDL.TitanTheme.info
    readonly property color teal: TDL.TitanTheme.teal
    readonly property color peach: TDL.TitanTheme.peach
    readonly property color mauve: TDL.TitanTheme.mauve

    // ── Borders ─────────────────────────────────────────────────────────────
    readonly property color borderPanel: QS.TitanTheme.borderPanel
    readonly property color borderTopSpec: QS.TitanTheme.borderTopSpec
    readonly property color borderCard: QS.TitanTheme.borderCard
    readonly property color borderHover: QS.TitanTheme.borderHover
    readonly property color borderActive: QS.TitanTheme.borderActive
    readonly property color divider: QS.TitanTheme.divider
    readonly property color border: QS.TitanTheme.borderCard
    readonly property color borderStrong: QS.TitanTheme.borderHover
    // Radius scale
    readonly property int radiusSm: 8
    readonly property int radiusSmall: QS.TitanTheme.radiusSmall
    readonly property int radiusMd: 12
    readonly property int radiusTile: QS.TitanTheme.radiusTile
    readonly property int radiusCard: QS.TitanTheme.radiusCard
    readonly property int radiusLg: 16
    readonly property int radiusPanel: QS.TitanTheme.radiusPanel
    readonly property int radiusPill: QS.TitanTheme.radiusPill

    // ── Motion ──────────────────────────────────────────────────────────────
    readonly property int animFast: 120
    readonly property int animMed: 160
    readonly property int animSlow: 220
    readonly property int easingStandard: TDL.TitanTheme.easingStandard
    readonly property int easingEmphasis: TDL.TitanTheme.easingEmphasis

    // ── Typography ──────────────────────────────────────────────────────────
    readonly property string fontUi: QS.TitanTheme.fontFamily
    readonly property string fontMono: QS.TitanTheme.monoFamily
    readonly property string fontIcon: "Symbols Nerd Font"
    readonly property int sizeDisplay: QS.TitanTheme.sizeDisplay
    readonly property int sizeTitle: QS.TitanTheme.sizeTitle
    readonly property int sizeHeading: QS.TitanTheme.sizeHeading
    readonly property int sizeBody: QS.TitanTheme.sizeBody
    readonly property int sizeSmall: QS.TitanTheme.sizeSmall
    readonly property int sizeCaption: QS.TitanTheme.sizeCaption

    // ── Surfaces (semantic) ─────────────────────────────────────────────────
    readonly property color bgPanel: QS.TitanTheme.bgPanel
    readonly property color bgPanelTopTint: QS.TitanTheme.bgPanelTopTint
    readonly property color bgCard: QS.TitanTheme.bgCard
    readonly property color bgCardHover: QS.TitanTheme.bgCardHover
    readonly property color bgCardPressed: QS.TitanTheme.bgCardPressed
    readonly property color bgInset: QS.TitanTheme.bgInset
    readonly property color bgDock: QS.TitanTheme.bgDock
    readonly property color bgTrack: QS.TitanTheme.bgTrack

    // Compat aliases used by existing panels
    readonly property color surface: QS.TitanTheme.bgPanel
    readonly property color surfaceAlt: QS.TitanTheme.bgCard
    readonly property color surfaceCard: QS.TitanTheme.bgCard
    readonly property color surfaceHover: QS.TitanTheme.bgCardHover

    // ── Text ────────────────────────────────────────────────────────────────
    readonly property color textPrimary: QS.TitanTheme.textPrimary
    readonly property color textSecondary: QS.TitanTheme.textSecondary
    readonly property color textMuted: QS.TitanTheme.textMuted
    readonly property color textHigh: QS.TitanTheme.textPrimary
    readonly property color textMid: QS.TitanTheme.textSecondary
    readonly property color textLow: QS.TitanTheme.textMuted

    // ── Accent / status ─────────────────────────────────────────────────────
    readonly property color accent: QS.TitanTheme.accent
    readonly property color accentLight: QS.TitanTheme.accentLight
    readonly property color accentDeep: QS.TitanTheme.violetDeep
    readonly property color accentFg: QS.TitanTheme.accentFg
    readonly property color accentFill: QS.TitanTheme.accentFill
    readonly property color accentGlow: QS.TitanTheme.accentGlow
    readonly property color success: QS.TitanTheme.success
    readonly property color warning: QS.TitanTheme.warning
    readonly property color danger: QS.TitanTheme.danger
    readonly property color dangerFill: QS.TitanTheme.dangerFill
    readonly property color dangerRim: QS.TitanTheme.dangerRim
    readonly property color online: QS.TitanTheme.online
    readonly property color gold: QS.TitanTheme.gold
    // Telemetry accents (from TDL for mode-specific uses)
    readonly property color info: TDL.TitanTheme.info
    readonly property color teal: TDL.TitanTheme.teal
    readonly property color peach: TDL.TitanTheme.peach
    readonly property color mauve: TDL.TitanTheme.mauve

    // ── Borders ─────────────────────────────────────────────────────────────
    readonly property color borderPanel: QS.TitanTheme.borderPanel
    readonly property color borderTopSpec: QS.TitanTheme.borderTopSpec
    readonly property color borderCard: QS.TitanTheme.borderCard
    readonly property color borderHover: QS.TitanTheme.borderHover
    readonly property color borderActive: QS.TitanTheme.borderActive
    readonly property color divider: QS.TitanTheme.divider
    readonly property color border: QS.TitanTheme.borderCard
    readonly property color borderStrong: QS.TitanTheme.borderHover

    function alpha(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
}
