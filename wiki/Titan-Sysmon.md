<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan System Monitor (`titan-sysmon`)

The **ArchTitan System Monitor** (`titan-sysmon`, hosted inside the unified `titan-shell` daemon) is a first-party, hardware-accelerated telemetry overlay built with C++20 and Qt6 Quick / LayerShellQt on **TDL 3.0** (`ArchTitan.TitanUI`). Designed for developer workstations and real-time hardware inspection, it delivers 1 Hz live gauges, sparkline trends, THM workload telemetry, shared `SegmentedTabs` / `EmptyState` views, and a live D-Bus Power Profile badge — with **0% idle CPU usage** when hidden.

Triggered via **<kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd>**, **`titan-sysmon --toggle`**, **left-center screen edge hotzone dwell**, Waybar telemetry clicks, or **Titan Menu** (*Panels › System monitor*).

---

## Architecture & Data Sources

```mermaid
graph TD
    subgraph Kernel["Kernel & System Telemetry"]
        CPU_STAT["/proc/stat & /proc/cpuinfo (CPU Usage & Freq)"]
        MEM_STAT["/proc/meminfo & /proc/pressure/memory (RAM & PSI)"]
        DISK_STAT["/proc/diskstats & statvfs (Storage I/O & Capacity)"]
        HWMON["/sys/class/hwmon/* (Thermals: k10temp, coretemp, zenpower)"]
        DRM["DRM sysfs / Async nvidia-smi (AMD, Intel, NVIDIA GPU)"]
        PPD["power-profiles-daemon (System D-Bus Power Profile)"]
    end

    subgraph Daemon["Titan Hardware Manager"]
        THM_STATE["/run/archtitan/thm-state.json (Workloads, Pressure, Slices)"]
    end

    subgraph Controller["SysmonController (C++20, Visibility-Gated 1Hz Tick)"]
        GATE["setPanelVisible(bool) -> Pauses Timers When Hidden (0% Idle CPU)"]
        PARSER["Non-Blocking Sysfs/Proc + Async QProcess GPU Collectors"]
        SPARK["Normalized History Ring Buffers (60s Sparklines)"]
    end

    subgraph UI["Qt6 Quick Layer-Shell Overlay"]
        QML["SystemMonitorWindow.qml (450px Glassmorphic Sidebar)"]
    end

    CPU_STAT --> PARSER
    MEM_STAT --> PARSER
    DISK_STAT --> PARSER
    HWMON --> PARSER
    DRM --> PARSER
    PPD --> PARSER
    THM_STATE --> PARSER
    GATE --> PARSER
    PARSER --> SPARK
    SPARK --> QML
```

---

## Monitored Telemetry & Key Enhancements

### 1. Zero-Overhead Idle Pause & Async Polling
- **Visibility-Gated Sampling (`setPanelVisible`)**: All 1 Hz hardware polling timers pause automatically whenever the sidebar is hidden and resume immediately on toggle, keeping background CPU overhead at **0%**.
- **100% Async GPU Collection**: NVIDIA telemetry (`nvidia-smi`) executes asynchronously via non-blocking `QProcess` signals (never blocking the QML render thread), alongside direct AMD/Intel DRM sysfs reads.

### 2. Live D-Bus Power Profile Badge
- Header badge subscribes directly to `org.freedesktop.UPower.PowerProfiles` / `net.hadess.PowerProfiles` on system D-Bus (with `powerprofilesctl` fallback), displaying the true active OS power profile (**Power Saver**, **Balanced**, or **Performance**) in real time — staying 100% synchronized with **Control Center / Titan Pulse**, **ArchTitan Settings**, and **Waybar**.

### 3. CPU, Memory & PSI Pressure
- Total and per-core CPU utilization, live `cpufreq` clocks, load averages, and 60-second CPU sparkline.
- RAM & Swap gauges plus Linux **PSI** (`some` / `full`) memory stall badges (`NORMAL`, `MODERATE`, `CRITICAL`) and 60-second memory trend sparkline.

### 4. Thermals & THM Workload Telemetry
- Auto-discovers `/sys/class/hwmon/*` sensors (`k10temp`, `zenpower`, `coretemp`, `acpitz`, and discrete GPUs).
- Streams live workload classifications, process counts (`1 proc` / `N procs`), workspace mappings (`ws N`, `headless`, `special`), and resident memory from `/run/archtitan/thm-state.json`.

---

## Layer-Shell Overlay Behavior & UI Architecture

- **Precision Geometry**: Fixed 450px width (`qMax(420, width)`) with smooth `QQC2.ScrollBar.vertical` scrolling for expanded workload lists.
- **Proportional Hero Gauges**: Three GPU-accelerated `TitanArcItem` gauge rings (CPU, RAM, thermals) sharing balanced row geometry.
- **Positioning**: Anchored to **Left**, **Top**, and **Bottom** margins (`LayerShellQt::Window::AnchorLeft | AnchorTop | AnchorBottom`).
- **Compositor Blur**: TDL 3.0 Obsidian-Indigo Liquid Glass backdrop (`Tokens.qml` → `ArchTitan.TitanUI`) with `ignore_alpha 0.05` Hyprland layer rule.
- **Click-Away Dismiss**: Clicking outside the drawer or pressing <kbd>Escape</kbd> closes the panel cleanly.

---

## CLI & Daemon Interface

```bash
# Start hidden daemon on login
titan-sysmon --daemon

# Toggle overlay visibility
titan-sysmon --toggle

# Explicit control
titan-sysmon --show
titan-sysmon --hide
```

---

## Directory & File Locations

- **Source Code**: [`subsystems/titan-sysmon/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-sysmon)
- **Unified Shell Host**: [`subsystems/titan-shell/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-shell) (`/usr/local/bin/titan-shell`)
- **Wrapper Shim**: `/usr/local/bin/titan-sysmon` (forwards to `titan-shell`)
- **Permissions**: `0:0:755` (in `profiledef.sh`)
