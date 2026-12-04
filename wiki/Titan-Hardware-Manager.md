# Titan Hardware Manager (THM v3.11)

The **Titan Hardware Manager (`titan-hwm`)** is ArchTitan OS's flagship workload-centric resource orchestration daemon. Written in **C++17** for the daemon/core/CLI (the empirical bench harness is C++20), THM autonomously governs Linux kernel primitives—including **cgroups v2**, **Pressure Stall Information (PSI)**, process scheduling weights, and memory reclaim—by tracking real-time developer workflows across Wayland (Hyprland) workspaces.

Rather than relying on naive memory kill thresholds (`oomd`) or static governors, THM understands modern developer activities (compilers, language servers, persistent VMs, test runners, dev watchers, browser renderers, and audio daemons) and ensures foreground fluidity without disrupting long-running build tasks.

---

## Key Highlights & Capabilities

- **Workload Classification (Multi-Signal Fusion)**: Combines process tree walking, Hyprland window/workspace focus, CWD project signatures (`package.json`, `Cargo.toml`, `CMakeLists.txt`), GUI window titles, and dynamic cmdline drift detection. Since v3.9 the active Hyprland class/title is bound to the matching workload **root**; a title alone never binds a headless compiler.
- **cgroup v2 Resource Slices**: Dynamically routes processes across `archtitan-active.slice`, `archtitan-latency.slice`, `archtitan-background.slice`, `archtitan-throttled.slice`, and `archtitan-frozen.slice`. `archtitan-latency.slice` is never capped or idled.
- **CPU Guardrail (HC-CPU-1)**: CPU pressure changes scheduling only — no kill, stop, or freeze signal may originate from the CPU plane.
- **I/O Guardrail (HC-IO-1)**: I/O pressure changes bandwidth priority only — no kill, stop, or freeze signal may originate from the I/O plane.
- **First-Class Service & VM Immunity**: Dedicated `WorkloadType::SERVICE` and `WorkloadType::VM` classifications guarantee databases, container runtimes, QEMU, and Android emulators are never frozen or killed.
- **Browser-Safe Enforcement**: Browser roots are marked latency-sensitive; background renderer processes are frozen exclusively via cgroups (`cgroup.freeze`), strictly bypassing POSIX signals to prevent UI deadlock.
- **Recent-Focus Context**: A bounded 30-second window keeps a just-left workspace foreground, preventing downgrades during rapid workspace switches.
- **Stall-Aware Bandwidth Loan (v3.8)**: Idle foreground reservation is lent to bulk work only after five quiet ticks; input, PSI stalls, or foreground growth reclaim it immediately.
- **Orphan Thaw Sweep**: On daemon startup, `startup_thaw_sweep()` scans `/proc` and automatically revives (`SIGCONT`) any user processes left suspended in `T` state by previous crashes or sessions.
- **Dependency Graph (v3.10)**: window-bound roots are linked to LSP/build children, shared-CWD processes, and ancestry; an active dependent blocks reclaim of its root even without a shared PID.
- **I/O Pressure Plane (v3.11)**: `/proc/pressure/io` and cgroup `io.stat` drive `io.weight` on bulk slices only; opt-in `io.max` is device-scoped and floored at 8 MiB/s / 100 IOPS.
- **Rigorous Real-World Validation**: 100% pass rate across **57 architectural test cases** (TC-01 through TC-57), plus CPU headroom and cgroup RAM-pressure benchmarks. The latest full QEMU/KVM compile A/B remains the v3.4-R6 regression run.

## Dependency Graph (v3.10)

The ownership forest answers “which workload owns this PID?”. The dependency
graph answers “which workload needs this root to stay alive?”. Edges are
directed `dependent -> provider` and are inferred from process ancestry,
LSP/build toolchain metadata, and shared project CWD under a Hyprland-bound
root. `ReclaimEngine` queries the graph before any memory reclaim signal, and
telemetry publishes providers, dependents, and `protected_by_dependents`.

