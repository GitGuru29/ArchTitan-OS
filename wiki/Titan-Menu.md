<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Menu (`titan-menu`)

The **ArchTitan Central Menu & Command Palette** (`titan-menu`) is a hardware-accelerated Wayland LayerShell application providing an integrated, keyboard-first desktop hub for ArchTitan OS. It unifies application launching, wallpaper management, theme switching, system toggles, desktop overlays, settings, package updates, and interactive keyboard shortcut references.

Triggered via **<kbd>Super</kbd> + <kbd>Space</kbd>**, **<kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Space</kbd>**, or **<kbd>Super</kbd> + <kbd>K</kbd>**.

---

## Visual Architecture & UI

- **Layer-Shell Surface**: Centered floating frosted-glass card rendered in the upper third of the display.
- **Titan Design Language 3.0 (TDL 3.0)**: Uses Obsidian-Indigo Liquid Glass surface tokens (`bgPanel`, `bgCard`, `borderPanel`) with dynamically adaptive accents via `ArchTitan.TitanUI` (and unified `titan-shell` `Tokens.qml`).
- **Compositor Hardware Blur**: Enhanced via Hyprland layer rules (`match:namespace titan-menu, blur on`).
- **Interactive Scrim**: Translucent backdrop catching click-away events to dismiss smoothly.

```
┌─────────────────────────────────────────────────────────────┐
│ 🔍 Search everything, or pick a category...                 │
├─────────────────────────────────────────────────────────────┤
│ [ ▦ ] Apps                   Launch an app    [Super+Space] │
│ [ 🗔 ] Windows                Switch open windows            │
│ [ 🎨 ] Theme                  Theme engine & cycling     [>] │
│ [ 🖼 ] Wallpaper              Pick a background     [Super+\]│
│ [ 📷 ] Capture                Screenshots & colors       [>] │
│ [ ⚙ ] Toggles                Night light, game mode     [>] │
│ [ 🎛 ] Panels                 Quick settings, sysmon     [>] │
│ [ 🔧 ] Settings               System, audio, network     [>] │
│ [ ⌨ ] Shortcuts              Keyboard cheat sheet       [>] │
│ [ ⏻ ] System                 Lock, sleep, update, power [>] │
├─────────────────────────────────────────────────────────────┤
│ ↑↓ navigate    ↵ select    ← back    esc close              │
└─────────────────────────────────────────────────────────────┘
```

---

## Core Capabilities

### 1. Global Ranked Fuzzy Search
- Real-time scoring and ranking across item titles, hints, categories, and command targets.
- Exact and prefix matches are prioritized; drill-down items display full breadcrumb paths (e.g., `Capture › Region to clipboard`).

### 2. Category Hierarchy & Extensibility
Defined cleanly in `data/menu.json` and compiled directly into the binary:
- **Apps**: Dispatches application search and core launchers (including `titan-browser-launch` for the web browser entry).
- **Windows**: Dispatches interactive window switcher.
- **Theme**: Integrates dynamically with `titan-theme` via the `@themes` provider for instant theme previews and cycling.
- **Wallpaper**: Launches `titan-wallpaper-picker`.
- **Capture**: Region/full-screen screenshots, color picker, and clipboard history.
- **Toggles**: Night light (`hyprsunset`), Caffeine (`hypridle`), Game mode, and power profile cycling (`titan-cycle-power`).
- **Panels**: Toggles Control Center (`titan-quicksettings`), Media Island HUD (`titan-media-hud`), System Monitor (`titan-sysmon`), and TitanFocus (`titan-focus`).
- **Settings**: Direct access to ArchTitan Settings, `pavucontrol`, and NetworkManager TUI.
- **Shortcuts**: Interactive in-palette keyboard cheat sheet where selecting any keybind executes the action immediately.
- **System**: Screen lock, sleep, reboot/power off, Hyprland reload, and terminal system updates (`pacman -Syu` + `tpac -Syu`).

### 3. Conditional Gating (`requires`)
Items declaring a `"requires"` binary (such as `titan-theme`, `cliphist`, `hyprpicker`, `pavucontrol`, `tpac-tui`) are automatically hidden if the binary is absent from `PATH`.

### 4. Zero-Latency Daemon & IPC
`titan-menu` autostarts at session login (`titan-menu --daemon`) and listens on `$XDG_RUNTIME_DIR/titan-menu.sock` (`--toggle`, `--show`, `--hide`).

---

## Keybindings & Navigation

| Key | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>Space</kbd> / <kbd>Super</kbd> + <kbd>K</kbd> | Toggle Central Menu & Command Palette |
| <kbd>↑</kbd> / <kbd>↓</kbd> or <kbd>Ctrl+P</kbd> / <kbd>Ctrl+N</kbd> | Move row selection |
| <kbd>Tab</kbd> / <kbd>Shift+Tab</kbd> | Cycle forward / backward |
| <kbd>Return</kbd> / <kbd>Enter</kbd> | Activate item or drill down into subcategory |
| <kbd>Backspace</kbd> / <kbd>←</kbd> | Step back from subcategory when search field is empty |
| <kbd>Escape</kbd> | Step back or dismiss menu |
| Click outside card | Dismiss menu |

---

## Source & Build

- **Source Code**: [`subsystems/titan-menu/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-menu)
- **Binary Location**: `/usr/local/bin/titan-menu`
- **Permissions**: `0:0:755` (configured in `profiledef.sh`)
- **Unit Tests**: 27 unit tests (`test_menu.cpp`) validating fuzzy ranking, JSON parsing, navigation stack, and dynamic provider handling.
