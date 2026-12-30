<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Desktop Environment

ArchTitan OS delivers a Wayland-native desktop built around the **Hyprland** dynamic tiling window manager, unified visually with **Titan Design Language 3.0 (TDL 3.0)** — **Spatial Obsidian (Dark)** & **Spatial Daylight Frost (Light)** — across all first-party Qt6 LayerShell applications **and** default GTK3/GTK4/Qt6/Qt5 Linux applications.

| Spatial Obsidian (Dark Mode) | Spatial Daylight Frost (Light Mode) |
| :---: | :---: |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/desktop-dark.png" alt="ArchTitan OS Desktop — Dark Mode" width="100%" /> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/desktop-light.png" alt="ArchTitan OS Desktop — Light Mode" width="100%" /> |

---

## Ecosystem Breakdown

```mermaid
graph TD
    subgraph Core["Session & Compositor"]
        HYPR[Hyprland Compositor]
        SDDM[SDDM Display Manager]
    end

    subgraph Applications["First-Party Apps & Tooling"]
        TPAC[tpac / tpac-tui]
        TS_GUI[ArchTitan Settings]
        HUD[Titan Media HUD]
        TF[TitanFetch]
        BL[Smart Browser Launcher]
    end

    subgraph Interface["UI Overlays & Controls"]
        WAY[Waybar Status Bar]
        QS[Titan Quick Settings & Titan Pulse]
        SM[Titan System Monitor]
        MENU[Titan Spotlight & Titan Menu]
        SWAYNC[SwayNC Notifications]
    end

    subgraph Terminal["Terminal & Shell"]
        KITTY[Kitty Terminal (shell .)]
        SHELL[Fish (Default) / Bash via chsh]
        STAR[Starship Prompt]
    end

    subgraph Theming["Unified Design System (TDL 3.0)"]
        TDL[TDL 3.0 Obsidian-Indigo Liquid Glass]
        THEMER[titan-theme: GTK3/GTK4 + Qt6/Qt5]
        TAW[Titan Adaptive Wallpaper]
        PLYM[Plymouth Boot Splash]
    end

    HYPR --- WAY
    HYPR --- QS
    HYPR --- SM
    HYPR --- HUD
    HYPR --- MENU
    HYPR --- SWAYNC
    HYPR --- TS_GUI
    HYPR --- BL
    HYPR --- KITTY
    KITTY --- SHELL
    SHELL --- STAR
```

---

## Desktop Components & Configurations