Browser tab groups, `waits-on`, and reclassification history are not modelled
yet; current browser roots are shielded by the protected-root invariant.

## I/O Pressure Plane (v3.11)

THM samples `/proc/pressure/io` and per-device `io.stat` from
`archtitan-throttled.slice` every 200ms. Escalation thresholds are MODERATE
(`full>=5` or `some>=20`), HIGH (`full>=15` or `some>=40`), and CRITICAL
(`full>=30` or `some>=60`); release requires three quiet ticks.

| Slice | `io.weight` | `io.max` |
| :--- | :--- | :--- |
| Protected / Active / Latency | fixed at 100 | never |
| Background | 100 → 50 → 20 → 10 | never |
| Throttled | 100 → 25 → 10 | opt-in on HIGH/CRITICAL, device-scoped |

`io.max` is disabled unless `THM_ALLOW_IO_MAX=1`. HIGH caps observed throttled
rates at 50%, CRITICAL at 25%, with hard floors of 8 MiB/s and 100 IOPS per
device so bulk work still progresses. Telemetry exposes an `io` object, and
`status` / `pressure` print the current decision.

A live I/O A/B was run in a disposable QEMU/KVM guest with `dd` direct I/O on a
virtio-blk scratch disk. Equal-priority foreground read was 123 MB/s; the
weight-only policy raised it to 146 MB/s (+18.7%) while background retained
93.1% of throughput. The opt-in 20 MiB/s `io.max` arm reached 170 MB/s (+38.2%)
and held background write to 21.0 MB/s. This validates the cgroup primitives,
not host I/O-priority arbitration or the full daemon path. A separate 1-hour
host-NVMe `fio` soak passed on 2026-12-02 at an 80 MiB/s per-direction cap:
281.25 GiB written / 248.91 GiB read, host max 41.0°C, NVMe max 66°C, no abort,
and no guarded-slice violations. A host I/O-priority A/B with contending
foreground work is still outstanding. Details are in
`docs/benchmark-results/2026-11-30-v3.11-io-pressure-plane.md` and
`docs/benchmark-results/2026-12-02-v3.11-host-nvme-1h-soak.md`.

---

## System Architecture & Control Loop

THM operates as an autonomous event loop ticking every **200 milliseconds** without blocking system call latency.

```mermaid
flowchart TD
    subgraph Inputs["Telemetry & Ingestion (200ms Tick)"]
        HYPR["Hyprland IPC<br>(Active Window, Workspaces)"]
        PROC["/proc Tree Walk<br>(CPU/IO, PIDs, Cmdlines)"]
        PSI["/proc/pressure/memory<br>(Memory PSI)"]
        IOPSI["/proc/pressure/io<br>+ cgroup io.stat"]
        THERM["/sys/class/thermal<br>(Core Temperatures)"]
        DRIFT["Cmdline Drift Detector<br>(Fork/Exec Tracking)"]
    end

    subgraph Core["THM v3.11 Autonomous Core"]
        FUS["Multi-Signal Fusion Classifier<br>(Process, Title, CWD, Trees)"]
        DET["Execution Detector<br>(is_persistent_service, CPU/IO)"]
        WM["Workload Manager & State Machine<br>(30s recent-focus, state machine)"]
        POL["Policy Engine & Governor Hints<br>(Immunity Arbitration, Decay)"]
    end

    subgraph Enforcement["cgroup v2 & Signal Plane"]
        ACT["archtitan-active.slice<br>(cpu.weight, memory.low)"]
        LAT["archtitan-latency.slice<br>(protected; never cpu.max/cpu.idle)"]
        BG["archtitan-background.slice<br>(cpu.weight, bulk work)"]
        THR["archtitan-throttled.slice<br>(cpu.max / opt-in io.max)"]
        IOW["Bulk I/O Plane<br>(io.weight + opt-in io.max)"]
        FRZ["archtitan-frozen.slice<br>(cgroup.freeze; browser-safe)"]
        THAW["Startup Thaw Sweep<br>(Revives orphaned T-state procs)"]
    end

    subgraph Consumers["ArchTitan Desktop Consumers"]
        WAY["Waybar Status Pill"]
        HUD["Titan Media HUD Dynamic Island"]
        SET["ArchTitan Settings GUI"]
        CLI["titan-hwm CLI Socket"]
    end

    HYPR --> FUS
    PROC --> FUS
    DRIFT --> FUS
    PROC --> DET
    FUS --> WM
    DET --> WM
    PSI --> POL
    IOPSI --> POL
    THERM --> POL
    WM --> POL

    POL --> ACT
    POL --> LAT
    POL --> BG
    POL --> THR
    POL --> IOW
    POL --> FRZ
    THAW --> ACT

    POL --> WAY
    POL --> HUD
    POL --> SET
    CLI --> POL
```

