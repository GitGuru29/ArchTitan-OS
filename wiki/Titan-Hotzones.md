<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Hotzones & Zone OSD

**Titan Hotzones** (`titan-hotzones`) is an intelligent pointer dwell-gesture daemon and Wayland LayerShell on-screen display (`titan-zone-osd`) designed for ArchTitan OS. It allows users to trigger system menus, monitor panels, and workspace actions simply by resting their mouse cursor at screen edges or corners.

---

## Architecture Overview

```mermaid
graph TD
    subgraph Pointer["Pointer Input & Compositor"]
        HYPR[Hyprland Compositor]
        SOCK_CMD["Hyprland Command Socket (/tmp/hypr/.../.socket.sock)"]
        SOCK_EVT["Hyprland Event Socket (.../.socket2.sock)"]
    end

    subgraph HotzonesDaemon["titan-hotzones Daemon"]
        POLL[Adaptive Socket Poller (5Hz - 30Hz)]
        FSM[Zone Dwell Finite State Machine]
        CONF[/etc/archtitan/hotzones.toml]
        IPC_SRV[QLocalServer: $XDG_RUNTIME_DIR/titan-hotzones.sock]
    end

    subgraph OSD["Visual Feedback Overlay"]
        ZONE_OSD[titan-zone-osd LayerShell Process]
        RING[Arc Progress Indicator & Zone Pills]
    end

    subgraph Actions["Dispatched Commands"]
        SYSMON[titan-sysmon --toggle]
        MENU[titan-menu --toggle]
        QUICK[titan-quicksettings --toggle]
        WS[Workspace Switchers]
    end

    HYPR --- SOCK_CMD
    HYPR --- SOCK_EVT
    SOCK_CMD --> POLL
    SOCK_EVT --> FSM
    CONF --> FSM
    POLL --> FSM
    FSM -->|Broadcast JSON| IPC_SRV
    IPC_SRV --> ZONE_OSD
    ZONE_OSD --> RING
    FSM -->|Dwell Elapsed| Actions
```

The subsystem consists of two lightweight C++/Qt6 binaries:

1. **`titan-hotzones`** — Background daemon that samples cursor positions, enforces dwell timings, tracks exclusion boxes, and dispatches configured commands.
2. **`titan-zone-osd`** — Full-screen, click-through (`LayerShellQt`) Wayland overlay providing real-time visual feedback with an expanding radial dwell ring.

---

## 7 Screen Dwell Zones

```
                       TOP EDGE
        +--[TL]-----(top-centre: omitted)-----[TR]--+
        |     corner   (Waybar occupies)    corner   |
  [LC]  ( )                                        ( )  [RC]
  left  |                                          |  right
 centre |                                          | centre
        +--[BL]--------[bottom-centre]--------[BR]--+
                     BOTTOM EDGE
```

| Zone Identifier | Location | Default Geometry | Default Action |
| :--- | :--- | :--- | :--- |
| **`top_left` (`TL`)** | Top-Left Corner | `32x32 px` square | Open **Titan Menu** (`titan-menu --toggle`) |
| **`top_right` (`TR`)** | Top-Right Corner | `32x32 px` square | Open **Titan Quick Settings / Control Center** (`titan-quicksettings --toggle`) |
| **`left_centre` (`LC`)** | Left Edge Midpoint | `8x160 px` vertical pill | Toggle **Titan System Monitor** (`titan-sysmon --toggle`) |
| **`right_centre` (`RC`)** | Right Edge Midpoint | `8x160 px` vertical pill | Toggle **Titan Media HUD** (`titan-media-hud --toggle`) |
| **`bottom_left` (`BL`)** | Bottom-Left Corner | `32x32 px` square | Switch to Workspace 1 |
| **`bottom_centre` (`BC`)** | Bottom Edge Midpoint | `160x8 px` horizontal pill | Toggle **Titan Workspace HUD** (`titan-workspace-hud --toggle`) |
| **`bottom_right` (`BR`)** | Bottom-Right Corner | `32x32 px` square | Toggle Scratchpad / Special Workspace |

> **Note:** The **top-centre** zone is intentionally omitted because Waybar occupies the top screen edge.

---

## Activation State Machine & Hysteresis

```
 IDLE --pointer enters zone--> ARMED --dwell_ms elapsed--> FIRE
   ^                              |                          |
   |  pointer leaves before dwell  |                       LOCKED
   +------------------------------+                          |
   +-- pointer leaves exclusion box (then cooldown_ms) -------+
```

1. **Idle**: Polling runs at low power (~5 Hz).
2. **Armed**: Polling accelerates to 30 Hz, the dwell timer starts (`250 ms` default), and `titan-zone-osd` renders the filling radial ring.
3. **Fire**: After `dwell_ms` elapses, the configured command executes.
4. **Locked & Exclusion Box**: Cursor must travel past the exclusion box (`60 px` inward) to re-arm, preventing repeat triggers when resting at an edge.
5. **Cooldown**: Optional `cooldown_ms` (`350 ms` default) avoids accidental double triggers.

---

## Hyprland IPC & Fullscreen Inhibition

- **Command Socket (`.socket.sock`)**: Direct `j/cursorpos` queries with zero `hyprctl` subprocess spawns.
- **Event Socket (`.socket2.sock`)**: Subscribes to `workspace>>`, `activespecial>>`, and `focusedmon>>` for hotplug and fullscreen awareness.
- **Inhibition**: Automatically suspends when a fullscreen app is active or focused window class matches `ignore_classes` (games, VMs, video players).

---

## Configuration (`hotzones.toml`)

Resolved in order: `$TITAN_HOTZONES_CONFIG` → `/etc/archtitan/hotzones.toml` → `~/.config/archtitan/hotzones.toml`.

```toml
[general]
dwell_ms = 250
cooldown_ms = 350
exclusion_box = 60
corner_size = 32
edge_thickness = 8
edge_length = 160
ignore_classes = ["steam_app_.*", "gamescope", "qemu-system-.*"]

[zones.top_left]
enabled = true
command = "titan-menu --toggle"
label = "ArchTitan Menu"

[zones.left_centre]
enabled = true
command = "titan-sysmon --toggle"
label = "System Monitor"

[zones.top_right]
enabled = true
command = "titan-quicksettings --toggle"
label = "Control Center"

[zones.bottom_centre]
enabled = true
command = "titan-workspace-hud --toggle"
label = "Workspaces"
```

---

## Diagnostic Commands & Source

```bash
titan-hotzones --check              # Print active config and bounding boxes
titan-hotzones --zones              # Probe monitors and active zone hit
titan-hotzones --zones --at 0,540   # Test an arbitrary (x, y) coordinate
titan-hotzones --verbose            # Run daemon verbosely in foreground
```

Source code: [`subsystems/titan-hotzones/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-hotzones)