| Component | Function | Configuration / Source Location |
| :--- | :--- | :--- |
| **Hyprland** | Wayland Tiling Compositor (v0.53+/v0.56+ Lua & block syntax) | `~/.config/hypr/hyprland.lua` (falls back to `.conf` if absent) |
| **Waybar** | Top dark-pill status panel with center media capsule & live power/THM badges | `~/.config/waybar/config` & `style.css` |
| **Titan Spotlight** | macOS-style native app launcher, instant calculator & clipboard history | `subsystems/titan-spotlight/` (`titan-spotlight`) |
| **Titan Menu** | Native Wayland layer-shell command palette & shortcuts cheat sheet | `subsystems/titan-menu/` (`titan-menu`) |
| **Titan Workspace HUD** | 10-Workspace interactive Mission Control overlay | `subsystems/titan-workspace-hud/` (`titan-workspace-hud`) |
| **Titan Quick Settings** | Redesigned Control Center with Titan Pulse, Titan Share & Calendar | `subsystems/titan-quicksettings/` (`titan-quicksettings`) |
| **Titan Media HUD** | Dynamic Island overlay & playback controller | `subsystems/titan-media-hud/` (`titan-media-hud`) |
| **Titan Power Menu** | Native C++/Qt6 glass session & power overlay (Lock, Sleep, Logout, Reboot, Shutdown) | `subsystems/titan-powermenu/` (`titan-powermenu`) |
| **Titan System Monitor** | Hardware telemetry sidebar with zero idle overhead & live D-Bus power badge | `subsystems/titan-sysmon/` (`titan-sysmon`) |
| **Titan Hotzones** | Edge & corner pointer dwell gesture daemon with LayerShell OSD | `subsystems/titan-hotzones/` (`titan-hotzones`, `titan-zone-osd`) |
| **Titan Wallpaper Picker & TAW** | Visual wallpaper gallery + OKLab theme-adaptive wallpaper engine | `subsystems/titan-wallpaper-picker/`, `subsystems/titan-adaptive-wallpaper/` |
| **TitanFocus** | Advisory developer ergonomics & break-nudge LayerShell pill | `subsystems/titan-focus/` (`titan-focus`) |
| **Titan Tour v2** | 3-island Liquid Glass Bento welcome walkthrough | `subsystems/titan-tour/` (`titan-tour`) |
| **Smart Browser Launcher** | Launches `titan-browser` when installed, or falls back to Firefox/Chromium/Brave | `/usr/local/bin/titan-browser-launch` |
| **ArchTitan Settings** | Unified system configuration GUI | `archtitan-settings/` |
| **Titan Notifications** | Native `org.freedesktop.Notifications` daemon inside `titan-shell` + `titan-notifications` Waybar bridge (`~/.config/swaync/` legacy fallback) | `subsystems/titan-quicksettings/src/notificationserver.cpp`, `/usr/local/bin/titan-notifications` |
| **Kitty** | GPU-accelerated terminal emulator (`shell .` respects `chsh`) | `~/.config/kitty/kitty.conf` |
| **Fish / Bash + Starship** | Fish default login shell with full Bash parity (`update`, `tupdate`, `ai`) | `~/.config/fish/config.fish`, `~/.bashrc`, `~/.config/starship.toml` |

---

## Essential Keybindings Reference

All keybindings use the **Super** key (Windows/Cmd key) as the primary modifier:

### 1. System Overlays & Launchers

| Keybinding | Action | Command / Target |
| :--- | :--- | :--- |
| <kbd>Super</kbd> + <kbd>Space</kbd> | Open **Titan Spotlight** (Search, Calculator & Launcher) | `titan-spotlight --toggle` |
| <kbd>Super</kbd> + <kbd>/</kbd> / <kbd>Super</kbd> + <kbd>?</kbd> | Open **ArchTitan Menu** (Central Command Palette & Shortcuts) | `titan-menu --toggle` |
| <kbd>Super</kbd> + <kbd>Tab</kbd> | Toggle **Titan Workspace HUD** (10-Workspace Mission Control Grid) | `titan-workspace-hud --toggle` |
| <kbd>Super</kbd> + <kbd>N</kbd> | **Control Center (Quick Settings & Titan Pulse)** | `titan-quicksettings --toggle` |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd> | **Titan System Monitor (Telemetry Sidebar)** | `titan-sysmon --toggle` |
| <kbd>Super</kbd> + <kbd>M</kbd> | **Media Island HUD Overlay** | `titan-media-hud --toggle` |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>F</kbd> | Toggle **TitanFocus** advisory pill | `titan-focus --toggle` |
| <kbd>Super</kbd> + <kbd>\\</kbd> or <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>\\</kbd> | **Wallpaper Picker** | `titan-wallpaper-picker` |
| <kbd>Super</kbd> + <kbd>V</kbd> | Open **Spotlight Clipboard History Manager** | `titan-spotlight --clipboard` |
| <kbd>Super</kbd> + <kbd>Escape</kbd> | Open **Titan Power Menu** | `titan-powermenu --toggle` |

### 2. Applications