---

## Workload Classification Taxonomy

THM categorizes all system processes into specialized `WorkloadType` classifications to apply tailored scheduling and memory protection:

| Workload Type | Identified Binaries & Signatures | Policy & Protection Level |
| :--- | :--- | :--- |
| **`COMPILER`** | `gcc`, `clang`, `clang++`, `rustc`, `cargo`, `make`, `ninja`, `cmake` | **Highest priority**. Retains `ACTIVE` or `BACKGROUND_EXECUTING`; protected from freezing while compiling. |
| **`DEVELOPMENT_SERVICE`** | `vite`, `nodemon`, `webpack`, `next`, `tsc --watch`, `pytest`, `jest`, `vitest`, `mocha` | **Protected Background**. Retains execution status even during idle CPU periods between file-watch events. |
| **`SERVICE`** | `dockerd`, `containerd`, `podman`, `redis-server`, `mysqld`, `postgres`, `mongod`, `ollama` | **Freeze & Reclaim Immune**. Never migrated to reclaimable slice; never sent SIGSTOP. |
| **`VM`** | `qemu-system-*`, `libvirtd`, `virtlogd`, `firecracker`, `crosvm`, Android emulator | **Freeze Immune**. Retains background execution status; protected from suspension to prevent guest timer drift. |
| **`BROWSER`** | `titanbrowser`, `chromium`, `firefox`, `brave`, `chrome`, `zen-browser` | **Dual Tier**. Browser root marked latency-sensitive (`KEEP_BACKGROUND` minimum). Background renderers use cgroup freeze only. |
| **`TERMINAL`** | `kitty`, `alacritty`, `foot`, `wezterm` | **Interactive Foreground**. Immediate promotion upon workspace focus; inherits children build state. |
| **`MEDIA`** | `pipewire`, `wireplumber`, `spotify`, `mpv`, `vlc`, `rhythmbox` | **Audio Whitelist Immune**. Strictly excluded from freezing and OOM score escalation. |
| **`RUNTIME`** | `node`, `python`, `dotnet`, `java`, `ruby`, `go` | Contextual; classified via parent tree and active script arguments. |
| **`GUI_APP`** | General desktop applications | Governed by active window focus and workspace visibility. |

---

## cgroup v2 Slice Hierarchy

Under `/sys/fs/cgroup/`, THM provisions an isolated cgroup tree under `archtitan.slice`:

```
/sys/fs/cgroup/archtitan.slice/
├── archtitan-active.slice/
│   ├── cpu.weight = interactive policy
│   └── memory.low = protected foreground work
├── archtitan-latency.slice/
│   ├── protected from cpu.max / cpu.idle
│   └── latency-sensitive and GPU-feeding work
├── archtitan-background.slice/
│   ├── cpu.weight = throughput policy
│   └── bulk / observed work
├── archtitan-throttled.slice/
│   ├── cpu.max applied under CPU pressure
│   └── SMT-aware bandwidth loans may widen quota
└── archtitan-frozen.slice/
    ├── cgroup.freeze = 1 (browser-safe cgroup-only freeze)
    └── idle reclaim candidates only
```

