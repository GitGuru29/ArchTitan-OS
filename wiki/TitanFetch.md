<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# TitanFetch

**TitanFetch** is ArchTitan OS's native system information tool written in C++20 and Qt6. It replaces slow, subshell-heavy Bash scripts with a compiled, sub-millisecond sysfs/procfs reader supporting both a terminal CLI and a **Glassmorphic Technical HUD**.

---

## Modes of Operation

### 1. Terminal CLI Mode (`titanfetch`)

Executing `titanfetch` in Kitty or any terminal displays the ArchTitan emblem alongside core system metrics and an ANSI color palette swatch (also used automatically as a shell fallback when `fastfetch` is unavailable):

```
         ..::.           user@archtitan
       .::::::.          -------------------
      /::::::::\         OS          : ArchTitan OS x86_64
     /:::/  \:::\        Kernel      : 6.12-arch1-1
    /:::/ T  \:::\       Uptime      : 3 hours, 42 mins
   /:::/ ITA  \:::\      Packages    : 942 (pacman), 21 (tpac)
  /:::/ TITAN  \:::\     Shell       : fish / bash
 /:::/    AN    \:::\    WM          : Hyprland (Wayland)
/:::/____________\::::   Terminal    : Kitty
\:::\            /:::/   CPU         : AMD Ryzen 7 7840HS (16) @ 5.10GHz
 \:::\__________/:::/    GPU         : AMD Radeon 780M / NVIDIA RTX 4060
  \:::::::::::::::::/    Memory      : 4210MiB / 31920MiB (13%)
   \:::::::::::::::/     Disk        : 48GiB / 512GiB (BTRFS)
    \'""""""""""'/
      ARCHTITAN OS

  ███ ███ ███ ███ ███ ███ ███ ███
```

---

### 2. Glassmorphic Technical HUD Mode (`titanfetch --gui`)

Running `titanfetch --gui` launches a glassmorphic technical HUD featuring live hardware telemetry:

- **Glassmorphic Styling**: Translucent Obsidian-Indigo frosted glass layout styled with **Titan Design Language 3.0 (TDL 3.0)** via `TitanPalette.h` (live `~/.config/archtitan/theme.json` palette) and custom window controls.
- **Live THM Pressure Badge**: Real-time integration with `/run/archtitan/thm-state.json`, displaying the current pressure level (`NORMAL`, `MODERATE`, `HIGH`, `CRITICAL`).
- **Real CPU Per-Core Load Matrix**: Polls `/proc/stat` every 1 second to render per-core CPU usage bars and package temperature (°C).
- **Live Memory & Swap Gauges**: Live RAM and Swap gauges with active vs. cached memory breakdown.
- **Developer Toolchain Status**: Detects local toolchains (GCC/Clang, Rust/Cargo, Go, Node.js, Python 3, Docker Engine).
- **Interactive Action Bar**: Quick buttons to launch **ArchTitan Settings** (`archtitan-settings`), **THM Telemetry Metrics** (`titan-hwm metrics`), and **Copy Specs** to clipboard.

---

## Technical Architecture

```mermaid
flowchart LR
    subgraph Sysfs["Kernel Interfaces"]
        PROC["/proc/meminfo & /proc/cpuinfo"]
        SYS["/sys/class/thermal & /sys/class/drm"]
        STAT["/proc/stat & /proc/uptime"]
        THM_ST["/run/archtitan/thm-state.json"]
    end

    subgraph Core["TitanFetch Core Engine"]
        INF[SysInfo::fetch() Reader]
        DATA[(SysData Struct)]
    end

    subgraph Outputs["Presentation Layer"]
        CLI[cli.cpp - Terminal ANSI Output]
        GUI[gui.cpp - Glassmorphic Technical HUD]
    end

    PROC --> INF
    SYS --> INF
    STAT --> INF
    THM_ST --> GUI
    INF --> DATA
    DATA --> CLI
    DATA --> GUI
```

---

## Source Directory Structure

Located in [`titanfetch-src/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/titanfetch-src) in the repository root:

| File | Purpose |
| :--- | :--- |
| `main.cpp` | Entry point; parses `--gui` flag to launch Qt Application or CLI stream |
| `sysinfo.cpp` / `sysinfo.h` | Direct `/proc` and `/sys` parser with zero external subprocess calls |
| `cli.cpp` / `cli.h` | Formatted terminal output renderer with UTF-8 border padding |
| `gui.cpp` / `gui.h` | Qt6 Glassmorphic Technical HUD with live `/proc/stat` per-core telemetry |
| `CMakeLists.txt` | CMake build definition targeting `Qt6::Core`, `Qt6::Gui`, `Qt6::Widgets` |

---

## Building & Installing TitanFetch

```bash
cd titanfetch-src
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cp build/titanfetch /usr/bin/titanfetch
```

---

## Performance Comparison

| Metric | Neofetch (Bash) | Fastfetch (C) | **TitanFetch (C++/Qt6)** |
| :--- | :--- | :--- | :--- |
| **Execution Time** | ~280 ms | ~8 ms | **~4 ms (CLI mode)** |
| **Forked Subprocesses** | 25+ (`grep`, `awk`, `sed`) | 0 | **0** |
| **GUI Capability** | None | None | **Built-in Glassmorphic HUD (`--gui`)** |
| **OS Integration** | Generic | Generic | **ArchTitan THM & Toolchain aware** |
