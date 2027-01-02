# ArchTitan Power & Session Menu (`titan-powermenu`)

`titan-powermenu` is the native C++20 / Qt6 / LayerShellQt session and power management overlay for ArchTitan OS. Its look, motion, and interaction model mirror the shell's native Quickshell (`ii`) session screen.

## Features
- **Shell-Native Session Overlay**: Full-screen `Overlay` layer surface with `Ignore` exclusive zone, keyboard-exclusive focus while open, and a Material You scrim (`m3background` at 95% opacity in dark mode, 88% in light mode) over the blurred desktop.
  - Uses layer namespace `quickshell:session` so it inherits the compositor's native session layer rules (`blur`, `no_anim`, `ignore_alpha = 0`).
- **Live Material You Palette & Fonts**: Reads the shell's generated palette (`~/.local/state/quickshell/user/generated/colors.json`) and `~/.config/illogical-impulse/config.json` for fonts and task-manager command, with `QFileSystemWatcher` live reload when wallpaper colors change.
- **4×2 Action Grid**: Eight 120×120 Material Symbols buttons matching `SessionScreen.qml`:
  - Row 1: Lock (`lock`), Sleep (`dark_mode`), Logout (`logout`), Task Manager (`browse_activity`)
  - Row 2: Hibernate (`downloading`), Shutdown (`power_settings_new`), Reboot (`restart_alt`), Reboot to firmware settings (`settings_applications`)
  - Rest shape is rounded square (`radius: 30`); focus/hover/press morphs it into a circle (`radius: 60`) with `colPrimary` background and `m3onPrimary` icon, using Material 3 expressive bezier curves.
- **Tooltip Description Pill**: Centered pill below the grid (`inverse_surface` / `inverse_on_surface`, radius 17) with animated width showing the focused/hovered action label.
- **Matching Behavior**:
  - `Lock` focused on open; arrow keys follow the exact `KeyNavigation` graph from Quickshell's session screen.
  - <kbd>Enter</kbd> / <kbd>Return</kbd> / <kbd>Space</kbd>: Execute focused action (no extra confirmation step, matching the shell session menu).
  - <kbd>Esc</kbd> or click anywhere outside buttons: Dismiss immediately.
- **Shell-Identical Power Commands**: Lock runs `loginctl lock-session` (Quickshell's own lock screen rather than calling `hyprlock` directly); suspend, logout, poweroff, reboot, hibernate, firmware reboot, and task manager commands match Quickshell's `Session` service and config.
- **IPC Architecture**: Single resident instance listening on `$XDG_RUNTIME_DIR/titan-powermenu.sock` for instant toggle after first launch (stays resident hidden on close rather than respawning a new Qt process).

## CLI Usage
```bash
titan-powermenu             # Show power menu, or toggle running daemon via IPC
titan-powermenu --toggle    # Toggle power menu on/off
titan-powermenu --daemon    # Run in background daemon mode
titan-powermenu --lock      # Directly lock session
titan-powermenu --suspend   # Directly suspend
titan-powermenu --logout    # Directly logout
titan-powermenu --reboot    # Directly reboot
titan-powermenu --shutdown  # Directly power off
```

## Build & Install
```bash
SKIP_HOST_INSTALL=1 ./build.sh   # Build and stage into airootfs without touching host wrappers
./build.sh                       # Build and install to host as well
```
Binary installs to `/usr/local/bin/titan-powermenu` and `/usr/bin/titan-powermenu`.