### Architectural Differentiation from `systemd-oomd`

Traditional server daemons like `systemd-oomd` monitor pure memory pressure statistics in isolation, leading to destructive kills of heavy developer workloads (like an active 8-thread Rust compile or an Android emulator). 

THM solves this by coupling **cgroup PSI monitoring** with **compositor focus semantics**. No I/O or GPU control plane is implemented.
1. It knows which workspace you are looking at in Hyprland.
2. It protects child compilers spawned from background terminals if they are actively doing work.
3. It freezes non-critical background tabs and idle Electron wrappers before escalating to SIGTERM/SIGKILL.

---

## THM v3.11 Hardcore Resilience Matrix & 10h Stress-Test Remediations

THM v3.11 carries forward empirical architectural solutions developed to resolve 11 critical edge cases discovered during real-world stress testing, along with 7 major system-level remediations validated over 10-hour continuous stress runs:

| Category | Component | Failure Condition / Hazard | Architectural Remediation |
| :--- | :--- | :--- | :--- |
| **Safety** | `reclaim_engine` | SIGKILL escalation directly invoked `::kill()`, bypassing protected process guards during PID reuse. | Routed SIGKILL escalation strictly through protected-aware `kill_tree()`. Replaced `/proc` existence check with atomic `pidfd_open()` / `pidfd_send_signal()` to pin targeted processes. |
| **Performance** | `reclaim_engine` | `std::system()` invoked `/bin/sh` for process reclaims, spawning over 5,180 unnecessary shell forks. | Replaced `std::system()` with direct `posix_spawn()` execution from explicit `argv` arrays. |
| **Authority** | `workspace_monitor` | Build activities pinned CPU governor at max frequency indefinitely regardless of memory pressure. | Made system pressure authoritative over demand in `workspace_monitor` with asymmetric hysteresis. |
| **Cleanliness** | `workload_manager` | Zombie processes (`state == 'Z'`) passed `kill(p, 0) == 0` and un-reaped PIDs accumulated indefinitely. | Added `prune_dead_pids()` and zombie state eviction in `daemon.cpp`. |
| **Memory** | `fusion_classifier` | Unbounded static `s3_warned_cwds_` cache grew continuously over long daemon uptime. | Bounded cache to a maximum of 256 entries protected by mutex synchronization. |
| **Enforcement** | `cgroup_controller` | Subtree `cpu` controller missing in `archtitan.slice`, causing `cpu.weight` writes to silently fail. | Delegated `cpu` controller into `archtitan.slice` and added post-flush `f.good()` checks for write verification. |
| **Policy** | `policy_engine` | Latency-sensitive browser renderers overloaded `FREEZE` instead of reporting cgroup throttle state. | Implemented explicit `THROTTLE` policy return for latency-sensitive browser roots at `HIGH`. |

### Hardcore Edge-Case Failure Matrix (HC-01 through HC-11)

