<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Wallpaper Picker

**Titan Wallpaper Picker** is the first-party visual wallpaper management suite in ArchTitan OS. It provides an instantaneous, fluid 3D Coverflow browser for switching desktop backgrounds, paired with a persistence daemon and seamless integration with **Titan Adaptive Wallpaper (TAW)**.

| Spatial Obsidian (Dark Mode) | Spatial Daylight Frost (Light Mode) |
| :---: | :---: |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/wallpaper-picker-dark.png" alt="Wallpaper Picker — Dark Mode" width="100%" /> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/wallpaper-picker-light.png" alt="Wallpaper Picker — Light Mode" width="100%" /> |

---

## Architecture & Workflow

```mermaid
sequenceDiagram
    participant User
    participant Key as Super + \
    participant Picker as titan-wallpaper-picker
    participant UI as titan-wallpaper-picker-ui (Qt6 / QML)
    participant Setter as titan-set-wallpaper
    participant Daemon as swww / hyprpaper
    participant Conf as ~/.config/archtitan/wallpaper.conf

    User->>Key: Press Super + \
    Key->>Picker: Invoke titan-wallpaper-picker
    Picker->>Picker: Scan /usr/share/backgrounds/archtitan & ~/.local/share/backgrounds
    Picker->>UI: Launch Qt6/QML thumbnail grid (or Rofi fallback)
    UI->>User: Display fluid visual gallery with live search
    User->>UI: Select wallpaper thumbnail
    UI->>Setter: titan-set-wallpaper <path>
    Setter->>Daemon: Load image with smooth cross-fade animation
    Setter->>Conf: Persist selected path to wallpaper.conf
```

The suite consists of four complementary utilities:

| Binary / Script | Role |
| :--- | :--- |
| **`titan-wallpaper-picker`** | Entrypoint bound to <kbd>Super</kbd> + <kbd>\\</kbd>. Scans wallpaper directories and launches the native UI. |
| **`titan-wallpaper-picker-ui`** | Native Qt6/QML selector styled with TDL glassmorphism and live thumbnail cards. |
| **`titan-set-wallpaper`** | Applies the selected wallpaper across monitors via `swww` / `hyprpaper`, persists the path, and notifies TAW. |
| **`titan-wallpaper-restore`** | Executed once on Hyprland startup (`exec-once`) to restore the active wallpaper seamlessly. |

---

## Keybindings

| Keybinding | Action | Command |
| :--- | :--- | :--- |
| <kbd>Super</kbd> + <kbd>\\</kbd> | Open Wallpaper Picker | `titan-wallpaper-picker` |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>\\</kbd> | Open Wallpaper Picker | `titan-wallpaper-picker` |

---

## Directory Hierarchy & Image Discovery

Scans the following locations for `.png`, `.jpg`, `.jpeg`, `.webp`, and `.gif` images (with bounded `sourceSize` decoding and `cache: false` backdrops to keep RAM footprint low):

1. **System Wallpapers & `tpac` Packs**: `/usr/share/backgrounds/archtitan/` (including optional `tpac -S titan-wallpapers-*` packs)
2. **User Wallpapers**: `~/.local/share/backgrounds/` (or `$XDG_DATA_HOME/backgrounds`)

---

## Persistence & Startup Restoration

1. `titan-set-wallpaper /path/to/image.png` writes the path to `~/.config/archtitan/wallpaper.conf`.
2. During Hyprland startup, `~/.config/hypr/hyprland.lua` runs `titan-wallpaper-restore`.
3. If no custom wallpaper is configured, it falls back to `/usr/share/backgrounds/archtitan/wallpaper.png`.

---

## Command-Line Usage & Source

```bash
# Launch the graphical wallpaper picker
titan-wallpaper-picker

# Set a specific image immediately
titan-set-wallpaper ~/Pictures/my-custom-wallpaper.png

# Re-apply the configured wallpaper (e.g. after monitor hotplug)
titan-wallpaper-restore
```

Source code: [`subsystems/titan-wallpaper-picker/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-wallpaper-picker) · See also: [Titan Adaptive Wallpaper](Titan-Adaptive-Wallpaper)
