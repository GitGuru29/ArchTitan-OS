pragma Singleton
import QtQuick
import ArchTitan.TitanUI as TDL

/**
 * TitanTheme — ArchTitan OS Control Center Design Tokens.
 *
 * Visual Identity: Dark Glassmorphism, Catppuccin Mocha foundations,
 * electric Indigo / Violet illumination, reactive to live Liquid Glass opacity.
 */
QtObject {
    readonly property bool isDark:       TDL.TitanTheme.isDark
    readonly property real glassOpacity: TDL.TitanTheme.glassOpacity

    readonly property string fontFamily: TDL.TitanTheme.fontFamily
    readonly property string monoFamily: TDL.TitanTheme.monoFamily

    // ── Catppuccin Mocha + Deep Obsidian-Indigo Glass Surfaces ──────────────
    readonly property real panelAlpha: isDark
        ? Math.max(0.86, Math.min(0.96, 0.82 + glassOpacity * 0.16))
        : Math.max(0.86, Math.min(0.96, 0.82 + glassOpacity * 0.16))

    readonly property color bgPanel: isDark
        ? Qt.rgba(0.052, 0.046, 0.112, panelAlpha)    // rich Mocha-indigo dark glass
        : Qt.rgba(0.955, 0.955, 0.985, panelAlpha)

    readonly property color bgPanelTopTint: isDark
        ? Qt.rgba(0.486, 0.227, 0.929, 0.18)          // subtle violet top aura
        : Qt.rgba(0.486, 0.227, 0.929, 0.07)

    readonly property color bgCard: isDark
        ? Qt.rgba(0.082, 0.072, 0.165, 0.72)          // crisp dark frosted card (high contrast over bright wallpapers)
        : Qt.rgba(1.0, 1.0, 1.0, 0.78)

    readonly property color bgCardHover: isDark
        ? Qt.rgba(0.145, 0.120, 0.285, 0.72)
        : Qt.rgba(0.486, 0.227, 0.929, 0.10)

    readonly property color bgCardPressed: isDark
        ? Qt.rgba(0.20, 0.15, 0.38, 0.80)
        : Qt.rgba(0.486, 0.227, 0.929, 0.16)

    readonly property color bgInset: isDark
        ? Qt.rgba(0.035, 0.032, 0.080, 0.66)
        : Qt.rgba(0.0, 0.0, 0.0, 0.06)

    readonly property color bgDock: isDark
        ? Qt.rgba(0.075, 0.070, 0.145, Math.min(0.94, panelAlpha + 0.08))
        : Qt.rgba(0.96, 0.96, 0.99, 0.92)

    readonly property color bgTrack: isDark
        ? Qt.rgba(1.0, 1.0, 1.0, 0.11)
        : Qt.rgba(0.0, 0.0, 0.0, 0.12)

    // ── Indigo / Violet Illumination ────────────────────────────────────────
    readonly property color violet:        "#8B5CF6"
    readonly property color violetBright:  "#A78BFA"
    readonly property color violetDeep:    "#5B21B6"
    readonly property color indigo:        "#6366F1"
    readonly property color accent:        violet
    readonly property color accentLight:   violetBright
    readonly property color accentFg:      "#FFFFFF"
    readonly property color accentFill:    Qt.rgba(0.545, 0.361, 0.965, isDark ? 0.22 : 0.14)
    readonly property color accentGlow:    Qt.rgba(0.545, 0.361, 0.965, 0.45)

    // ── Luminous Translucent Borders ────────────────────────────────────────
    readonly property color borderPanel: isDark
        ? Qt.rgba(0.655, 0.545, 0.980, 0.34)
        : Qt.rgba(0.388, 0.400, 0.945, 0.24)

    readonly property color borderTopSpec: isDark
        ? Qt.rgba(0.84, 0.78, 1.0, 0.46)
        : Qt.rgba(1.0, 1.0, 1.0, 0.95)

    readonly property color borderCard: isDark
        ? Qt.rgba(0.655, 0.545, 0.980, 0.16)
        : Qt.rgba(0.388, 0.400, 0.945, 0.14)

    readonly property color borderHover: isDark
        ? Qt.rgba(0.655, 0.545, 0.980, 0.40)
        : Qt.rgba(0.486, 0.227, 0.929, 0.35)

    readonly property color borderActive:  Qt.rgba(0.76, 0.68, 1.0, 0.72)
    readonly property color divider:       isDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.09)

    // ── Semantic Status ─────────────────────────────────────────────────────
    readonly property color online:   "#22C55E"
    readonly property color success:  "#34D399"
    readonly property color warning:  "#FBBF24"
    readonly property color danger:   "#F43F5E"
    readonly property color dangerFill: Qt.rgba(0.957, 0.247, 0.369, 0.18)
    readonly property color dangerRim:  Qt.rgba(0.957, 0.247, 0.369, 0.55)
    readonly property color gold:     "#FACC15"

    // ── High-Contrast Typography (Catppuccin Mocha) ─────────────────────────
    readonly property color textPrimary:   isDark ? "#F5F3FF" : "#1E1B4B"
    readonly property color textSecondary: isDark ? "#C4B5FD" : "#4338CA"
    readonly property color textMuted:     isDark ? "#94A3B8" : "#64748B"

    readonly property int sizeDisplay: 17
    readonly property int sizeTitle:   14
    readonly property int sizeHeading: 13
    readonly property int sizeBody:    12
    readonly property int sizeSmall:   11
    readonly property int sizeCaption: 10

    // ── Consistent Architectural Radii ──────────────────────────────────────
    readonly property int radiusPanel: 22
    readonly property int radiusCard:  16
    readonly property int radiusTile:  15
    readonly property int radiusSmall: 10
    readonly property int radiusPill:  99
}