| Issue ID | Subsystem Component | Empirical Failure Condition | Current Architectural Solution |
| :--- | :--- | :--- | :--- |
| **HC-01** | `execution_detector` | DB daemons and local test servers went idle between queries and were mistakenly deprioritized. | Added `is_persistent_service()` to mark databases (`redis`, `postgres`, `mysql`, `mongod`) as permanently EXECUTING. |
| **HC-02** | `execution_detector` | Build watchers (`vite`, `nodemon`, `tsc --watch`) sleep on epoll and had CPU drop to 0%, getting marked IDLE. | Expanded `BUILD_CMDS` signature matching to recognize watch daemons as persistent build tasks. |
| **HC-03** | `daemon.cpp` | Headless processes (`workspace_id = -1`) mistakenly inherited the focused workspace ID. | Mapped headless and unmapped background processes to `workspace_id = -2` (background pool). |
| **HC-04** | `execution_detector` | Python/Node test runners (`pytest`, `jest`, `vitest`) during tear-down pauses were marked IDLE. | Added test runner patterns to active execution command table. |
| **HC-05** | `enforcement_plane` | Sending `SIGSTOP` to Chromium/Electron background renderers caused IPC pipe deadlocks. | Implemented cgroup-only freeze (`cgroup.freeze = 1`) for browser workloads, bypassing POSIX signals. |
| **HC-06** | `fusion_classifier` | Browser main root process dropped to IDLE/RECLAIMABLE when all windows were minimized. | Marked browser roots as `latency_sensitive = true`, enforcing a floor policy of `KEEP_BACKGROUND`. |
| **HC-07** | `policy_engine` | Container engines (`dockerd`, `podman`) got migrated to reclaimable slices during system RAM spikes. | Introduced `WorkloadType::SERVICE` with invariant immunity against freezing and reclaim. |
| **HC-08** | `policy_engine` | Android Studio QEMU emulators suspended during background IDE runs, corrupting guest timers. | Introduced `WorkloadType::VM` with invariant immunity against freezing. |
| **HC-09** | `workload_manager` | Rapid switching between Hyprland workspaces caused priority flapping and thrashing. | Introduced **2-second hysteresis** (10 ticks @ 200ms) on workspace exit before demotion. |
| **HC-10** | `daemon.cpp` | Process launched as shell (`bash`) executing a long compiler run was stuck with shell classification. | Implemented dynamic command-line drift detection to re-trigger classification on binary changes. |
| **HC-11** | `daemon.cpp` | Daemon restart left processes in POSIX `T` (stopped) state indefinitely. | Added `startup_thaw_sweep()` to automatically wake all user `T`-state processes with `SIGCONT` on boot. |

---

## Workload State Machine

```mermaid
stateDiagram-v2
    [*] --> DISCOVERED: PID detected in /proc
    DISCOVERED --> ACTIVE: Focused workspace / Active window
    DISCOVERED --> BACKGROUND_EXECUTING: Background compiler, VM, service
    DISCOVERED --> IDLE: Background unmapped / zero CPU

    ACTIVE --> BACKGROUND_EXECUTING: Focus left & CPU/IO active
    ACTIVE --> IDLE: Focus left (after 2s hysteresis) & no activity

    BACKGROUND_EXECUTING --> IDLE: Build finishes / I/O drops
    IDLE --> AGING: Inactive > 30 seconds
    AGING --> RECLAIMABLE: Inactive > 3 minutes & memory pressure
    RECLAIMABLE --> [*]: TERMINATE only with THM_ALLOW_DESTRUCTIVE_RECLAIM=1

    RECLAIMABLE --> ACTIVE: Window refocused / Hyprland switch
    IDLE --> ACTIVE: Window refocused
    AGING --> ACTIVE: Window refocused
```

---

## Audio Protection Whitelist

THM strictly isolates audio playback pipelines from suspension, deprioritization, and OOM scoring:

```
pipewire, pipewire-pulse, wireplumber, pulseaudio,
spotify, spotifyd, mpd, mpdris2, mpv, vlc,
rhythmbox, strawberry, deadbeef, cmus, ncmpcpp,
cantata, audacious, elisa, playerctld
```

Audio daemons and active players are protected from freeze and OOM-score escalation and are routed by latency policy.

---

## CLI & Control Reference (`titan-hwm`)

The daemon exposes an IPC UNIX domain socket at `/tmp/titan_hwm.sock` and writes live JSON telemetry to `/run/archtitan/thm-state.json`.

> **Note:** The v1/v2 concepts of "profiles" and the `titan-hwm switch` command were removed in v3. The daemon is fully autonomous — pressure is detected from PSI and memory and driven by the policy engine, not by a manually selected profile.

### CLI Commands

