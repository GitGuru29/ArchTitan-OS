<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Tour v2 (`titan-tour`)

**Titan Tour v2** is ArchTitan OS's first-party, cinematic onboarding and interactive virtual tour application. Built with **C++20, Qt6 Quick, and LayerShellQt**, it welcomes new users upon initial login, introducing the **Titan Design Language (TDL)**, keybindings, pointer hotzones, power profile switching, and the ArchTitan ecosystem through an interactive **Liquid Glass 3-island Bento stage**.

---

## Overview & Architecture

```mermaid
graph TD
    subgraph LayerShell["Wayland Layer-Shell Overlay (titan-tour)"]
        HDR["TourHeader.qml (Category Breadcrumbs & Step Pills)"]
        STAGE["3-Island Liquid Glass Bento Stage"]
        FTR["TourFooter.qml (Navigation, Keybind Indicators, Finish)"]
    end

    subgraph Slides["Interactive Stage Modules"]
        S1["SlideWelcome (Design Philosophy & Identity)"]
        S2["SlideControlCenter (Control Center, Titan Pulse & Waybar)"]
        S3["SlideHardware (THM v3.11 & System Monitor)"]
        S4["SlideKeybinds (Hyprland Workspaces & Hotzones)"]
        S5["SlideEcosystem (tpac, ArchTitan Settings, TitanFetch & Sandbox)"]
        S6["SlideLaunch (Finish & Workspace Initialization)"]
    end

    STAGE --> S1
    STAGE --> S2
    STAGE --> S3
    STAGE --> S4
    STAGE --> S5
    STAGE --> S6
```

---

## Interactive Stages & Slides

1. **Welcome Stage (`SlideWelcome.qml`)**:
   - Introduces ArchTitan's core philosophy and unified **ARCHTITAN OS** Liquid Glass identity.

2. **Control Center & Navigation (`SlideControlCenter.qml`)**:
   - Walks through **Titan Quick Settings / Control Center** (<kbd>Super</kbd> + <kbd>N</kbd>), **Titan Pulse**, and the pill-based Waybar panel.
   - Demonstrates live Wi-Fi, Bluetooth, Audio, and D-Bus Power Profile switching.

3. **Hardware Orchestration (`SlideHardware.qml`)**:
   - Showcases the autonomous **Titan Hardware Manager (`titan-hwm`)** and real-time telemetry streaming into **Titan System Monitor** (`titan-sysmon`).

4. **Keybindings & Gestures (`SlideKeybinds.qml`)**:
   - Interactive cheatsheet for Hyprland tiling, workspaces (<kbd>Super</kbd> + <kbd>1..9</kbd>), 1:1 touchpad swipes, and pointer hotzone edge dwells.

5. **Subsystem Ecosystem (`SlideEcosystem.qml`)**:
   - Highlights first-party tooling: **Titan Package Manager (`tpac` / `tpac-tui`)**, **ArchTitan Settings**, **TitanFetch**, **TitanFocus**, and **Titan Sandbox**.

6. **Launch Stage (`SlideLaunch.qml`)**:
   - Writes the completion sentinel to `~/.config/archtitan/tour_done` and transitions directly into the Hyprland desktop.

---

## First-Run Trigger & Persistence

- **Autostart Trigger**: Configured in `/etc/skel/.config/hypr/hyprland.lua`. On initial login, if `~/.config/archtitan/tour_done` is absent, `titan-tour` launches automatically.
- **Manual Launch**: Press <kbd>Super</kbd> + <kbd>F1</kbd> or run:
  ```bash
  titan-tour
  titan-tour --force
  ```
- **CLI Flags**:
  - `--step <index>`: Jump directly to a specific slide (0 to 5).
  - `--test`: Run in a test window without saving the completion flag.

---

## File & Binary Locations

- **Source Code**: [`subsystems/titan-tour/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-tour)
- **Binary**: `/usr/local/bin/titan-tour`
- **Completion Flag**: `~/.config/archtitan/tour_done`
