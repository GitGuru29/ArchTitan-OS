<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Quick Settings / Control Center (`titan-quicksettings`)

The **ArchTitan Control Center** (`titan-quicksettings`, hosted inside the unified `titan-shell` daemon) is a native C++/Qt6 Wayland LayerShell panel built on **Titan Design Language 3.0 (TDL 3.0)** (`ArchTitan.TitanUI`). Toggled instantaneously on **<kbd>Super</kbd> + <kbd>N</kbd>**, it unifies hardware quick toggles, live **Titan Pulse** system telemetry & power profile switching, PipeWire/display sliders, MPRIS media playback, **Titan Share** device discovery, and an interactive **Calendar & Events** widget into a cohesive two-column Obsidian-Indigo Liquid Glass deck that reacts live to theme, accent, light/dark mode, and `glassOpacity` changes.

---

## Visual & Functional Layout

| Expanded — Spatial Obsidian (Dark) | Expanded — Spatial Daylight Frost (Light) |
| :---: | :---: |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-dark.png" alt="Control Center Expanded — Dark" width="100%" /> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-light.png" alt="Control Center Expanded — Light" width="100%" /> |

| Compact Mode (Dark) | Compact Mode (Light) | Notification Center |
| :---: | :---: | :---: |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-compact-dark.png" alt="Compact Quick Settings — Dark" width="100%" /> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-compact-light.png" alt="Compact Quick Settings — Light" width="100%" /> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/notifications-light.png" alt="Notification Center — Light" width="100%" /> |

```
┌─────────────────────────────────────────────────────────────────────────┐
│ [▲] username  Titan Identity · Rise, Titan.         Tue, Dec 8  9:41 AM │
│                                                           [🔔]  [⚙]    │
├─────────────────────────────────┬───────────────────────────────────────┤
│ [ 📶 Wi-Fi        ] [ ᛒ BT    ] │  ∿ Titan Pulse       [ Power Saver ▾ ]│
│ [ ⚡ Power Profile] [ ☍ Share ] │    ~~~~~~~~ live waveform ~~~~~~~~    │
│ [ ☾ Dark Mode    ] [ 🛡 FW    ] │    CPU 13%   RAM 61%  GPU 0%  PWR 100%│
│ [ ⊘ DND          ] [ ✈ Airpl ] ├───────────────────────────────────────┤
│                                 │  ☍ Titan Share            [Refresh ↻] │
│  ☀ Display   ━━━━━━━━━━● 100%   │    [ This PC · Online ] [ Nearby ... ]│
│  🔊 Sound    ━━━━━━━━━●─  98%   ├───────────────────────────────────────┤
│                                 │  📅 Dec 2026    │ Today · Dec 8 [+Add]│
│  🎵 MPRIS Media Card            │  M T W T F S S  │ Events list         │
│     Track / Controls  ◀ ▶ ▶     │  1 2 3 4 5 6 7  │ ▲ ArchTitan OS      │
└─────────────────────────────────┴───────────────────────────────────────┘
```

---

## Core Capabilities

### 1. Left Column — Hardware Controls, Sliders & Media
- **NetworkManager D-Bus**: Real-time Wi-Fi connection status, SSID display, toggle, and inline network sub-drawer.
- **BlueZ D-Bus**: Bluetooth controller power state, connected device indicator, and device switcher.
- **Power Profile Tile**: Native async Qt D-Bus synchronization with `power-profiles-daemon` (`org.freedesktop.UPower.PowerProfiles` / `net.hadess.PowerProfiles` with `powerprofilesctl` fallback, live `PropertiesChanged` subscription, and automatic UI rollback if a switch fails).
- **Titan Share, Dark Mode, Firewall, Do Not Disturb & Airplane Mode**: One-click toggle pills with live state feedback.
- **Display & Sound Sliders**: Smooth hardware brightness (`brightnessctl`) and PipeWire/WirePlumber volume sliders with audio sink selector.
- **MPRIS Media Card**: Live album art, track metadata, and play/pause/skip controls for Spotify, browsers, and MPV.

### 2. Right Column — Titan Pulse, Titan Share & Calendar
- **Titan Pulse Telemetry Card**:
  - Live animated pulse waveform with real-time **CPU %**, **RAM %**, **GPU %**, and **Battery/Power %** readouts.
  - Inline **Power Profile dropdown** (`Power Saver` / `Balanced` / `Performance`) synced across Control Center, **ArchTitan Settings**, **Titan System Monitor**, and **Waybar**.
- **Titan Share Card**: Live local-PC status badge, nearby device scanner, and one-click refresh for peer-to-peer LAN transfers.
- **Interactive Calendar & Events Card**: Full monthly grid with today highlight, day selection, and inline `+ Add` / double-click daily event manager, anchored by the **ARCHTITAN OS** mark in the footer.

### 3. Single-Instance IPC Daemon & LayerShell Behavior
- Starts hidden at login via `titan-quicksettings --daemon` (managed by the ArchTitan shell session).
- Listens on `$XDG_RUNTIME_DIR/titan-quicksettings.sock` for zero-latency visibility toggling (`--toggle`, `--show`, `--hide`).
- Clicking outside the panel or pressing <kbd>Escape</kbd> immediately dismisses the overlay.

---

## Keybindings & Triggers

| Trigger | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>N</kbd> | Toggle Control Center (`titan-quicksettings --toggle`) |
| Waybar Control / Bell Icon | Click to toggle Control Center |
| Top-Right Hotzone Dwell | Edge dwell trigger via `titan-hotzones` |
| <kbd>Escape</kbd> / Click outside | Dismiss Control Center |

---

## Directory & File Locations

- **Source Code**: [`subsystems/titan-quicksettings/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-quicksettings) (theme bridge `qml/style/TitanTheme.qml` aliases live to `ArchTitan.TitanUI`)
- **Unified Shell Host**: [`subsystems/titan-shell/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-shell) (`/usr/local/bin/titan-shell`)
- **Branding Assets**: `subsystems/titan-quicksettings/qml/assets/archtitan-logo-full.png` & `archtitan-logo-mark.png`
- **Wrapper Shim**: `/usr/local/bin/titan-quicksettings` (forwards to `titan-shell`)
- **Toggle Helper**: `/usr/local/bin/titan-quicksettings-toggle`
- **Polkit Rule**: `/usr/share/polkit-1/rules.d/50-archtitan-power.rules`
