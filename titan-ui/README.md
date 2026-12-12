# ArchTitan.TitanUI — Titan Design Language 3.0 (TDL 3.0)

The shared design system for **every** ArchTitan OS surface — native Qt6/QML apps (`titan-shell`, Control Center, Spotlight, Media HUD, SysMon, `archtitan-settings`, Wallpaper Picker), Qt Widgets apps (`titanfetch`), Hyprland shell overlays, **and** default Linux apps (GTK3 `adw-gtk-theme`, GTK4/Libadwaita, Qt6 `qt6ct`, and Qt5 `qt5ct`).

TDL 3.0 promotes the flagship **ArchTitan Signature** aesthetic — **Obsidian-Indigo Liquid Glass** (`#0B0A18` / `#111022` / `#16142B` / `#221F3E`), luminous 1px specular borders, **Electric Violet (`#8555F5`)** + **Laser Cyan (`#00D2FF`)** accents — natively into C++ `ThemeBackend` while keeping full live reactivity across Catppuccin Mocha, Latte Light, Nord, Dracula, Tokyo Night, custom wallpaper accents, and the live `glassOpacity` slider with zero per-frame JS overhead.

> **Rule #1:** Never hardcode a colour. Use a `TitanTheme` token (QML) or a `TitanPalette` value (C++). `scripts/colour-lint.py` enforces this in CI.

---

## 1. Using it

### QML

```qml
import ArchTitan.TitanUI

TitanGlassPanel {
    strong: true
    TitanCard {
        glass: true
        title: "System Telemetry"
        Text {
            text: "All subsystems nominal"
            color: TitanTheme.textHigh
            font.family: TitanTheme.fontFamily
            font.pixelSize: TitanTheme.sizeBody
            font.weight: TitanTheme.weightMedium
        }
    }
}
```

### C++ (Qt Widgets apps: `titanfetch`, …)

```cpp
#include "TitanPalette.h"   // installed at /usr/include/archtitan

QString qss = TitanPalette::qss(
    "background:@bgPanel; color:@textHigh; border:1px solid @borderPanel;");
```

`TitanPalette.h` is a header-only 1:1 mirror of `TitanTheme.qml` (64 colour + 49 scalar tokens) that resolves against `~/.config/archtitan/theme.json` with a Catppuccin Mocha fallback.

---

## 2. Tokens (`TitanTheme` singleton — 64 colour + 49 scalar)

| Group | Tokens |
| :-- | :-- |
| **Accent (adaptive)** | `accent`, `accent2`, `accentFg`, `accentLight`, `accentSoft`, `accentSofter`, `accentEdge`, `accentFill`, `accentGlow`, `accentHover`, `accentPressed` |
| **Surfaces** | `crust`, `mantle`, `base`, `surface0`…`surface3` |
| **Semantic Roles** | `bg0`, `bg1`, `bg2`, `bg3`, `bg4`, `bgInset` |
| **TDL 3.0 Liquid Glass** | `glassOpacity`, `glassFactor`, `panelAlpha`, `glass`, `glassAlt`, `glassCard`, `bgPanel`, `bgPanelTopTint`, `bgCard`, `bgCardHover`, `bgCardPressed`, `bgDock`, `bgTrack` |
| **Luminous Borders** | `border`, `borderSubtle`, `borderHover`, `borderStrong`, `borderPanel`, `borderTopSpec`, `borderCard`, `borderActive`, `divider` |
| **Text** | `textHigh`, `textMid`, `textLow`, `textOnAccent` |
| **Status** | `success`, `warning`, `danger`, `dangerFill`, `dangerRim`, `dangerHover`, `dangerPressed`, `info`, `teal`, `peach`, `mauve`, `pink` |
| **Typography** | `fontFamily` (`Inter`), `monoFamily` (`JetBrainsMono Nerd Font`), `sizeDisplay`…`sizeCaption`, `lineHeightTight`, `lineHeightBody`, `weightRegular`…`weightBold` |
| **Radii** | `radiusSm` (6) · `radiusMd` (8) · `radiusLg` (12) · `radiusXl` (14) · `radiusTile` (15) · `radiusBento` (16) · `radiusWindow` (18) · `radiusPanel` (20) · `radiusCard` (12) · `radiusControl` (8) · `radiusSlider` (26) · `radiusRound` / `radiusPill` (999) |
| **Interaction** | `stateHover`, `statePressed`, `stateSelected`, `focusRing`, `focusRingWidth`, `focusRingOffset`, `scrim` |
| **Spacing & Motion** | `space1`…`space8` (4-point grid) · `durFast` `durBase` `durSlow` `durShimmer`, `easingStandard`…`easingEmphasis`, `pressScale` |

