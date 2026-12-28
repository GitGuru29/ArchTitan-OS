<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# ArchTitan Settings

**ArchTitan Settings** (`archtitan-settings` / `titan-settings`) is ArchTitan OS's first-party system control center. Developed in C++/Qt6 with **Titan Design Language 3.0 (TDL 3.0)** Obsidian-Indigo Liquid Glass surfaces (matching Control Center) and shared `ArchTitan.TitanUI` primitives, it provides a centralized graphical interface to configure display settings, Hyprland behavior, power profiles, audio, networking, themes (including GTK3/GTK4 & Qt6/Qt5 sync), Titan Adaptive Wallpaper, Titan Share, and system updates.

---

## Key Features

- **TDL 3.0 Liquid Glass UI & Low-RAM Architecture**: Frameless Obsidian-Indigo glass window shell with 1px specular rim and ambient top aura, frosted bento `SettingsCard`s, luminous gradient sliders, shared `ArchTitan.TitanUI` `TitanButton`, and RAM-hardened virtualized `ListView` + `sourceSize` wallpaper thumbnail grids.
- **Live Power Profile Manager**: Synchronizes startup and live state directly with `power-profiles-daemon` over system D-Bus (`org.freedesktop.UPower.PowerProfiles` / `net.hadess.PowerProfiles` with automatic rollback on failure), staying instantly in sync with **Titan Quick Settings / Titan Pulse**, **Titan System Monitor**, **Waybar**, and the <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> hotkey (`titan-cycle-power`).
- **Hyprland & Display Configuration**: Adjust monitor resolution, refresh rate, scaling, brightness, Night Light (`wlsunset` / `hyprsunset`), window gaps, borders, animations, and rounded corners.
- **Appearance, Unified GTK/Qt Sync & Adaptive Wallpaper**: Switch between **ArchTitan Signature (TDL 3.0)**, Catppuccin Mocha/Latte, and curated theme presets, adjust live `glassOpacity`, toggle **Titan Adaptive Wallpaper (TAW)**, and automatically propagate palettes to GTK3 (`adw-gtk-theme`), GTK4/Libadwaita, Qt6 (`qt6ct`), and Qt5 (`qt5ct`) via `titan-theme`.
- **Audio & Network**: PipeWire/WirePlumber output/input controls, NetworkManager Wi-Fi management, and BlueZ Bluetooth pairing.
- **Titan Share & Security**: Monitors `/run/titanshare/titanshare-pin.json` for pairing prompts, inspects **Titan Sandbox** status, and manages firewall/autolock settings.
- **System Updates & Maintenance**: Run `pacman` and `tpac` (`titanpkg`) updates, inspect sandbox logs, and maintain package caches.

---

## System Integration

```mermaid
flowchart TD
    subgraph UI["ArchTitan Settings GUI"]
        GUI["archtitan-settings"]
    end

    subgraph Controls["Config & Daemon Triggers"]
        PPD["power-profiles-daemon (System D-Bus)"]
        HYPR_CONF["~/.config/hypr/hyprland.lua & .conf"]
        TAW["~/.config/archtitan/theme.json & TAW"]
        SHARE["/run/titanshare/titanshare-pin.json"]
        PM["pacman / tpac backend"]
    end

    GUI <-->|Live Power Profile Sync| PPD
    GUI -->|Update Rules| HYPR_CONF
    GUI -->|Apply Palette / TAW| TAW
    SHARE -.->|QFileSystemWatcher| GUI
    GUI -->|Package Upgrades| PM
```

---

## Executable Locations & Files

| Path | Description |
| :--- | :--- |
| `/usr/local/bin/archtitan-settings` | Primary compiled Qt6 binary |
| `/usr/local/bin/titan-settings` | Symlink helper for CLI/launcher calls |
| `/usr/local/bin/titan-cycle-power` | Hardware-aware power profile cycling script (`Super + Shift + P`) |
| `/usr/share/polkit-1/rules.d/50-archtitan-power.rules` | Wayland polkit authorization rule for seamless power profile switching |
| `/usr/share/applications/archtitan-settings.desktop` | Desktop menu entry |
| `/usr/share/icons/hicolor/scalable/apps/archtitan-settings.svg` | App icon |

---

## Launching ArchTitan Settings

- **Keyboard Shortcut**: Press <kbd>Super</kbd> + <kbd>,</kbd>.
- **From Control Center**: Click the gear icon in the top-right header of **Titan Quick Settings** (<kbd>Super</kbd> + <kbd>N</kbd>).
- **From Spotlight / Menu**: Search for **ArchTitan Settings**.
- **From Terminal**:
  ```bash
  titan-settings
  ```

---

## Source & Local Build

Source files live in [`archtitan-settings/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/archtitan-settings) in the repository root.

```bash
cd archtitan-settings
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cp build/archtitan-settings /usr/local/bin/archtitan-settings
```
