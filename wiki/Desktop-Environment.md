<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Desktop Environment

ArchTitan OS delivers a Wayland-native desktop built around the **Hyprland** dynamic tiling window manager, unified visually with the **Catppuccin Mocha** palette and **Titan Design Language (TDL)** across all first-party Qt6 LayerShell applications.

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

    subgraph Theming["Design System"]
        TDL[Titan Design Language / Catppuccin Mocha]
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
| **SwayNC** | Lightweight Wayland notification daemon backend | `~/.config/swaync/` |
| **Kitty** | GPU-accelerated terminal emulator (`shell .` respects `chsh`) | `~/.config/kitty/kitty.conf` |
| **Fish / Bash + Starship** | Fish default login shell with full Bash parity (`update`, `tupdate`, `ai`) | `~/.config/fish/config.fish`, `~/.bashrc`, `~/.config/starship.toml` |

---

## Essential Keybindings Reference

All keybindings use the **Super** key (Windows/Cmd key) as the primary modifier:

### 1. System Overlays & Launchers

| Keybinding | Action | Command / Target |
| :--- | :--- | :--- |
| <kbd>Super</kbd> *(Single Tap)* | Open **Titan Spotlight** (Search, Calculator & Launcher) | `titan-spotlight --toggle` |
| <kbd>Super</kbd> + <kbd>Space</kbd> / <kbd>Super</kbd> + <kbd>K</kbd> | Open **ArchTitan Menu** (Central Command Palette & Shortcuts) | `titan-menu --toggle` |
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
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> / <kbd>Print</kbd> | Interactive Region Screenshot to Clipboard | `grim -g "$(slurp)" - \| wl-copy` |

### 4. Window Management & Tiling

| Keybinding | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>Q</kbd> | Close active window |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>Alt</kbd> + <kbd>Q</kbd> | Forcefully kill focused window (`hyprctl kill`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Space</kbd> | Toggle Floating / Tiling mode |
| <kbd>Super</kbd> + <kbd>F</kbd> | Toggle Fullscreen mode |
| <kbd>Super</kbd> + <kbd>D</kbd> | Toggle Maximized mode (fullscreen with desktop gaps) |
| <kbd>Super</kbd> + <kbd>J</kbd> | Toggle split orientation (horizontal vs vertical) |
| <kbd>Super</kbd> + <kbd>←</kbd> / <kbd>→</kbd> / <kbd>↑</kbd> / <kbd>↓</kbd> | Move focus Left / Right / Up / Down |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>←</kbd> / <kbd>→</kbd> / <kbd>↑</kbd> / <kbd>↓</kbd> | Move window position Left / Right / Up / Down |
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
| <kbd>Super</kbd> + <kbd>P</kbd> / <kbd>Fn</kbd> + <kbd>P</kbd> | Cycle Power Profile (`titan-cycle-power` via `power-profiles-daemon`) |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd> | Open **Titan Power Menu** (`titan-powermenu`) |
| <kbd>Super</kbd> + <kbd>L</kbd> | Lock screen (`hyprlock`) *(disabled on live ISO)* |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>L</kbd> | Suspend / Sleep system (`systemctl suspend -i`) |

### 7. Touchpad Gestures

| Gesture | Action |
| :--- | :--- |
| **3-Finger Horizontal Swipe** | Workspace slide (1:1 continuous trackpad swipe) |
| **3-Finger Swipe Down** | Close active window |
| **3-Finger Swipe Up** | Open App Overview / Search |
| **4-Finger Swipe Up** | Toggle Scratchpad (`special:magic`) |
| **4-Finger Swipe Down** | Show Desktop (toggle `showdesktop` special workspace) |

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
- **<kbd>Super</kbd> + <kbd>L</kbd>**: Disabled on the live ISO to avoid locking users out of a session.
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

## Catppuccin Mocha Theme Specification

```
Base      : #1e1e2e  (Background)
Mantle    : #181825  (Darker background)
Crust     : #11111b  (Deepest dark)
Text      : #cdd6f4  (Primary text)
Subtext0  : #a6adc8  (Secondary text)
Blue      : #89b4fa  (Accent primary)
Lavender  : #b4befe  (Accent secondary)
Sapphire  : #74c7ec  (Active window border gradient 1)
Teal      : #94e2d5  (Active window border gradient 2)
Red       : #f38ba8  (Error / urgent)
Green     : #a6e3a1  (Success / active state)
```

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