Colour literals use **`#AARRGGBB`** (alpha first) in QML/QSS, and **`#RRGGBBAA`** (alpha last) in GTK CSS and Rofi `.rasi` files.

---

## 3. Components

| Component | Purpose |
| :-- | :-- |
| `TitanWindowChrome` | Unified frameless TDL 3.0 Liquid Glass window shell with top aura, 1px specular rim, drag bar, and min/max/close controls |
| `TitanGlassPanel` | TDL 3.0 Liquid Glass panel surface (blur supplied by Hyprland — zero shader/layer RAM overhead) |
| `TitanCard` | Bento card container; `glass: true` enables frosted Obsidian card fill + specular top edge |
| `TitanToggleTile` | Quick-toggle tile with luminous active fill (`accentFill`) and rim (`borderActive`) |
| `TitanButton` | Primary / secondary / ghost / danger button with focus ring & keyboard activation |
| `TitanSwitch` / `TitanSlider` / `TitanProgress` | Unified form & gradient slider controls |
| `TitanPill` / `TitanBadge` | Clickable chips / status badges |
| `TitanSidebarItem` | Navigation row |
| `TitanIcon` | Nerd Font glyph **or** SVG/PNG image at fixed size |
| `TitanDivider`, `TitanSpinner`, `TitanSkeleton`, `TitanEmptyState`, `TitanErrorState`, `TitanSearchField`, `TitanSegmentedControl`, `TitanToast`, `TitanFlyout`, `TitanReticle` | Full system UI kit |
| `TitanGallery` / `TitanGalleryBody` | Interactive preview gallery |

Preview the whole set:

```bash
cd titan-ui && ./build.sh
QML_IMPORT_PATH=build/qml ./build/titan-ui-gallery
```

---

## 4. Default & Third-Party App Unification (`titan-theme`)

When switching themes, accents, light/dark mode, or glass opacity, `titan-theme` keeps non-QML apps synchronized with zero extra resident RAM:

- **GTK3 (`adw-gtk-theme`) & GTK4 / Libadwaita:** Generates `@define-color` overrides (`accent_bg_color`, `window_bg_color`, `headerbar_bg_color`, `view_bg_color`, `card_bg_color`, `popover_bg_color`, `sidebar_bg_color`, semantic colours) + scrollbar/selection rules in `~/.config/gtk-3.0/gtk.css` and `~/.config/gtk-4.0/gtk.css`.
- **Qt6 (`qt6ct`) & Qt5 (`qt5ct`):** Generates a live 22-role Qt `QPalette` scheme (`archtitan-active.conf`, `custom_palette=true`, `Fusion`, `Inter`, `JetBrainsMono Nerd Font`, `Papirus-Dark`) activated via `QT_QPA_PLATFORMTHEME=qt6ct:qt5ct`.

---

## 5. Icon & Font Policy

- **System UI glyphs** → Nerd Font codepoints rendered with `font.family: TitanTheme.monoFamily` (prefer `TitanIcon`).
- **UI Prose** → `TitanTheme.fontFamily` (`Inter`).
- **Brand / app icons** → SVG/PNG assets (`TitanIcon.source`, `:/icons/*.svg`).

---

## 6. Consistency Tooling (CI)

All checks are pure-stdlib Python and run in `.github/workflows/ui-consistency.yml`:

```bash
python3 scripts/self-test.py        # prove each checker fails on injected drift
python3 scripts/colour-lint.py      # every colour literal is a TDL token/value
python3 scripts/palette-parity.py   # C++ TitanPalette ≡ QML TitanTheme tokens
python3 scripts/config-drift.py     # etc/skel ≡ root, live variant documented
python3 scripts/contrast-audit.py   # WCAG 2.1 contrast for token pairings
```

---

## 7. Building

```bash
./build.sh    # builds ArchTitan.TitanUI and installs into ../airootfs
```

Installs to `airootfs/usr/lib/qt6/qml/ArchTitan/TitanUI/`, `airootfs/usr/lib/libTitanUI.so`, and `airootfs/usr/include/archtitan/TitanPalette.h`.