| Keybinding | Action | Command |
| :--- | :--- | :--- |
| <kbd>Super</kbd> + <kbd>Return</kbd> | Kitty Terminal | `kitty` |
| <kbd>Super</kbd> + <kbd>W</kbd> | Web Browser (Titan Browser or installed fallback) | `titan-browser-launch` |
| <kbd>Super</kbd> + <kbd>E</kbd> | Ranger File Manager | `kitty -e ranger` |
| <kbd>Super</kbd> + <kbd>C</kbd> | Code Editor | `code` (VS Code) |
| <kbd>Super</kbd> + <kbd>X</kbd> | Terminal Text Editor | `kitty -e nano` |
| <kbd>Super</kbd> + <kbd>,</kbd> *(comma)* | **ArchTitan Settings Panel** | `archtitan-settings` |
| <kbd>Super</kbd> + <kbd>I</kbd> | Calamares Installer *(Live ISO)* / Settings *(Installed)* | `launch-installer` / `archtitan-settings` |
| <kbd>Ctrl</kbd> + <kbd>Super</kbd> + <kbd>V</kbd> | Audio Mixer | `pavucontrol` |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>Esc</kbd> | Task Manager | `kitty -e btop` |

#### Terminal & Shell Switching (Fish ↔ Bash)

The shipped Kitty setup uses JetBrains Mono at 11pt, beam cursor with trail, `window_margin_width 21.75`, Starship prompt, and the split-pane `search.py` kitten. Kitty sets **`shell .`** so it automatically launches your configured login shell (`chsh`):
- **Default shell:** Fish (`/usr/bin/fish`, configured via Calamares `users.conf`).
- **Switch to Bash anytime:** Run `chsh -s /bin/bash` and log out/in. Both Fish and Bash include guarded `fastfetch` (falling back to `titanfetch`), `update` (`pacman -Syu` + `tpac -Syu`), `tupdate` (`tpac -Syu`), and `ai` (`titan-ai`).

| Keybinding (inside Kitty) | Action |
| :--- | :--- |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> | Launch TITAN AI search window |
| <kbd>Ctrl</kbd> + <kbd>C</kbd> | Copy, or interrupt when a command is running |
| <kbd>Ctrl</kbd> + <kbd>F</kbd> / <kbd>Super</kbd> + <kbd>F</kbd> | Open the split-pane search kitten |
| <kbd>F3</kbd> / <kbd>Shift</kbd> + <kbd>F3</kbd> | Previous / next search match (inside search) |
| <kbd>Page Up</kbd> / <kbd>Page Down</kbd> | Scroll one screen |
| <kbd>Ctrl</kbd> + <kbd>+</kbd> / <kbd>-</kbd> / <kbd>0</kbd> | Increase / decrease / reset font size |

### 3. Screen Capture & Tools

| Keybinding | Action | Command |
| :--- | :--- | :--- |
| <kbd>Print</kbd> / <kbd>Super</kbd> + <kbd>Ctrl</kbd> + <kbd>S</kbd> | One-Shot Fullscreen Screenshot (Save + Copy) | `titan-screenshot --full` |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> / <kbd>Shift</kbd> + <kbd>Print</kbd> | Interactive Area Screenshot (Save + Copy) | `titan-screenshot --area` |
| <kbd>Alt</kbd> + <kbd>Print</kbd> / <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Print</kbd> | Active Window Screenshot (Save + Copy) | `titan-screenshot --window` |

### 4. Window Management & Tiling

| Keybinding | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>Q</kbd> | Close active window |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>Alt</kbd> + <kbd>Q</kbd> | Forcefully kill focused window (`hyprctl kill`) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>Space</kbd> / <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Space</kbd> | Toggle Floating / Tiling mode |
| <kbd>Super</kbd> + <kbd>F</kbd> | Toggle Fullscreen mode |
| <kbd>Super</kbd> + <kbd>D</kbd> | Toggle Maximized mode (fullscreen with desktop gaps) |
| <kbd>Super</kbd> + <kbd>P</kbd> | Toggle split orientation (dwindle `togglesplit`) |
| <kbd>Super</kbd> + <kbd>←</kbd> / <kbd>→</kbd> / <kbd>↑</kbd> / <kbd>↓</kbd> *(or <kbd>H</kbd>/<kbd>J</kbd>/<kbd>K</kbd>/<kbd>L</kbd>)* | Move focus Left / Down / Up / Right |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + Arrows *(or <kbd>H</kbd>/<kbd>J</kbd>/<kbd>K</kbd>/<kbd>L</kbd>)* | Move window position Left / Down / Up / Right |
| <kbd>Super</kbd> + Left Click Drag | Move floating window |
| <kbd>Super</kbd> + Right Click Drag | Resize floating window |

