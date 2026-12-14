<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Media HUD

**Titan Media HUD** (`titan-media-hud`, hosted inside the unified `titan-shell` daemon) is ArchTitan OS's native desktop media control, hardware telemetry, and session overlay system. Built in Qt6/QML on **Titan Design Language 3.0 (TDL 3.0)** (`ArchTitan.TitanUI`), it brings a modern "Dynamic Island" interactive media controls panel to the Wayland desktop, seamlessly integrated with the top Waybar status panel.

---

## System Overview

Titan Media HUD consists of interconnected overlays and telemetry providers:

1. **Titan Media HUD Overlay (`titan-media-hud`)**:
   - Dynamic Island style expandable QML widget toggled on <kbd>Super</kbd> + <kbd>M</kbd> or by clicking the Waybar center capsule.
   - Provides MPRIS D-Bus playback controls (play/pause, skip, album art, seeker, volume slider).
   - Displays live audio tracks, active power profile status, and system context alerts.

2. **Waybar Center Module Capsule**:
   - Click-to-expand trigger embedded in the center of the Waybar top panel with live track title and reactive aurora styling when media is playing.

3. **Titan Hardware GPU Telemetry (`titan-hud-gpu`)**:
   - Telemetry collector for GPU VRAM usage, core clocks, temperature, and utilization.

4. **Titan Context Telemetry (`titan-hud-context`)**:
   - Gathers workspace focus, active window title, and THM state for display inside the HUD.

5. **Titan Power Menu (`titan-powermenu`)**:
   - Custom Qt6/QML glass session dialog offering Lock, Logout, Suspend, Reboot, and Shutdown actions (<kbd>Super</kbd> + <kbd>Escape</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd>).

---

## Dynamic Island Architecture

```mermaid
flowchart TD
    subgraph Waybar["Waybar Top Panel"]
        CAP["Center Capsule Module"]
    end

    subgraph Signals["System Data Sources"]
        MPRIS["MPRIS D-Bus (Spotify, mpv, browsers)"]
        THM_ST["/run/archtitan/thm-state.json"]
        GPU_MON["titan-hud-gpu (sysfs / nvidia-smi / amdgpu)"]
        CTX_MON["titan-hud-context"]
    end

    subgraph HUD["Titan Media HUD Engine"]
        IPC["ipcserver.h IPC Listener"]
        CTRL["mediaislandcontroller.h Controller"]
        QML["QML Dynamic Island Overlay"]
    end

    CAP -->|Click Trigger| IPC
    MPRIS --> CTRL
    THM_ST --> CTX_MON
    GPU_MON --> CTRL
    CTX_MON --> CTRL
    CTRL --> QML
```

---

## Subsystem Source & Layout

Located at [`subsystems/titan-media-hud/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-media-hud):

```
subsystems/titan-media-hud/
├── src/
│   ├── ipcserver.h / ipcserver.cpp       ← IPC Unix socket listener
│   ├── mediaislandcontroller.h / .cpp    ← Dynamic Island controller
│   ├── main.cpp                          ← Qt/QML entry point
│   └── qml/                              ← Dynamic Island QML interface files
├── tests/                                ← Component unit tests
├── docs/                                 ← HUD design documentation
└── README.md                             ← Build & installation guide
```

---

## System Helpers & Executables

| Executable / Helper | Purpose | Location |
| :--- | :--- | :--- |
| `titan-media-hud` | Core QML Dynamic Island overlay daemon | `/usr/local/bin/titan-media-hud` |
| `titan-hud-gpu` | GPU telemetry gathering script | `/usr/local/bin/titan-hud-gpu` |
| `titan-hud-context` | System context & THM state reader | `/usr/local/bin/titan-hud-context` |
| `titan-powermenu` | Session power menu overlay | `/usr/local/bin/titan-powermenu` |

---

## Building & Installing

Media HUD QML resources are bundled directly into the unified `titan-shell` daemon:

```bash
./subsystems/titan-shell/build.sh
```