```bash
# Query current daemon state and workload allocations
titan-hwm status

# Display live terminal telemetry metrics (cgroups, PSI, active workloads)
titan-hwm metrics
```

### Telemetry State File (`/run/archtitan/thm-state.json`)

```json
{
  "version": "3.11.0",
  "timestamp_ms": 1792147312851,
  "uptime_seconds": 1420,
  "pressure": {
    "level": "NORMAL",
    "psi_some_avg10": 4.20,
    "psi_full_avg10": 0.00,
    "mem_used_pct": 38.67,
    "mem_total_kb": 16148320,
    "mem_available_kb": 9903324
  },
  "governor": "schedutil",
  "workload_count": 2,
  "cpu": {
    "pressure": "NORMAL",
    "psi_some_avg10": 2.10,
    "bandwidth_loan_cores": 0
  },
  "dependency": {
    "summary": "2 nodes, 1 edges (0 ancestry/1 toolchain/0 project, 1 shielded)",
    "nodes": 2,
    "edges": 1,
    "shielded": 1
  },
  "active_workloads": 0,
  "last_action": null,
  "workloads": [
    {
      "id": 2,
      "pid": 12844,
      "workspace": -2,
      "name": "cargo",
      "type": "SYSTEM_DEV",
      "state": "IDLE",
      "pids": 1,
      "window_class": "code",
      "window_title": "main.cpp - Visual Studio Code",
      "dependency_providers": 0,
      "dependency_dependents": 1,
      "protected_by_dependents": true
    }
  ]
}
```

---

## System Integration & Configuration

### File Locations

| Path | Purpose |
| :--- | :--- |
| `/usr/local/bin/titan-hwm-daemon` | C++17 autonomous resource orchestrator daemon executable |
| `/usr/local/bin/titan-hwm` | Native CLI interface for control and telemetry queries |
| `/usr/local/bin/titan-hwm-waybar` | Status pill helper script for Waybar UI integration |
| `/etc/titan-hwm/config` | Daemon configuration file (thresholds, tool whitelists, tier weights) |
| `/etc/systemd/system/archtitan.slice` | Systemd cgroup delegation slice (`Delegate=yes`) |
| `/etc/systemd/system/titan-hwm.service` | Hardened systemd unit with OOMScoreAdjust=-1000 and anti-tamper restart |
| `/tmp/titan_hwm.sock` | UNIX domain IPC socket |
| `/run/archtitan/thm-state.json` | Telemetry state JSON file (read by titan-sysmon, titanfetch, Waybar helpers) |

### Configuration File (`/etc/titan-hwm/config`)

```toml
# Titan Hardware Manager Config v3 (System Root-Owned)
debounce_ms = 800
ram_freeze_pct = 50
ram_kill_pct = 25
thermal_hot_temp = 80
oom_protect_score = -500
oom_expose_score = 500
sigterm_grace_ms = 500
casual_workspaces = [1]
web_workspaces = [2]
android_workspaces = [3]
system_workspaces = [4, 5]

[classifier]
lsp_binaries = ["clangd","ccls","rust-analyzer","tsserver","eslint_d"]
build_daemons = ["gradle","cargo","webpack","vite","java","cmake"]
ai_inference = ["ollama","llama-server","python3"]
known_ides = ["code","cursor","zed","windsurf","antigravity","fleet","idea","android-studio"]

[workspace_tiers]
active_ceiling = 0.70
active_reserve = 0.40
protected_reserve = 0.20
age_soft_decay_min = 5
age_hard_decay_min = 15

[multi_context]
lsp_protection = true
aggressive_swap = false
daemon_idle_cpu_pct = 0.5
daemon_idle_sample_ms = 30
```

### Build and Deployment