### 5. Workspaces & Scratchpad

| Keybinding | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>1</kbd> .. <kbd>9</kbd> | Switch directly to Workspace 1 .. 9 |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>1</kbd> .. <kbd>9</kbd> | Move active window to Workspace 1 .. 9 |
| <kbd>Ctrl</kbd> + <kbd>Super</kbd> + <kbd>←</kbd> / <kbd>→</kbd> | Switch to Previous / Next workspace |
| <kbd>Super</kbd> + <kbd>Page_Up</kbd> / <kbd>Page_Down</kbd> | Switch to Previous / Next workspace |
| <kbd>Super</kbd> + Mouse Scroll | Cycle through active workspaces |
| <kbd>Super</kbd> + <kbd>S</kbd> | Toggle Scratchpad / Special workspace (`special:magic`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>S</kbd> | Move focused window into Scratchpad |

### 6. Session & Power

| Keybinding | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> | Cycle Power Profile (`titan-cycle-power` via `power-profiles-daemon`) |
| <kbd>Super</kbd> + <kbd>Escape</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd> | Toggle **Titan Power Menu** (`titan-powermenu --toggle`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd> | Lock screen (`hyprlock`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>L</kbd> | Suspend / Sleep system (`systemctl suspend -i`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>H</kbd> | Open **THM Quick View** (`titan-hwm status` & `scan` in Kitty) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>T</kbd> | Open **THM Top 15** live workloads (`titan-hwm top 15` in Kitty) |

### 7. Touchpad Gestures

| Gesture | Action |
| :--- | :--- |
| **3-Finger Swipe** | Move window (`move`, with edge snapping) |
| **3-Finger Pinch** | Toggle window fullscreen |
| **4-Finger Horizontal Swipe** | Workspace slide (1:1 continuous trackpad swipe) |
| **4-Finger Vertical Swipe (Up / Down)** | Swipe Up opens (`titan-workspace-hud --open`) / Swipe Down closes (`titan-workspace-hud --close`) **Titan Workspace HUD** |

### 8. Hardware & Media Keys

| Key | Action | Command |
| :--- | :--- | :--- |
| <kbd>XF86AudioPlay</kbd> | Play / Pause playback | `playerctl play-pause` |
| <kbd>XF86AudioNext</kbd> | Next audio track | `playerctl next` |
| <kbd>XF86AudioPrev</kbd> | Previous audio track | `playerctl previous` |
| <kbd>XF86AudioRaiseVolume</kbd> | Volume Up (+5%) | `wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%+` |
| <kbd>XF86AudioLowerVolume</kbd> | Volume Down (-5%) | `wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%-` |
| <kbd>XF86AudioMute</kbd> | Toggle Audio Mute | `wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle` |

---

### 9. Live ISO Key Behaviors

On live mkarchiso media (`/run/archiso`), specific key behaviors ensure a safe, frictionless test environment:
- **<kbd>Super</kbd> + <kbd>I</kbd>**: Dispatches `launch-installer` (Calamares GUI) with proper Wayland root socket permissions.
- **<kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd>**: Lock screen (`hyprlock`; disabled/noop if session lock is omitted on live media).
- **<kbd>XF86Sleep</kbd>**: Swallowed on the live ISO to prevent accidental suspend while installing.
- **Sandbox Bypass**: App launches automatically bypass `titan-sandboxd` namespace wrapping on live squashfs media.

---

## Modern Hyprland Window Rules Syntax (v0.53+)

ArchTitan OS uses Hyprland v0.53+/v0.56+ named block syntax for window rules:

```ini
# Calamares installer window rule block
windowrule {
    name = calamares-rule
    match:class = ^(calamares)$
    float = true
    center = true
}
```

Validate config changes before rebooting:

```bash
Hyprland --verify-config -c ~/.config/hypr/hyprland.lua
```

### VM Rendering Flags (Aquamarine Backend)

```ini
env = AQ_NO_MODIFIERS,1

cursor {
    no_hardware_cursors = true
}
```

---

## TDL 3.0 Unified UI & Flagship Palette (ArchTitan Signature)

Every native Qt6/QML surface, Hyprland overlay, and default GTK3/GTK4/Qt6/Qt5 application reads from `~/.config/archtitan/theme.json` driven by `ArchTitan.TitanUI` (C++ precomputed `ThemeBackend`) and `titan-theme`:

```
Crust     : #0B0A18  (Deepest Obsidian-Indigo glass backdrop)
Mantle    : #111022  (Window & secondary shell surface)
Base      : #16142B  (Primary card & view surface)
Surface0  : #221F3E  (Elevated interactive surface / card hover)
Surface1  : #2F2B54  (Pressed / raised surface)
Border    : #2E2A55  (Luminous violet-tinted hairline border)
TextHigh  : #F5F3FF  (Primary crisp text — 17.88:1 AAA)
TextMid   : #C4B5FD  (Secondary lavender text — 9.73:1 AAA)
TextLow   : #94A3B8  (Muted metadata text — 7.01:1 AAA)
Accent    : #8555F5  (Electric Violet primary accent — #FFFFFF ink 4.55:1 AA)
Accent2   : #00D2FF  (Laser Cyan secondary signature highlight)
Success   : #34D399  (Emerald active / healthy state)
Warning   : #FBBF24  (Amber caution)
Danger    : #F43F5E  (Crimson urgent / destructive)
```

### Default & Third-Party App Theming (Zero Extra RAM)

- **GTK3 (`adw-gtk-theme`) & GTK4 / Libadwaita:** `titan-theme` injects live `@define-color` overrides (`accent_bg_color`, `window_bg_color`, `headerbar_bg_color`, `view_bg_color`, `card_bg_color`, `popover_bg_color`, `sidebar_bg_color`, semantic colours) into `~/.config/gtk-3.0/gtk.css` and `~/.config/gtk-4.0/gtk.css`, synced with `Inter 11` and `Papirus-Dark`.
- **Qt6 (`qt6ct`) & Qt5 (`qt5ct`):** Hyprland exports `QT_QPA_PLATFORMTHEME=qt6ct:qt5ct` so Qt6 Widgets apps load `qt6ct` and Qt5 apps fall back cleanly to `qt5ct`, both styled with `Fusion`, `Inter`, `JetBrainsMono Nerd Font`, `Papirus-Dark`, and live-generated 22-role `archtitan-active.conf` palettes.
- **Additional Built-In Presets:** Switch anytime via **ArchTitan Settings → Appearance** or `titan-theme set <archtitan|mocha|latte|nord|dracula|...>` (or override any accent live with `titan-theme accent #RRGGBB`).

---

## Waybar & Dynamic Island Integration

- **Active Workspace Pill**: Highlighted capsule indicating the active Hyprland workspace.
- **Center Media Capsule Trigger**: Interactive central module displaying live MPRIS media playback and expanding **Titan Media HUD** on click.
- **Instant Power Profile & THM Indicators**: Live updates via `titan-bar-daemon` whenever power profiles change (`Power Saver` / `Balanced` / `Performance`) or THM updates `/run/archtitan/thm-state.json`.
- **Hardware Telemetry**: Live CPU %, RAM %, CPU temperature, and PipeWire volume level.

---

## Edge Dwell Gestures & Hotzones

- **Left Center Dwell**: Toggles **Titan System Monitor** (`titan-sysmon`).
- **Top Left Corner**: Opens **Titan Menu** (`titan-menu`).
- **Top Right Corner**: Opens **Titan Quick Settings / Control Center** (`titan-quicksettings`).
- **Bottom Center Dwell**: Toggles **Titan Workspace HUD** (`titan-workspace-hud`).

See [Titan Hotzones & Zone OSD](Titan-Hotzones) and [Boot Ceremony & Splash](Boot-Ceremony-and-Splash) for full technical details.
