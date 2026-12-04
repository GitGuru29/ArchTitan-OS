#  ArchTitan OS

[![Arch Linux](https://img.shields.io/badge/Base-Arch%20Linux-1793D1?logo=arch-linux&logoColor=white)](https://archlinux.org/)
[![Compositor](https://img.shields.io/badge/Compositor-Hyprland%20(Wayland)-00C8FF?logo=wayland&logoColor=white)](https://hyprland.org/)
[![UI Framework](https://img.shields.io/badge/GUI-Qt6%20%2F%20QML-41CD52?logo=qt&logoColor=white)](https://www.qt.io/)
[![Theme](https://img.shields.io/badge/Theme-Catppuccin%20Mocha-cba6f7)](https://github.com/catppuccin/catppuccin)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
[![THM License](https://img.shields.io/badge/THM_License-AGPLv3%2B%20%2F%20GPLv3%2B-orange.svg)](titan-hwm-v3/LICENSE.md)

ArchTitan is a custom, high-performance Linux distribution built on top of Arch Linux. Designed around the modern Wayland ecosystem, it offers a deeply integrated, aesthetically pleasing, and resource-efficient environment tailored for power users, developers, and enthusiasts.

---

##  Core Philosophy

ArchTitan embraces the Unix philosophy while providing a cohesive, pre-configured premium experience out of the box.

- **Wayland Native:** Powered by the **Hyprland** dynamic tiling window manager with fluid animations, 1:1 touchpad relative workspace gestures, pointer hotzones, and responsive window rules.
- **Resource Aware:** Features custom daemons like the **Titan Hardware Manager (THM v3.11)** — a workload-aware resource orchestration engine built on Hyprland IPC context — and **Titan System Monitor (`titan-sysmon`)** for live telemetry streaming.
- **Aesthetic First:** Deeply integrated **Catppuccin Mocha** dark theme and unified **Titan Design Language (TDL)** across all UI elements, terminals, browsers, overlays, and custom tools.
- **Privacy & Security Focused:** Process sandboxing via Linux namespaces & seccomp-bpf, plus native ad & tracker blocking in Titan Browser.
- **System Safety:** Automated BTRFS pre-transaction snapshots before `pacman` updates with bootable subvolume rollback entries in GRUB, alongside **ArchTitan Guard** display manager integrity protection.
- **Developer Ready:** Ships with modern CLI utilities, an optimized `fish` + `starship` shell experience, PipeWire audio, and Qt6 development toolchains.

---

##  Design System (Titan Design Language)

Every surface shares a single design system — the **Titan Design Language (TDL)** — living in [`titan-ui/`](titan-ui/README.md): Catppuccin Mocha surfaces, Samsung One UI 9.0 geometry, a wallpaper-adaptive accent, and a full component set (`TitanButton`, `TitanCard`, `TitanToggleTile`, `TitanSpinner`, `TitanEmptyState`, `TitanErrorState`, …).

- **One source of truth:** QML apps import `ArchTitan.TitanUI`; Qt Widgets apps use the header-only `TitanPalette.h`. Hardcoded colour literals are disallowed outside the token set.
- **Enforced in CI:** palette lint, C++/QML token parity, config-tree drift and WCAG 2.1 contrast checks — plus a self-test proving each guard fails on drift — run on every change (`.github/workflows/ui-consistency.yml`).
- **Preview:** `cd titan-ui && ./build.sh && QML_IMPORT_PATH=build/qml ./build/titan-ui-gallery`.

---

##  System Architecture

ArchTitan bridges the gap between the modern Wayland compositor, custom middleware, and low-level Linux kernel subsystems:

```mermaid
graph TD
    subgraph "User Space (Wayland & UI)"
        H[Hyprland Compositor<br>IPC context stream]
        W[Waybar Status Panel]
        MH[Titan Media HUD<br>Dynamic Island Overlay]
        QS[Titan Quick Settings<br>Slide-in Control Drawer]
        SM[Titan System Monitor<br>LayerShell Telemetry HUD]
        HZ[Titan Hotzones & Zone OSD<br>Edge Dwell Gestures]
        R[Rofi App Launcher]
        K[Kitty Terminal]
    end

    subgraph "Core ArchTitan Applications & Tooling"
        TB[Titan Browser<br>Qt6 WebEngine + Adblock]
        TS_APP[ArchTitan Settings<br>Unified Qt6 Control Center]
        TF[TitanFetch<br>Glassmorphic Technical HUD]
        TDL[Titan Design System<br>ArchTitan.TitanUI / Qt6]
        TSD[Titan Sandbox<br>Namespace Isolation]
        THM[Titan Hardware Manager<br>Workload-Aware Orchestration]
        BTRFS[BTRFS Snapshot Hook<br>Pacman Pre-Update Safety]
        GUARD[ArchTitan Guard<br>Integrity & DM Enforcer]
    end

    subgraph "Kernel & System Subsystems"
        CG[cgroups v2 & Scheduler<br>CPU + Memory planes]
        SEC[seccomp-bpf & Namespaces]
        PM[Power Management / ACPI]
        PW[PipeWire Audio / WirePlumber]
        NM[NetworkManager & Wi-Fi]
        DB[D-Bus IPC Bus]
    end

    %% User Space Connections
    H --- W
    H --- MH
    H --- QS
    H --- SM
    H --- HZ
    H --- R
    H --- K
    H -.->|Workspace / window context| THM
    HZ -.->|Edge Dwell Toggle| SM
    
    %% Tooling Interactions
    TB -.->|MPRIS Metadata| MH
    MH -.->|D-Bus Control| PW
    QS -.->|D-Bus Control| NM
    QS -.->|D-Bus Control| PW
    TS_APP -.->|Configures| NM
    TS_APP -.->|Manages Profiles| PM
    TSD ==>|Enforces Policies| SEC
    TF -.->|Reads Telemetry| CG
    SM -.->|Live Telemetry Socket| THM
    THM ==>|Enforces Resource Limits| CG
    THM -.->|Coordinates| DB
    THM -.->|Controls Governor| PM
    BTRFS -.->|Creates Snapshots| CG
    GUARD -.->|Locks Greeter/DM| DB
```


ArchTitan provides a suite of native C++ and Qt6 applications built specifically for the OS:

### 1.  Titan Hardware Manager (`titan-hwm` v3.11)
* **Lead:** `@GitGuru29` | **Location:** `titan-hwm-v3/` & `subsystems/titan-hwm/`
* **Direction:** “Titan Hardware Manager — Workload-Aware Resource Orchestration Engine.” The kernel keeps low-level scheduling; THM supplies intent, context, reservations, and guardrails. Hyprland IPC is the primary live context provider — no parallel context source.
* High-performance C++17 daemon/core/CLI running at 5 Hz as `titan-hwm.service` with `archtitan.slice` cgroup v2 delegation (`OOMScoreAdjust=-1000`). The empirical `bench_cpu_headroom` harness is the only C++20 target.
* Routes classified workloads across `archtitan-active.slice`, `archtitan-latency.slice`, `archtitan-background.slice`, and `archtitan-frozen.slice` using multi-signal fusion classification (process ancestry to depth 3, Hyprland window/workspace focus, CWD project signatures, cmdline drift, and execution observation).
* **Context:** a bounded 30-second recent-focus window keeps a just-left workspace foreground, so fast workspace switches no longer cause immediate downgrades; protection expires cleanly. v3.9 binds the Hyprland `active_window_class` / `active_window_title` to the matching workload **root** (class is authority, title alone never binds), exports both in telemetry, and shows them in `titan-hwm status`.
* **CPU plane:** PSI + loadavg + `cpu.stat` + thermal drive `cpu.weight`, `cpu.max`, `cpu.idle`, SMT-aware `cpuset`, governor hints, input boost, and **stall-aware bandwidth loaning** (idle reservation capacity is lent to bulk work only after a quiet streak, and reclaimed immediately on input, PSI stalls, or foreground load). `archtitan-latency.slice` is never capped or idled. **HC-CPU-1:** CPU pressure can change scheduling, never process lifetime — no kill, stop, or freeze.
* **Memory plane:** real `memory.high` / `memory.low` wiring, fail-closed enforcement gate, unified `pidfd` reclaim signaling with `posix_spawn()` helper execution, browser-safe cgroup freezing, protected-daemon immunity, and orphan thaw sweep. Destructive automatic reclaim stays off unless `THM_ALLOW_DESTRUCTIVE_RECLAIM=1` is explicitly set.
* **Dependency graph (v3.10):** workload roots are linked to LSP/build children, shared-project processes, and ancestry; an active dependent blocks reclaim of its root even when no PID is shared.
* **I/O pressure (v3.11):** I/O PSI and cgroup `io.stat` drive `io.weight` on bulk slices; `io.max` is opt-in, device-scoped, and floored so throttled work still progresses. HC-IO-1 forbids kill/stop/freeze from the I/O plane; latency/protected work is never throttled.
* **Validated:** 58/58 unit tests, 8/8 CPU headroom scorecard, real cgroup RAM-pressure benchmark PASS (`high=18`, `oom_kill=0`), a live QEMU cgroup I/O-priority A/B, an interleaved daemon tick-cost A/B, and a 1-hour host-NVMe soak PASS at an 80 MiB/s per-direction fio cap.
* **Next items:** end-to-end THM memory-pressure benchmark, `systemd-oomd` coexistence audit, a quiet-host QEMU compile A/B, a host I/O-priority A/B with contending foreground work, and a full 7-hour host-NVMe soak on a cooler host. The GPU plane remains out of scope.

#### Current THM validation snapshot (v3.11)

| Check | Result |
| :--- | :--- |
| Unit suite (`./build/thm_test_runner`) | **58/58 PASSED** (TC-44 throttled slice, TC-45 build freeze guard, TC-46 bandwidth loan, TC-47 window binding, TC-48 dependency graph, TC-49 graph-guarded reclaim, TC-50–TC-57 I/O plane, TC-58 comm-space thaw) |
| CPU headroom A/B (`bench_cpu_headroom --compare`) | **8/8 scorecard**, HC-CPU-1 workers 2/2 alive in both runs |
| Latency (latest run) | deadline misses **26.7% → 2.5%**; wake-up p99 **34.5 ms → 6.8 ms** |
| Background work | **89.3%** throughput retained while `cpu.max` is actively throttling |
| Daemon RSS (local dry-run) | **4.7 MB**, still under the 6 MB budget |
| Daemon tick cost (30-tick A/B) | **−3.6%** CPU, `/proc refresh` **26.7 → 24.9 ms/tick**, 10/10 paired runs faster |
| Real RAM pressure (`bench_memory_pressure.sh`) | `memory.high=96 MiB`, `memory.low=32 MiB`, `high=18`, `oom_kill=0` — **PASS** |
| I/O priority A/B (QEMU guest, direct I/O) | foreground 123 → **146 MB/s** with weight-only policy; **170 MB/s** with opt-in `io.max` and BG capped at 21.0 MB/s |
| Host NVMe soak (1h at 80 MiB/s per direction) | **PASS** — 281.25 GiB write / 248.91 GiB read; host max **41.0°C**; NVMe max **66°C**; no abort or guardrail violations |
| Safety | CPU pressure never kills/stops/freezes; destructive reclaim opt-in only |

Detailed reports live in [`titan-hwm-v3/docs/benchmark-results/`](titan-hwm-v3/docs/benchmark-results/). The full v3 progress/roadmap rollup is [`THM_V3_STATUS_AND_ROADMAP.md`](titan-hwm-v3/docs/THM_V3_STATUS_AND_ROADMAP.md).

A real-enforcement live-USB kit is also available for the bootable pen:
[`scripts/thm-live-usb-prepare.sh`](scripts/thm-live-usb-prepare.sh) builds and
stages the current daemon to a writable location on the pen, and the bundled
`thm-live-usb-run.sh` runs it from the booted ArchTitan pen with destructive
reclaim and `io.max` forced off. Instructions are in
[`LIVE_USB_REAL_RUN.md`](titan-hwm-v3/docs/LIVE_USB_REAL_RUN.md). A QEMU rehearsal and a physical pen run both passed on 2026-11-30: 60 ticks, clean exit, burners moved to `archtitan-background.slice` (`cpu.max=max 25000` is a 25 ms CFS period, not a hard cap), latency/frozen/`io.max` guardrails clean, and evidence archive written. See
[`2026-11-30-v3.11-live-usb-qemu-real-enforcement.md`](titan-hwm-v3/docs/benchmark-results/2026-11-30-v3.11-live-usb-qemu-real-enforcement.md) and
[`2026-11-30-v3.11-physical-live-pen-real-enforcement.md`](titan-hwm-v3/docs/benchmark-results/2026-11-30-v3.11-physical-live-pen-real-enforcement.md).

A host-NVMe soak harness lives at
[`thm_nvme_soak.sh`](titan-hwm-v3/benchmarks/thm_nvme_soak.sh) with documentation
in [`NVME_SOAK_TEST.md`](titan-hwm-v3/docs/NVME_SOAK_TEST.md). A 1-hour host run
passed on 2026-12-02 at an 80 MiB/s per-direction fio cap: 281.25 GiB written /
248.91 GiB read, host max 41.0°C, NVMe max 66°C, and no guardrail violations.
The full 7-hour soak remains pending because 100/150 MiB/s attempts hit the 80°C
NVMe limit on this host. Real runs still require `--yes` and
`CONFIRM_NVME_ENDURANCE=1` because they write TBs to the SSD. See
[`2026-12-02-v3.11-host-nvme-1h-soak.md`](titan-hwm-v3/docs/benchmark-results/2026-12-02-v3.11-host-nvme-1h-soak.md).

### 2.  ArchTitan Settings (`archtitan-settings`)
* **Lead:** `@GitGuru29` | **Location:** `archtitan-settings/`
* Unified C++/Qt system control center featuring:
  - **Appearance:** Theme toggle, Catppuccin Mocha presets, panel opacity, icon sets.
  - **Display:** Brightness, Night Light (`wlsunset`), resolution, and scaling.
  - **Audio:** Output/input volume, live PipeWire audio profile controls.
  - **Power Management:** Universal stateful power profile cycling (**Power Saver** ➔ **Balanced** ➔ **Performance** via `Super + P` / `Fn + P`).
  - **Network & Security:** NetworkManager Wi-Fi scanner, Titan Sandbox status, screen autolock, and firewall inspection.

### 3.  Titan Browser (`titanbrowser`)
* **Lead:** `@GitGuru29` | **Location:** `titan-browser-source/`
* Fast, lightweight first-party web browser built on **Qt6 WebEngine** with native Wayland rendering:
  - Glassmorphic UI matching the system-wide Catppuccin Mocha aesthetic.
  - Multi-tab management, smart URL/search bar, default system browser bound to `<kbd>Super</kbd> + <kbd>W</kbd>`.
  - Built-in network-level & DOM ad-blocker optimized for streaming without player stalls.
  - Sandboxed launch via `titan-exec-hook` under `/etc/titan-sandbox/policies/browser.toml`.

### 4.  Titan Sandbox (`titan-sandboxd`)
* **Lead:** `@GitGuru29` | **Location:** `sandbox/` & `subsystems/titan-sandbox/`
* Fine-grained application isolation engine using Linux user/mount/PID/network namespaces, seccomp-bpf syscall filtering, and capability drops configured via declarative TOML policy files.

### 5.  Titan Media HUD (`titan-media-hud`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-media-hud/`
* Modern "Dynamic Island" style QML overlay and Waybar center module integration:
  - Interactive center capsule in Waybar with click-to-expand trigger.
  - Features MPRIS media playback controls, GPU telemetry (`titan-hud-gpu`), system context (`titan-hud-context`), and custom power menu (`titan-powermenu`).

### 6.  TitanFetch (`titanfetch`)
* **Lead:** `@GitGuru29` | **Location:** `titanfetch-src/` & `subsystems/titan-fetch/`
* High-performance C++/Qt6 system information utility:
  - Terminal CLI mode (`titanfetch`) with sub-millisecond execution.
  - Interactive **Glassmorphic Technical HUD** (`titanfetch --gui`) featuring real-time per-core CPU load, live RAM/Swap gauges, active THM profile indicator, and quick system actions.

### 7.  BTRFS Automatic Snapshot Hook
* **Lead:** `@GitGuru29` | **Location:** `airootfs/etc/pacman.d/hooks/` & `airootfs/usr/local/bin/archtitan-btrfs-snapshot`
* Automated pre-transaction safety hook creating timestamped read-only BTRFS root subvolume snapshots (`/.snapshots/@pre-pacman-YYYYMMDD-HHMMSS`) before `pacman` updates, with automatic 10-snapshot retention rotation and bootable rollback menu entries in GRUB via `grub-btrfs`.

### 8.  Titan System Monitor (`titan-sysmon`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-sysmon/`
* Hardware-accelerated Wayland LayerShell telemetry dashboard and overlay built in C++20/Qt6:
  - Streams real-time kernel & hardware metrics directly from THM v3's UNIX telemetry socket and `/run/archtitan/thm-state.json`.
  - **Refined TDL 2.0 Geometry:** 450px precision bento panel with smooth vertical scrolling (`QQC2.ScrollBar.vertical`), eliminating horizontal card blowout across diverse display aspect ratios.
  - **GPU-Accelerated Hero Gauges:** Dynamic `TitanArcItem` rings for CPU load, RAM utilization, and system thermals sharing balanced row space without horizontal clipping.
  - **Comprehensive THM Telemetry:** Displays classified vs. tracked workload counts, active workloads, PSI memory/CPU pressure pills (with amber `MODERATE` and red `CRITICAL` states), process count formatting (`1 proc` / `N procs`), and workspace mappings (`headless` for background daemons, `special` for scratchpads).
  - **Compositor Integration:** Native Hyprland LayerShell blur styling with `ignore_alpha = 0.05` to eliminate dark shadow halos around transparent window borders.
  - Toggled instantly via left-center screen hotzone dwell or command-line toggle (`titan-sysmon --toggle`).

### 9.  Titan Hotzones & Zone OSD (`titan-hotzones`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-hotzones/`
* Screen edge and corner cursor dwelling daemon paired with an input-transparent Wayland LayerShell HUD overlay (`titan-zone-osd`):
  - Tracks pointer dwell across seven screen zones (corners and edge midpoints) without high polling overhead (~30 Hz active, 5 Hz idle).
  - Built-in dwell timing (250ms default), exclusion box hysteresis ("paper trail" re-arm rule), cooldown limits, and fullscreen window inhibition.
  - Features a smooth radial progress ring OSD visualizing dwell progress before actions trigger.
  - Ships configured (`/etc/archtitan/hotzones.toml`) to trigger `titan-sysmon --toggle` on left-center dwell, workspace switching, and corner utilities.

### 10.  Titan Quick Settings (`titan-quicksettings`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-quicksettings/`
* Modern macOS-inspired **Liquid Glass Control Center** sliding out on `<kbd>Super</kbd> + <kbd>N</kbd>`:
  - Adheres to the unified Titan Design Language (TDL) with Samsung One UI 9.0 geometry and Catppuccin Mocha glass styling.
  - Interactive header showing live system uptime (`/proc/uptime`), settings shortcut, and power actions.
  - Modular quick toggles with live sub-drawers: NetworkManager Wi-Fi picker, BlueZ Bluetooth device switcher, Audio sink selection, Display brightness/scaling, Power Profile cycling, and Do Not Disturb.
  - Unified MPRIS media player card supporting Spotify, YouTube/Chromium, and MPV with playback controls and track metadata.

### 11.  Titan Tour v2 (`titan-tour`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-tour/`
* Cinematic, interactive first-run onboarding tour utilizing Wayland **LayerShell overlay** mode:
  - High-impact Liquid Glass 3-island Bento stage with smooth transitions.
  - Interactive ZoneOSD dwell pods demonstrating pointer edge navigation.
  - Real-time technical telemetry card displaying live kernel, CPU, and memory stats.
  - Guided interactive introduction to ArchTitan keybindings, workspace workflows, and the developer ecosystem.

### 12.  Titan Wallpaper Picker (`titan-wallpaper-picker`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-wallpaper-picker/`
* Interactive wallpaper selection utility bound to `<kbd>Super</kbd> + <kbd>\\</kbd>`:
  - Grid-based visual browser for system and user wallpapers.
  - Integrates with `titan-wallpaper-restore` to persist chosen wallpapers across sessions and Hyprland reloads.

### 13.  ArchTitan Guard (`archtitan-guard`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/archtitan-guard/`
* Hardened display manager and pacman transaction integrity guard:
  - Intercepts package operations to prevent conflicting display managers or removal of core greeter components (`sddm-rise-theme`).
  - Ensures seamless SDDM and Hyprland startup across live and installed environments.

### 14. TITAN Share (`titanshare-daemon`)
* **Lead:** Teammate | **Location:** `subsystems/titan-share/`
* Cross-platform peer-to-peer file sharing subsystem comprising a C++ mDNS Linux daemon and Jetpack Compose Android client:
  - Dynamic path resolution: Root execution (`/var/lib/titanshare`), User (`~/.local/share/titanshare`), Fallback (`/tmp/titanshare`).
  - Path traversal sanitization for received files and dedicated send staging folder (`send_to_android/`).
  - Hardened systemd sandboxing (`ProtectSystem=strict`, `StateDirectory=titanshare`) with IPC pairing PIN output at `/run/titanshare/titanshare-pin.json`.
  - Registered in THM v3.11 `ProtectedRegistry` to prevent freeze or OOM reclaim during active file transfers.

### 15. ArchTitan Boot Ceremony & Splash (`archtitan-rise` & `archtitan`)
* **Lead:** `@GitGuru29` | **Location:** `airootfs/usr/share/plymouth/themes/` & `airootfs/usr/local/bin/`
* Cinematic boot experience engineered for high-impact first impressions and rapid daily startups:
  - **One-Shot First-Boot Ceremony ("Rise, Titan."):** A custom Plymouth ceremony welcoming the user upon initial boot. Displays 10 chromatic glowing orbs calibrated to the exact ArchTitan palette (Titanium Ice White, Laser Cyan `#00D2FF`, Precision Sapphire `#0284C7`, Lavender `#9C8CFF`, and Soft Violet `#BD88FF`) curling into an orbit and descending smoothly onto a true typographic baseline of "Rise, Titan."
  - **Atomic One-Shot Handover:** Governed by `archtitan-wait-rise` and `archtitan-firstboot-plymouth` to ensure the animation completes in ~5.5s before SDDM login, automatically records `/var/lib/archtitan/firstboot_done`, and permanently switches `plymouthd.conf` to the daily theme so daily boots never repeat the ceremony.
  - **Daily Boot Splash (`archtitan`):** Clean, ambient ArchTitan insignia splash with zero delay (`ShowDelay=0`) for instant visual feedback on subsequent daily boots.

### 16. 🚧 TitanFocus (`titan-focus`) — *Proposed*
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-focus/` *(not yet created)*
* **Status:** 🚧 Design proposal only — no code implemented. Review the plan before contributing.
* Developer work optimization engine, extending THM's existing fusion classifier from machine-resource orchestration to human-attention orchestration:
  - Advisory-only by design: observes and suggests, never signals, throttles, or suspends a process.
  - 12-rule nudge engine (hydration, 20-20-20 eye strain, posture, focus blocks, context-switch thrash, long builds, agent completion, thermal pressure).
  - Zero-cost presence detection via Wayland `ext-idle-notify-v1` v2 — no camera, no sensors, no polling loop.
  - Reuses THM's classifier vocabulary from `/etc/titan-hwm/config` for developer-context signals.

### 17. 🚧 Additional Subsystems (In Development)
* **Auto GPU Switcher** (`subsystems/auto-gpu-switcher/`): Intelligent iGPU/dGPU dynamic switching.
* **TITAN AI** (`subsystems/titan-ai/`): Unified C++ assistant — ChatGPT, Claude, Gemini and Google Search grounding via `titan-ai` or <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>S</kbd> inside Kitty (runtime API keys only).
* **TITAN Task Manager** (`subsystems/titan-task-manager/`): Advanced scheduling and resource tracking.
* **TITAN Mirror** (`subsystems/titan-mirror/`): Wayland-native screen mirroring for mobile devices.
* **TitanFocus** (`subsystems/titan-focus/`): 🚧 Developer work optimization engine — *proposal only, not yet implemented*.

---

##  Desktop Environment & Keybindings

ArchTitan uses an optimized Hyprland desktop with smooth bezier curves, subtle drop shadows, and responsive window grouping.

```mermaid
mindmap
  root((ArchTitan Desktop))
    Compositor
      Hyprland (v0.55+ Lua Configuration)
      Aquamarine VM Backend Support
      Overshot & Snappy Animations
      Multi-Workspace 1:1 Gesture Swiping
    HUD & Overlays
      Dark Pill Waybar Status Panel
      Titan QuickSettings Control Center
      Titan Tour v2 Cinematic Onboarding
      Titan Media HUD Dynamic Island
      Titan System Monitor Overlay
      Titan Zone OSD Hotzones
      SwayNC / Desktop Notifications
    Launchers & Utilities
      Rofi App Launcher
      Titan Wallpaper Picker
      Cliphist (Clipboard Manager)
      Calamares (launch-installer)
    Core Apps
      Kitty (Fish + Starship)
      Titan Browser (WebEngine)
      ArchTitan Settings (Qt6)
      TitanFetch Glassmorphic HUD
```

###  Essential Keybindings

| Shortcut | Action | Description |
| :--- | :--- | :--- |
| <kbd>Super</kbd> / <kbd>Super</kbd> + <kbd>Space</kbd> | App Launcher | Launches Rofi application menu |
| <kbd>Super</kbd> + <kbd>F1</kbd> | Virtual Tour | Launches interactive cinematic tour (`titan-tour --force`) |
| <kbd>Super</kbd> + <kbd>N</kbd> | Quick Settings | Opens Liquid Glass QuickSettings Control Center (`titan-quicksettings`) |
| <kbd>Super</kbd> + <kbd>M</kbd> | Media HUD | Toggles Dynamic Island media overlay (`titan-media-hud --toggle`) |
| <kbd>Super</kbd> + <kbd>\\</kbd> / <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>\\</kbd> | Wallpaper Picker | Opens grid-based wallpaper selector (`titan-wallpaper-picker`) |
| <kbd>Super</kbd> + <kbd>Return</kbd> | Terminal | Opens Kitty terminal with Fish shell |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> *(inside Kitty)* | TITAN AI Search | Opens a new Kitty window with a search prompt (ChatGPT/Claude/Gemini/Google Search via the C++ engine) |
| <kbd>Super</kbd> + <kbd>W</kbd> | Titan Browser | Launches first-party sandboxed TitanBrowser |
| <kbd>Super</kbd> + <kbd>,</kbd> | ArchTitan Settings | Opens unified System Settings panel |
| <kbd>Super</kbd> + <kbd>E</kbd> | File Manager | Opens Ranger terminal file manager |
| <kbd>Super</kbd> + <kbd>P</kbd> / <kbd>Fn</kbd> + <kbd>P</kbd> | Power Profile Toggle | Cycles system power profiles (Power Saver ➔ Balanced ➔ Performance) |
| <kbd>Super</kbd> + <kbd>V</kbd> | Clipboard History | Opens clipboard history picker (`cliphist` + `rofi`) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> / <kbd>Print</kbd> | Screenshot | Area snip copied to clipboard (`grim` + `slurp`) |
| <kbd>Ctrl</kbd> + <kbd>Super</kbd> + <kbd>V</kbd> | Volume Mixer | Launches PipeWire volume control (`pavucontrol`) |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>Esc</kbd> | Task Manager | Launches terminal task monitor (`btop`) |
| <kbd>Super</kbd> + <kbd>L</kbd> | Lock Screen | Locks session with Catppuccin glass theme (`hyprlock`) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>L</kbd> | Suspend | Suspends system to RAM |
| <kbd>Super</kbd> + <kbd>Q</kbd> | Close Window | Closes active window |
| <kbd>Super</kbd> + <kbd>F</kbd> | Fullscreen | Toggles fullscreen mode |
| <kbd>Super</kbd> + <kbd>D</kbd> | Maximize | Toggles maximized mode with gaps |
| <kbd>Super</kbd> + <kbd>I</kbd> | System Installer | Launches Calamares on live media / Settings on installed OS |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd> | Power Menu | Opens Titan Power Menu overlay |

### 👆 Touchpad Gestures & Pointer Hot-Zones

| Interaction | Trigger | Action |
| :--- | :--- | :--- |
| **Touchpad 3-Finger / 4-Finger Horizontal** | Swipe Left / Right | 1:1 discrete relative workspace stepping (`r+1` / `r-1`) |
| **Touchpad 3-Finger Down** | Swipe Down | Closes active window |
| **Touchpad 3-Finger Up** | Swipe Up | Opens App Launcher menu |
| **Touchpad 4-Finger Up** | Swipe Up | Toggles special scratchpad workspace (`magic`) |
| **Hotzone Left Edge Midpoint** | Pointer Dwell (250ms) | Toggles Titan System Monitor overlay (`titan-sysmon --toggle`) |
| **Hotzone OSD Feedback** | Screen Edge / Corner | Displays radial dwell countdown ring before action fires |

---

## 🔬 Empirical Stress Benchmarks (THM v3)

### Host-level validation history (v3.4-R2 → v3.11)

The current tree is validated on real cgroup v2 with the 5 Hz daemon, not only in the VM harness:

- **CPU:** 8/8 scorecard — deadline misses **24.8% → 2.5%**, severe drops **51 → 1**, ~**90.7%** background throughput retained while `cpu.max` is actively throttling.
- **Memory:** real `memory.high` / `memory.low` scope produced **18 `high` events with `oom_kill=0`** — **PASS**.
- **Invariants:** **58/58** tests; HC-CPU-1 and HC-IO-1 held; destructive reclaim remains off by default.

Full reports: [`titan-hwm-v3/docs/benchmark-results/`](titan-hwm-v3/docs/benchmark-results/).

### QEMU/KVM regression repair (v3.4-R2 → R6, 2026-11-21 → 2026-11-24) — fixed, daemon RSS under 6 MB

The original v3.4 re-run exposed a **9.8× compile regression** (1 round at
468.3 s vs 5 rounds at 47.6 s). It was traced to slice-wide `memory.high`, a
headless CPU cap that never lifted, and compiler children being frozen as IDLE.
v3.4-R2/R3 fixed the regression; R4/R5 cut daemon CPU and made the headless tick
pressure-aware (400 ms calm, 200 ms under pressure, desktop always 200 ms).

v3.4-R6 reduces daemon RSS below the 6 MB budget by forcing one glibc malloc
arena and statically linking the C++ runtime. Sampled guest peak RSS is now
**4.2 MB** (local dry-run 4.8 MB, down from 5.7 MB).

Final exact-A/B rerun (`A-20261124-233618` vs `B-20261124-234404`):

| Metric | THM v3.4-R6 | THM disabled | Original failing run |
| :--- | :---: | :---: | :---: |
| Complete compile rounds | **4** | 5 | 1 |
| Median round wall time | **56.3 s** | **48.9 s** | 468.3 s |
| Median ratio vs THM off | **1.15×** | 1.00× | 9.84× |
| THM daemon CPU | **17.76% of one vCPU** | — | 33.68% |
| THM daemon max RSS | **4.2 MB** | — | ~6 MB |
| Full-stall seconds | **2.2 s** | **13.7 s** | 18.0 s |
| Min MemAvailable | **643 MB** | 19 MB | — |
| Kernel OOM kills | 0 | 0 | 0 |
| Compiler frozen | **no** | — | yes |

The original 9.8× regression stays fixed. This host was slow/contended (THM-off
itself was 49 s versus 19 s in the clean R5 run), so absolute times and the
17.76% daemon CPU are **not comparable** to R5 (20.3 s, 10.64%). The robust
back-to-back result is **1.15×**, with 84% fewer stalls and RSS verified below
6 MB. No compiler process was frozen.

Rejected after testing: unconditional 1 Hz tick (lost containment), 500 ms tick
with 10 s metadata / 5 s telemetry (65–72 s rounds), and periodic
`malloc_trim()` (multi-second pauses).

Full report:
[`2026-11-21-v3.4-qemu-ab-regression.md`](titan-hwm-v3/docs/benchmark-results/2026-11-21-v3.4-qemu-ab-regression.md).

### Historical QEMU/KVM baseline (original THM v3)

ArchTitan's dynamic resource orchestration was benchmarked using an automated headless QEMU/KVM stress harness (2 vCPU, 4 GB RAM, 2 GB swap) simulating developer-day pressure (continuous `make -j2` compilation, 100 ms latency probe, 2×400 MB idle background applications, and an aggressive memory hog bursting to 1.9 GB+):

| Metric (↓ lower is better / ↑ higher is better) | ArchTitan + THM v3 | ArchTitan — THM Disabled | Impact / Verification |
| :--- | :---: | :---: | :--- |
| **↓ Full Memory-Stall Duration ($\Sigma$)** | **0.4 s** | **5.2 s** | **−92% memory stall time** |
| **↓ Peak Memory Pressure (PSI full)** | **2.6%** | **24.1%** | **Nearly 10× lower stall severity** |
| **↑ Minimum Available Memory Floor** | **653 MB** | **49 MB** | **Prevents near-OOM system freeze** |
| **↓ Memory Hog Peak RSS** | **1932 MB** | **2721 MB** | **Contained rogue memory growth** |
| **↓ Swap Thrashing** | **0 MB** | **305 MB** | **Zero swap-out latency penalty** |
| **↓ Major Page Faults** | **91** | **409** | **−78% page fault reduction** |
| **↑ Idle Workload Protection** | **98 freeze samples** | **0 samples** | **Proactive cgroup v2 freeze without SIGKILL** |
| **↓ THM Daemon Footprint** | **≤ 5 MB RSS** | — | **Negligible resident set size** |

---

##  Building the Live ISO

ArchTitan is built using the official Arch Linux `archiso` suite.

### Prerequisites

An Arch Linux host system with `archiso`, `base-devel`, `cmake`, `qt6-base`, and `qt6-webengine` installed:
```bash
sudo pacman -S archiso git base-devel cmake qt6-base qt6-webengine
```

### Build Workflow

```mermaid
sequenceDiagram
    participant U as Developer / CI
    participant M as mkarchiso
    participant P as Pacstrap
    participant C as Build Hooks & Scripts

    U->>M: sudo mkarchiso -v -w tmp-work/ -o out/ ./
    M->>P: Pull packages defined in packages.x86_64
    P-->>M: Base rootfs generated
    M->>C: Execute profiledef.sh customizations
    C->>C: Compile Titan tools (Browser, Settings, THM, Fetch, Media HUD, Sandbox)
    C->>C: Install Hyprland configs, Waybar, fonts & themes
    C-->>M: airootfs assembled
    M->>M: SquashFS compression (zstd, 2 CPU limit) & EFI image packing
    M-->>U: Output: out/archtitan-YYYY.MM.DD-x86_64.iso
```

### Build Commands

```bash
# Clone the repository
git clone https://github.com/GitGuru29/archtitan-os.git
cd archtitan-os

# Clean previous build artifacts
sudo rm -rf tmp-work out

# Build the ISO
sudo mkarchiso -v -w tmp-work/ -o out/ ./
```

The generated `.iso` will be placed in the `out/` directory.

---

##  Installation & Testing

### 1. Bare Metal Installation
1. Flash the generated ISO to a USB flash drive using `dd`, BalenaEtcher, or Rufus:
   ```bash
   sudo dd if=out/archtitan-*.iso of=/dev/sdX bs=4M status=progress oflag=sync
   ```
2. Boot the target machine in **UEFI mode** (disable Secure Boot).
3. On the live desktop, launch the **Calamares Graphical Installer** (<kbd>Super</kbd> + <kbd>I</kbd>).
4. Follow the step-by-step partition and user setup wizards to complete the installation.

### 2. QEMU / KVM Quick Runner
Use the bundled `run-vm.sh` script (with ISO auto-detection in `out/` or `Downloads/`) to test live or installed builds in QEMU:

```bash
# Boot the live ISO
./run-vm.sh

# Boot from installed qcow2 virtual disk
./run-vm.sh --disk

# Wipe disk and perform fresh reinstall
./run-vm.sh --fresh
```

### 3. VirtualBox Configuration
When testing inside VirtualBox, ensure the following VM settings are enabled to support Wayland:
- **System ➔ Motherboard:** Check `Enable EFI (special OSes only)`
- **Display ➔ Screen:** Video Memory = `128 MB`, Graphics Controller = `VMSVGA`
- **Display ➔ Screen:** Check `Enable 3D Acceleration`

---

##  Team Structure & Subsystem Ownership

ArchTitan is developed as a modular group project with 4 members. The repository is organized into core OS components at the root and dedicated subsystem packages in `subsystems/`.

### Core OS Components vs. Subsystems

| Component | Category | Owner | Status | Directory |
| :--- | :--- | :--- | :--- | :--- |
| **Titan Hardware Manager** | Core Daemon | @GitGuru29 (Lead) | 🟢 Shipped (v3.11) | `titan-hwm-v3/` & `subsystems/titan-hwm/` |
| **ArchTitan Settings** | Core App | @GitGuru29 (Lead) | 🟢 Shipped | `archtitan-settings/` |
| **Titan Browser** | Core App | @GitGuru29 (Lead) | 🟢 Shipped | `titan-browser-source/` |
| **Titan Sandbox** | Core Subsystem | @GitGuru29 (Lead) | 🟢 Shipped | `sandbox/` & `subsystems/titan-sandbox/` |
| **TitanFetch** | Core Utility | @GitGuru29 (Lead) | 🟢 Shipped | `titanfetch-src/` & `subsystems/titan-fetch/` |
| **Titan Media HUD** | Companion App | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-media-hud/` |
| **Titan System Monitor** | System Overlay | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-sysmon/` |
| **Titan Hotzones & Zone OSD** | Interaction Daemon | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-hotzones/` |
| **Titan Quick Settings** | Desktop Drawer | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-quicksettings/` |
| **Titan Tour v2** | Onboarding HUD | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-tour/` |
| **Titan Design Language (TDL)** | UI Library | @GitGuru29 (Lead) | 🟢 Shipped | `titan-ui/` |
| **Titan Wallpaper Picker** | Desktop Utility | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-wallpaper-picker/` |
| **ArchTitan Guard** | Security Enforcer | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/archtitan-guard/` |
| **Titan Boot Ceremony & Splash** | Boot Experience | @GitGuru29 (Lead) | 🟢 Shipped | `airootfs/usr/share/plymouth/themes/` |
| **BTRFS Snapshot Hook** | Safety Feature | @GitGuru29 (Lead) | 🟢 Shipped | `airootfs/etc/pacman.d/hooks/` |
| **Auto GPU Switcher** | Subsystem | @GitGuru29 (Lead) | 🟡 In Dev | `subsystems/auto-gpu-switcher/` |
| **TITAN AI** | Subsystem | @Kaveesha23dil | 🟡 In Dev | `subsystems/titan-ai/` |
| **TITAN Task Manager** | Subsystem | Anuradhi-Gunawardhana | 🟡 In Dev | `subsystems/titan-task-manager/` |
| **TITAN Share** | Subsystem | Zumrahassan222 | 🟡 In Dev | `subsystems/titan-share/` |
| **TITAN Mirror** | Subsystem | Zumrahassan222 | 🟡 In Dev | `subsystems/titan-mirror/` |

---

## 🚨 Repository Rules & Contribution Guidelines

> **⚠️ All team members must review and adhere to these guidelines before submitting changes.**

### 🔒 Branch Protection & Pull Requests

- The `main` branch is protected. Direct commits are restricted.
- All contributions must be submitted via a **Pull Request (PR)** targeting `main`.
- PRs require at least **1 review and approval** from `@GitGuru29` before merging.
- Contributors must work exclusively within their assigned `subsystems/<name>/` directories.

### 🛡️ Protected OS Core Files (`CODEOWNERS`)

Changes affecting base OS configurations and core tooling require explicit review by `@GitGuru29`:

| Protected Path | Purpose |
| :--- | :--- |
| `airootfs/` | Rootfs overlay (systemd units, dotfiles, desktop configs, binary overlays) |
| `archtitan-settings/` | ArchTitan Settings application source |
| `titan-browser-source/` | Titan Browser source and resources |
| `titan-hwm-v3/` | Titan Hardware Manager v3 source (C++17 core/CLI, C++20 bench harness) |
| `titanfetch-src/` | TitanFetch utility source |
| `titan-ui/` | Titan Design Language (TDL) component library & tokens |
| `sandbox/` | Titan Sandbox daemon & policy parser source |
| `subsystems/titan-hotzones/` | Hot-zone pointer dwell daemon & Zone OSD source |
| `subsystems/titan-sysmon/` | System Monitor layer-shell overlay source |
| `subsystems/titan-quicksettings/` | Liquid Glass QuickSettings Control Center source |
| `subsystems/titan-tour/` | Titan Tour v2 LayerShell onboarding overlay source |
| `efiboot/` & `grub/` | EFI & GRUB bootloader configurations |
| `packages.x86_64` | Package manifest for live ISO generation |
| `pacman.conf` | Pacman package manager and custom repository configuration |
| `profiledef.sh` | Archiso build profile definitions and permissions |
| `install.sh` & `run-vm.sh` | Host installer and QEMU virtual test harness |
| `.github/` | CI/CD automation workflows and repository governance |

### 🏷️ Commit Message Format

```
<type>(<scope>): <short description>

Examples:
  feat(titan-browser): add native Qt6 directory picker for download location
  fix(settings): implement universal power profile cycling hotkey
  feat(titan-media-hud): add async album art caching and MPRIS seeker
  docs(readme): update system architecture and core components guide
```

---

##  Documentation & Resources

Comprehensive guides and technical documentation are available on the [ArchTitan OS Wiki](https://github.com/GitGuru29/archtitan-os/wiki):

| Topic | Description | Link |
| :--- | :--- | :--- |
| **System Architecture** | Subsystem layers, D-Bus IPC, and kernel interfaces | [Architecture Guide](https://github.com/GitGuru29/archtitan-os/wiki/Architecture) |
| **Design System (TDL)** | Tokens, components, icon policy & consistency tooling | [`titan-ui/README.md`](titan-ui/README.md) |
| **Building the ISO** | Archiso compilation steps and dependency handling | [Build Documentation](https://github.com/GitGuru29/archtitan-os/wiki/Building-the-ISO) |
| **Installation Guide** | UEFI partitioning, live environment, and dual-booting | [Installation Manual](https://github.com/GitGuru29/archtitan-os/wiki/Installation-Guide) |
| **Hardware Manager** | cgroups v2 resource orchestration and power policies | [THM Documentation](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Hardware-Manager) |
| **THM Benchmark Results** | Per-task CPU/memory validation reports, including v3.4 regression repair, v3.9 Hyprland root binding, v3.10 dependency graph, and v3.11 I/O pressure awareness | [`titan-hwm-v3/docs/benchmark-results/`](titan-hwm-v3/docs/benchmark-results/) |
| **Titan Sandbox** | Namespaces, capability drops, and TOML policies | [Sandbox Manual](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Sandbox) |
| **Titan Browser** | Qt6 WebEngine browser and sandboxing guide | [Titan Browser Guide](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Browser) |
| **ArchTitan Settings** | System control center and THM profile manager | [Settings Manual](https://github.com/GitGuru29/archtitan-os/wiki/ArchTitan-Settings) |
| **Titan Media HUD** | Dynamic Island overlay and power menu | [Media HUD Guide](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Media-HUD) |
| **Titan System Monitor** | Real-time layer-shell telemetry HUD with THM v3 IPC streaming | [`subsystems/titan-sysmon/`](subsystems/titan-sysmon/) |
| **Titan Hotzones & OSD** | Edge & corner cursor dwell daemon and OSD visualizer | [`subsystems/titan-hotzones/README.md`](subsystems/titan-hotzones/README.md) |
| **Titan Quick Settings** | Liquid Glass Control Center with Wi-Fi, Bluetooth, Audio, Display, DND & MPRIS | [`subsystems/titan-quicksettings/`](subsystems/titan-quicksettings/) |
| **Titan Tour** | Cinematic LayerShell interactive onboarding walkthrough | [`subsystems/titan-tour/`](subsystems/titan-tour/) |
| **Titan Share** | P2P file sharing daemon, Android client & storage layout | [Titan Share Guide](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Share) |
| **TitanFocus** | Developer work optimization engine — design proposal (not implemented) | [Wiki Page (planned)](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Focus) · [Design Notes](https://github.com/GitGuru29/archtitan-os/wiki/Titan-Focus#design-notes) |
| **Desktop Environment** | Hyprland config, Waybar widgets, and themes | [Desktop Configuration](https://github.com/GitGuru29/archtitan-os/wiki/Desktop-Environment) |
| **Developer Guide** | Subsystem development and contributor standards | [Developer Guide](https://github.com/GitGuru29/archtitan-os/wiki/Developer-Guide) |

---

##  License

- **ArchTitan OS (general project files):** Licensed under the **[Apache License 2.0](LICENSE)**.
- **Titan Hardware Manager (THM — `titan-hwm-v3/` & `subsystems/titan-hwm/`):** Licensed under the GNU General Public License family — **[GNU AGPL-3.0-or-later](titan-hwm-v3/COPYING.AGPL)** for the core daemon, enforcement plane, policy/reclaim engines, workload/dependency graphs, pressure controllers, classifiers, and IPC; **[GNU GPL-3.0-or-later](titan-hwm-v3/COPYING)** for the CLI client, integration scripts, tests, benchmarks, and build definitions (see [titan-hwm-v3/LICENSE.md](titan-hwm-v3/LICENSE.md)).
- **Upstream & Third-Party Software:** Arch Linux and bundled upstream packages remain subject to their respective licenses.

<br />
---

<div align="center">

<img src="https://raw.githubusercontent.com/GitGuru29/archtitan-os/main/assets/logo.png" alt="ArchTitan OS Logo" width="120" />

### **ArchTitan OS**
*High-Performance Wayland Linux Distribution*

[![License](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](https://raw.githubusercontent.com/GitGuru29/archtitan-os/main/LICENSE)
[![THM License](https://img.shields.io/badge/THM_License-AGPLv3%2B_%2F_GPLv3%2B-orange.svg)](https://github.com/GitGuru29/archtitan-os/blob/main/titan-hwm-v3/LICENSE.md)
[![GitHub](https://img.shields.io/badge/GitHub-archtitan--os-181717?logo=github)](https://github.com/GitGuru29/archtitan-os)

</div>