```bash
# Build daemon and test suite from source
cd titan-hwm-v3
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Run test suite
ctest --test-dir build --output-on-failure

# Install binaries and systemd units (or run ./install.sh from repo root)
sudo cp build/titan-hwm-daemon /usr/local/bin/titan-hwm-daemon
sudo cp archtitan.slice /etc/systemd/system/archtitan.slice
sudo cp titan-hwm.service /etc/systemd/system/titan-hwm.service
sudo systemctl daemon-reload
sudo systemctl enable --now titan-hwm.service
```

---

## Standalone Test Suite & Source Verification

THM v3.11 is verified using an independent, auditable test harness:

- **Standalone Test Repository**: [`https://github.com/GitGuru29/titan-hardware-manager-test-system`](https://github.com/GitGuru29/titan-hardware-manager-test-system)
- **Source Code in OS Repo**: `titan-hwm-v3/` (subsystem in `archtitan-os`)
- **Systemd Service**: `titan-hwm.service` (`/etc/systemd/system/titan-hwm.service`)
- **Binary Target**: `/usr/local/bin/titan-hwm-daemon` and `/usr/local/bin/titan-hwm`
- **Latest Regression Guard**: 58/58 unit tests; TC-50–TC-57 for the I/O plane; TC-58 for comm-space thaw; QEMU cgroup I/O A/B; v3.11 CPU scorecard **8/8** at 43.0°C (wake-up p99 **34.492 ms → 6.849 ms**, deadline misses **26.7% → 2.5%**, BG throughput **89.3% retained**); interleaved tick-cost A/B **−3.6%** CPU and `/proc refresh` **26.7 → 24.9 ms/tick**; dry-run peak RSS **4836 kB**; 1-hour host-NVMe soak **PASS** at 80 MiB/s per direction (NVMe max **66°C**).
- **Live USB Real-Run Kit**: `scripts/thm-live-usb-prepare.sh` stages the current daemon to a writable pen partition, and the bundled `thm-live-usb-run.sh` runs real enforcement with destructive reclaim and `io.max` forced off. QEMU rehearsal and physical pen run both passed on 2026-11-30: 60 ticks, clean exit, burners moved to `archtitan-background.slice` (`cpu.max=max 25000` is a 25 ms CFS period, not a hard cap), latency/frozen/`io.max` guardrails clean, evidence archive written.
- **Host NVMe Soak**: `benchmarks/thm_nvme_soak.sh` ran a 1-hour host-NVMe soak on 2026-12-02 at an 80 MiB/s per-direction fio cap: **PASS**, 281.25 GiB written / 248.91 GiB read, host max **41.0°C**, NVMe max **66°C**, no critical warning, no abort, and no forbidden `io.max`/latency/frozen changes. Full 7-hour runs remain pending because 100/150 MiB/s attempts hit the 80°C NVMe limit on this host. Real runs require `--yes` plus `CONFIRM_NVME_ENDURANCE=1` because they write TBs to the SSD.

---

## License

Unlike general ArchTitan OS project files (which are licensed under the [Apache License 2.0](https://github.com/GitGuru29/archtitan-os/blob/main/LICENSE)), the Titan Hardware Manager (THM) suite uses tiered GNU copyleft licensing (see [`titan-hwm-v3/LICENSE.md`](https://github.com/GitGuru29/archtitan-os/blob/main/titan-hwm-v3/LICENSE.md)):

- **Core Daemon, Governance, Enforcement, Policy, Workload/Dependency Graphs, Pressure Engines, Classifiers & IPC (`titan-hwm-v3/`):** **[GNU AGPL-3.0-or-later](https://github.com/GitGuru29/archtitan-os/blob/main/titan-hwm-v3/COPYING.AGPL)**
- **CLI Client, Integration Scripts, Tests, Benchmarks & Build Definitions (`titan-hwm-v3/cli`, `tests/`, `benchmarks/`, `subsystems/titan-hwm/`):** **[GNU GPL-3.0-or-later](https://github.com/GitGuru29/archtitan-os/blob/main/titan-hwm-v3/COPYING)**


