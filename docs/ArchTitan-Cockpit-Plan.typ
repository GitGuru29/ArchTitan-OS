// =====================================================================
// ArchTitan OS — Central Cockpit / Hub
// Design, THM v3 authority model, gap analysis, and implementation dossier
// =====================================================================

#set document(
  title: "ArchTitan OS — Central Cockpit / Hub Dossier",
  author: "ArchTitan OS Development",
  date: datetime(year: 2026, month: 11, day: 27),
  keywords: ("ArchTitan OS", "Titan Hub", "cockpit", "THM v3", "permissions", "Wayland", "Qt6"),
)

#set page(
  paper: "a4",
  margin: (top: 2.2cm, bottom: 2.2cm, left: 2.0cm, right: 2.0cm),
  header: [
    #set text(size: 8pt, fill: rgb("#64748b"))
    #grid(
      columns: (1fr, 1fr),
      align(left)[ArchTitan OS — Internal Technical Dossier],
      align(right)[Central Cockpit / Titan Hub],
    )
    #line(length: 100%, stroke: 0.4pt + rgb("#cbd5e1"))
  ],
  footer: [
    #line(length: 100%, stroke: 0.4pt + rgb("#cbd5e1"))
    #set text(size: 8pt, fill: rgb("#64748b"))
    #grid(
      columns: (1fr, 1fr),
      align(left)[Revision 1.0 — 2026-11-27 — Internal],
      align(right)[Page #context counter(page).display("1 of 1", both: true)],
    )
  ],
  numbering: "1",
)

#set text(font: ("Noto Sans", "Liberation Sans"), size: 10pt, fill: rgb("#0f172a"))
#set heading(numbering: "1.")
#set par(justify: true, leading: 0.65em)
#show heading.where(level: 1): it => block(above: 18pt, below: 8pt)[
  #set text(size: 17pt, weight: "bold", fill: rgb("#0b4f6c"))
  #it.body
  #line(length: 100%, stroke: 1.2pt + rgb("#0b4f6c"))
]
#show heading.where(level: 2): it => block(above: 12pt, below: 5pt)[
  #set text(size: 12.5pt, weight: "bold", fill: rgb("#155e75"))
  #it.body
]
#show heading.where(level: 3): it => block(above: 9pt, below: 3pt)[
  #set text(size: 11pt, weight: "bold", fill: rgb("#334155"))
  #it.body
]

// ── Palette ────────────────────────────────────────────────────────────
#let accent = rgb("#0b4f6c")
#let cyan = rgb("#0891b2")
#let warn = rgb("#b45309")
#let danger = rgb("#b91c1c")
#let good = rgb("#15803d")
#let slate = rgb("#475569")
#let rule = rgb("#cbd5e1")
#let soft = rgb("#f1f5f9")
#let softblue = rgb("#e8f4f8")

// ── Helpers ────────────────────────────────────────────────────────────
#let pill(body, color: accent) = box(
  fill: color.lighten(88%),
  stroke: 0.6pt + color.lighten(35%),
  radius: 3pt,
  inset: (x: 5pt, y: 1.5pt),
  text(size: 8pt, fill: color, weight: "semibold")[#body],
)

#let callout(body, title: "NOTE", color: accent) = block(
  width: 100%,
  fill: color.lighten(93%),
  stroke: (left: 3pt + color),
  radius: (right: 3pt),
  inset: (x: 10pt, y: 8pt),
  above: 6pt,
  below: 6pt,
  [#text(weight: "bold", fill: color)[#title] #h(5pt) #body],
)

#let cell(v) = {
  if type(v) == str {
    let parts = v.split("`")
    for (i, part) in parts.enumerate() {
      if calc.rem(i, 2) == 0 { part } else { raw(part) }
    }
  } else { v }
}

#let tbl(cols, headers, rows) = table(
  columns: cols,
  stroke: 0.5pt + rule,
  inset: 5.5pt,
  fill: (x, y) => if y == 0 { rgb("#e2eef3") } else { rgb("#ffffff") },
  ..headers.map(h => strong(cell(h))),
  ..rows.flatten().map(cell),
)

#let code(body) = block(
  width: 100%,
  fill: soft,
  stroke: 0.5pt + rgb("#94a3b8"),
  radius: 3pt,
  inset: 8pt,
  above: 5pt,
  below: 7pt,
  text(size: 8.2pt, font: ("DejaVu Sans Mono", "Liberation Mono"), fill: rgb("#1e293b"))[#body],
)

#let path(p) = text(font: ("DejaVu Sans Mono", "Liberation Mono"), size: 8.6pt, fill: slate)[#p]
#let key(p) = text(font: ("DejaVu Sans Mono", "Liberation Mono"), size: 8.6pt, fill: cyan)[#p]

// ═══════════════════════════════════════════════════════════════════════
// TITLE PAGE
// ═══════════════════════════════════════════════════════════════════════

#v(1.0cm)
#align(center)[
  #text(size: 13pt, weight: "semibold", fill: cyan)[ARCHTITAN OS · ENGINEERING DOSSIER]
  #v(0.35cm)
  #text(size: 29pt, weight: "bold", fill: accent)[Central Cockpit / Titan Hub]
  #v(0.2cm)
  #text(size: 15pt, fill: slate)[A flight-deck control room for the entire operating system]
  #v(0.7cm)
  #line(length: 60%, stroke: 1.5pt + accent)
  #v(0.5cm)
  #text(size: 10.5pt)[
    Design rationale · Cockpit instrument mapping · Titan Hardware Manager v3 authority model \
    Gap analysis · Security and permission boundaries · Phased implementation and acceptance
  ]
]

#v(0.9cm)
#tbl(
  (3.6cm, 1fr),
  ("Document control", "Value"),
  (
    ("Revision", "1.0 — 27 November 2026"),
    ("Status", "Design and implementation proposal (not yet implemented)"),
    ("Scope", "Desktop shell, THM v3 telemetry, settings deep links, desktop entry points, ISO packaging"),
    ("Primary source tree", path("/home/msfvenom/custom-os-build")),
    ("Companion document", "wiki/Titan-Hub.md (to be created with the implementation)"),
  ),
)

#v(0.6cm)
#callout(title: "THE CENTRAL CLAIM", color: accent)[
  Titan Hardware Manager v3 exposes #strong[flight-instrument observability], not flight controls. A cockpit that federates its telemetry, explanations, and diagnostics is faithful to the existing architecture. A cockpit that pretends to be a hardware control panel would be a new authority model, not a wrapper.
]

#v(0.35cm)
#callout(title: "READING GUIDE", color: cyan)[
  Sections 2–3 define the cockpit metaphor and inventory what ArchTitan has. Section 4 is the authoritative THM v3 permission and command reference. Section 5 is the gap analysis, Section 6 the cockpit specification, Section 7 the build plan, Section 8 acceptance, Section 9 risks.
]

#pagebreak()

// ── Contents ───────────────────────────────────────────────────────────
#text(size: 16pt, weight: "bold", fill: accent)[Contents]
#v(4pt)
#outline(title: none, depth: 2)
#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Executive summary

This dossier answers three questions:

1. #strong[What does a flight cockpit actually provide?] Not a pile of gauges: it provides situation awareness, trend detection, master alerts, explicit mode annunciation, bounded control authority, checklists, and a navigational path to the manual.
2. #strong[What does ArchTitan OS already have?] A mature unified Wayland shell, detailed settings, quick controls, telemetry overlays, and an autonomous hardware manager (THM v3) with a deliberately narrow, read-only command interface.
3. #strong[What should the central cockpit add, and how do we build it?] A single, glanceable, authority-aware surface that federates existing state and routes genuine changes to their rightful owners.

== Key findings

- #strong[No cockpit exists today.] The nearest surfaces are #path("subsystems/titan-quicksettings/"), #path("subsystems/titan-sysmon/"), #path("archtitan-settings/"), and #path("subsystems/titan-menu/"). Each is excellent at one job; none is an OS-wide instrument panel.
- #strong[The shell is already the federation point.] #path("subsystems/titan-shell/") hosts five lazy layer-shell overlays behind one UNIX socket and already exposes `systemCtrl`, `networkCtrl`, `bluetoothCtrl`, `audioCtrl`, `mprisCtrl`, `nightLightCtrl`, `notifModel`, `sysmon`, and `gpuModel` to QML.
- #strong[THM v3 is autonomous, not remotely controllable.] Its socket verbs are `ping`, `status`, `pressure`, `scan`, `dump`, `workloads`, `top`, `explain`, and `decisions`. `switch <profile>` and `profile` were removed. Every verb is a status query.
- #strong[The THM socket is intentionally world-connectable.] #path("titan-hwm-v3/ipc/command_server.cpp") applies `chmod(path, 0666)` and documents that read-only queries expose no write authority. There is no peer-credential check, polkit action, sudoers rule, ACL, or capability gate for THM.
- #strong[Real control authority lives elsewhere.] Power profiles (D-Bus), brightness (`brightnessctl`), game mode (`hyprctl`), network (NetworkManager polkit), and power (login1 polkit) are owned by other subsystems. The cockpit must label them correctly.
- #strong[Settings contain hardcoded status.] #path("archtitan-settings/qml/pages/SecurityPage.qml") and #path("archtitan-settings/qml/pages/SystemPage.qml") show static values such as "2", "/4", "2 running", "Inactive", and "Running" — a strong candidate for a live shared status model.
- #strong[Version and key drift must be handled.] Telemetry still reports `"version": "3.3.0"` while documentation describes v3.10; several consumers read stale keys (`cpu_temp_c`, `mem_psi_some10`). The cockpit must read nested keys and treat `version` as advisory.

== Recommendation

Implement *Titan Hub* as a sixth lazy overlay inside `titan-shell`, exposed as `titan-hub --toggle|--show|--hide`, with a left instrument rail and panes for Overview, Connectivity, Sound & Media, Quick Controls, Telemetry, THM Policy, Services, Session, Notifications, and Settings deep links. Keep it unprivileged and read-only by default. Only add authenticated control channels where an existing owner already provides one.

#callout(title: "SCOPE DISCIPLINE", color: warn)[
  The hub is a #strong[summary + launch + diagnosis] surface. It is not a second settings application and not a new hardware control plane. Every pane either (a) shows authoritative state, (b) launches an existing owner, or (c) explains a decision.
]

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= What a flight cockpit actually provides

A cockpit is designed around #strong[authority and attention], not around feature count. A pilot scans for "what is happening, what is changing, what is abnormal, what am I commanding, and where is the procedure". ArchTitan can map each class of cockpit instrument to an existing OS capability.

#tbl(
  (3.0cm, 3.6cm, 3.6cm, 5.3cm),
  ("Instrument class", "Aviation meaning", "ArchTitan analogue", "Maturity / gap"),
  (
    ("Situation awareness", "Attitude, altitude, heading — where am I now?", "Clock, session, workspace, network, focus state in Waybar / QuickSettings", "Fragmented: no single 'where am I' pane"),
    ("Engine instruments", "RPM, temperature, fuel flow — is the machine healthy?", "Sysmon gauges, GPU model, PSI and memory pressure from THM", "Strong data, split across two overlays"),
    ("Master warning / caution", "Prioritized abnormal-state light", "Notifications (SwayNC), pressure level, `last_action`", "No unified priority lanes"),
    ("Mode annunciator", "AUTOPILOT / MANUAL — who is in control?", "THM autonomous policy, focus mode, game mode, caffeine", "No explicit 'who is driving' label"),
    ("Control authority", "Yoke, throttles, switches with guarded actions", "QuickSettings toggles, settings app, power menu", "Spread across three owners; no authorization map"),
    ("Navigation & checklist", "Charts, procedures, checklists — where do I go next?", "Titan Menu, keybind help, wiki docs, settings pages", "No guided flow from symptom to page"),
    ("Comms & recording", "Radio, transponder, flight data recorder", "Notification server, journal, `titan-hwm decisions`", "Logs exist but are not presented as a timeline"),
  ),
)

== The design rule that follows

A cockpit succeeds when it #strong[ranks information by consequence]. The center of the ArchTitan cockpit must therefore be: (1) system pressure and health, (2) active autonomous decisions, (3) connectivity and session state, and (4) one-click routes to control owners. Cosmetic tiles belong at the edge, never at the center.

#callout(title: "FLIGHT-DECK TEST", color: cyan)[
  For every proposed hub tile ask: "Would a pilot want this in the first two seconds of an abnormality?" If not, it belongs in a secondary pane or in `archtitan-settings`.
]

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= ArchTitan OS surface inventory

== Current desktop surfaces

#tbl(
  (3.4cm, 4.2cm, 4.3cm, 3.6cm),
  ("Surface", "Entry point", "Current role", "Cockpit gap"),
  (
    ("Titan Shell overlays", path("subsystems/titan-shell/"), "Spotlight, QuickSettings, Sysmon, Menu, Workspace HUD", "No Overview / Services / Policy pane"),
    ("ArchTitan Settings", "`Super+comma`, `archtitan-settings`", "Detailed configuration: display, network, theme, THM-adjacent pages", "No deep links; static status rows"),
    ("QuickSettings", "`Super+N`, top-right hotzone", "Wi-Fi, Bluetooth, volume, brightness, notifications, power", "Narrow drawer; not OS-wide"),
    ("Sysmon", "left-center hotzone", "CPU/GPU/RAM gauges, sparklines, THM state", "Telemetry only; no actions"),
    ("Titan Menu", "`Super+/`, `Super+?`", "Launcher / shortcuts / help", "No guided diagnosis"),
    ("Waybar", "top panel", "Status modules incl. `custom/titan-hwm`", "No unified health module"),
    ("SwayNC", "notification center", "Notifications, header button to settings", "No cockpit button"),
    ("Hotzones", path("subsystems/titan-hotzones/configs/hotzones.toml"), "Corner/screen-edge gestures", "`bottom_center` and `bottom_left` unused"),
    ("Power menu", "`Super+Escape`", "Lock, suspend, reboot, shutdown", "Not reachable from a status surface"),
  ),
)

== Ownership diagram

#code[
```
Waybar / SwayNC / hotzones / keybinds / CLI
                 │
                 ▼
        ┌─────────────────────┐
        │   titan-shell       │  one Qt6 layer-shell process
        │  $XDG_RUNTIME_DIR/  │  titan-shell.sock + legacy aliases
        └──────────┬──────────┘
                   │  Instantiator (lazy, unload + malloc_trim)
      ┌────────────┼────────────┬────────────┬─────────────┐
      ▼            ▼            ▼            ▼             ▼
 Spotlight   QuickSettings    Sysmon       Menu     Workspace HUD
      │            │            │
      │            │            └── /run/archtitan/thm-state.json
      │            └── network / audio / bluetooth / MPRIS / notifications
      └── clipboard

Outside the shell:
  archtitan-settings  → D-Bus (power profiles), NetworkManager, display, themes
  titan-hwm-daemon    → root policy loop → cgroups → /run/archtitan/thm-state.json
  /tmp/titan_hwm.sock → read-only CLI protocol
```
]

== Entry points and collisions

- `Super+N`: QuickSettings; `Super+M`: Media HUD; `Super+Tab`: Workspace HUD; `Super+/`: Titan Menu; `Super+comma`: Settings; `Super+Escape`: power menu; `Super+Shift+H`: THM quick view; `Super+Shift+T`: THM top view.
- `Super+C` is #strong[already bound] to the code editor in #path("airootfs/etc/skel/.config/hypr/hyprland.lua") (line 132) — the earlier suggestion to use it was wrong.
- `Super+O` appears free in the Lua configuration and is the proposed cockpit key, but must be verified against both `hyprland.lua` and `hyprland.conf` and mirrored into every config tree before shipping.

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Titan Hardware Manager v3: the flight-control computer

== Identity and runtime

#tbl(
  (3.5cm, 11.0cm),
  ("Item", "Verified detail"),
  (
    ([Source], [#path("titan-hwm-v3/") — C++17 daemon/core/CLI, C++20 only for the benchmark harness]),
    ([Daemon], [#path("titan-hwm-v3/daemon/daemon.cpp") → `titan-hwm-daemon`]),
    ([CLI], [#path("titan-hwm-v3/cli/titan_hwm_cli.cpp") → binary `titan-hwm`]),
    ([Command socket], [#path("/tmp/titan_hwm.sock") — `AF_UNIX`, `SOCK_STREAM`, fixed path]),
    ([Telemetry snapshot], [#path("/run/archtitan/thm-state.json") — atomic temp-file + rename, ~1 Hz]),
    ([Environment overrides], [#key("THM_TELEMETRY_PATH") and #key("THM_ALLOW_DESTRUCTIVE_RECLAIM=1")]),
    ([Daemon flags], [`--dry-run`, `--ticks N`, `--help`]),
    ([Service], [#path("titan-hwm-v3/titan-hwm.service") — `User=root`, `Group=root`, `Restart=always`, `RestartSec=500ms`, `StartLimitInterval=0`]),
    ([Slice], [#path("titan-hwm-v3/archtitan.slice") — `Delegate=yes`, CPU/Memory/Tasks/IO accounting]),
    ([Anti-tamper], [`ExecStartPre=-/usr/bin/chattr +i /usr/local/bin/titan-hwm-daemon`; immutable guard re-locks binaries; best effort on squashfs/overlayfs]),
    ([Packaging], [`titan-hwm-v3/build.sh` copies binaries into `airootfs/usr/local/bin` and `airootfs/usr/bin`; `profiledef.sh` sets `0:0:755`]),
    ([Scheduler], [200 ms tick / 5 Hz policy loop; daemon RSS budget below 6 MB (dry-run measured 4.6 MB)]),
  ),
)

#callout(title: "WHY THESE MATTER", color: accent)[
  The daemon is root, self-healing, and writes cgroup knobs directly. The CLI is unprivileged. The socket sits in world-writable `/tmp` with mode `0666`. Those three facts together explain the permission model: the external interface must be read-only.
]

== The autonomous policy loop

THM classifies individual workloads (no static profiles in v3), reads Hyprland focus/workspace context over its IPC, evaluates PSI and load, then enforces inside the delegated `archtitan.slice`. Resource slices: `archtitan-active.slice`, `archtitan-latency.slice`, `archtitan-background.slice`, `archtitan-throttled.slice`, `archtitan-frozen.slice`.

#tbl(
  (2.7cm, 5.3cm, 4.4cm, 3.1cm),
  ("Plane", "Levers", "Process lifetime", "Cockpit implication"),
  (
    ("CPU pressure", "`cpu.weight`, `cpu.max`, `cpu.idle`, `cpuset`, governor hints, bandwidth loans", "Never kill / stop / freeze", "Display as scheduling pressure, not danger to processes"),
    ("Memory pressure", "`memory.high`, `memory.low`, `memory.oom.group`, `oom_score_adj`, cgroup freeze, pidfd reclaim", "Freeze / reclaim possible; terminate only with explicit opt-in", "Display as the only lifetime-affecting plane"),
  ),
)

#let invariants = (
  "HC-CPU-1: CPU pressure may only change scheduling — no kill, stop, freeze or protected-signal action from the CPU plane",
  "Latency slice immunity: `archtitan-latency.slice` never receives `cpu.max` or `cpu.idle`",
  "Destructive memory reclaim requires `THM_ALLOW_DESTRUCTIVE_RECLAIM=1`",
  "Hyprland IPC is the only live context source — no parallel provider, no extra socket, no hyprctl fork",
  "No I/O plane and no GPU plane; GPU stress requires explicit approval",
  "Protect first, reclaim second, terminate last",
  "Fail-closed policy: invalid decisions are sanitized before enforcement",
  "RSS budget: daemon stays below 6 MB",
  "Observed workloads are telemetry-only and never enforced",
  "Dependency shielding: `protected_by_dependents` blocks reclaim of providers",
)

#text(weight: "bold")[Safety invariants the cockpit must not imply are user toggles:]
#list(..invariants.map(i => [#cell(i)]))

== Command surface: instruments, not controls

#tbl(
  (3.2cm, 3.0cm, 7.5cm),
  ("Verb / command", "Mutates state?", "Result"),
  (
    ("`ping`", "No", "Returns `pong`; handled without taking the snapshot mutex"),
    ("`status`", "No", "Human-readable `format_status()`: pressure, weights, governor, workloads, `last_action`"),
    ("`pressure`", "No", "`format_pressure()`: levels, PSI, thresholds, reason line, enforcement state"),
    ("`scan`", "No", "Process/workload inventory and 'why workload count?' explanation"),
    ("`dump`", "No", "Full serialized `TelemetrySnapshot` JSON"),
    ("`workloads [--classified] [--observed]`", "No", "Workload table with ID, PID, WS, TYPE, STATE, CPU%, MEM, PIDS, NAME"),
    ("`top [N]`", "No", "Top N workloads by CPU% (default 10, invalid or >256 resets to 10)"),
    ("`explain <id|pid|name>`", "No", "Why a workload is classified or observed; authority annotation"),
    ("`decisions [N]`", "No", "Last N enforcement action strings (bounded log of 64)"),
    ("anything else", "No", "`titan-hwm: unknown command '<verb>'`"),
    ("CLI `slices` / `cgroups`", "No", "Reads `/sys/fs/cgroup/archtitan.slice/...` locally"),
    ("CLI `doctor`", "No", "Checks socket, telemetry age, PSI, cgroup controllers, slice delegation, Hyprland, governor"),
    ("CLI `metrics`", "No", "1 Hz TUI from `/proc/pressure/*`, cgroup memory, daemon status"),
    ("CLI `help`", "No", "Usage; explicitly notes `switch <profile>` was removed"),
  ),
)

#code[
```
printf 'pressure\n' | socat - UNIX-CONNECT:/tmp/titan_hwm.sock
printf 'dump\n'     | socat - UNIX-CONNECT:/tmp/titan_hwm.sock | jq '.pressure, .cpu, .last_action'
titan-hwm doctor
titan-hwm explain 4123
titan-hwm decisions 20
```
]

#callout(title: "NO MUTATING VERB EXISTS", color: danger)[
  There is no THM v3 socket or CLI command for profile switching, governor selection, fan curves, RGB, brightness, game mode, manual freeze/thaw/kill, cgroup migration, or power mode. Any cockpit tile claiming to do those through THM would be misleading.
]

== Telemetry flight-data recorder

`TelemetryPublisher` writes `<path>.tmp` then renames to the final path; consumers should treat empty or unparseable reads as "not ready", never as an error state. Default interval is 1000 ms. The version string is still `"3.3.0"` in `ipc/telemetry_publisher.hpp` and in the wiki example, while the documented behavior is v3.10.

#tbl(
  (3.5cm, 6.4cm, 5.6cm),
  ("Object", "Keys", "Cockpit pane"),
  (
    ("Top level", key("version, timestamp_ms, uptime_seconds, pressure, cpu, governor, workload_count, active_workloads, classified_workloads, observed_workloads, dependency, processes, top_unmanaged, last_action, workloads"), "Freshness banner, master counters"),
    ("`pressure`", key("level, psi_some_avg10, psi_full_avg10, mem_used_pct, mem_total_kb, mem_available_kb, bg_memory_high_bytes, latency_memory_high_bytes, protected_memory_low_bytes, memory_enforcement, enforcement_degraded, destructive_reclaim_enabled"), "Master caution, memory gauge, opt-in state"),
    ("`cpu`", key("psi_valid, pressure, composite_pressure, psi_some_avg10/60/300, psi_some_inst, load1, load5, load15, load_ratio, online_cpus, runnable, total, protected_weight, active_weight, latency_weight, background_weight, background_cpu_max_pct, headroom_engaged, reserved_cores, bandwidth_loan_cores, smt_isolation, isolated_cores, latency_cpuset, background_cpuset, input_feedforward, input_age_ms, background_idle, unattended_lift, temp_c, bg_nr_periods, bg_nr_throttled, bg_throttled_usec"), "Engine gauges, cpuset map, throttle trend"),
    ("`dependency`", key("summary, nodes, edges, shielded"), "Dependency shield view"),
    ("`processes`", key("seen, protected, assigned, unmanaged, hyprland_connected"), "Health / context indicator"),
    ("`top_unmanaged[]`", key("pid, comm, cpu_pct, mem_mb, reason"), "Traffic list"),
    ("`last_action`", "`null` or { decision, target, pid }", "Event / decision log"),
    ("`workloads[]`", key("id, pid, workspace, window_class, window_title, name, type, state, pids, mem_mb, cpu_pct, observed, latency_critical, throughput_bulk, gpu_feeding, dependency_providers, dependency_dependents, protected_by_dependents"), "Workload table and explanation drill-down"),
  ),
)

#callout(title: "SCHEMA RULE", color: warn)[
  Read `cpu.temp_c`, not `cpu_temp_c`; read `pressure.psi_some_avg10`, not `mem_psi_some10`. Never gate on `version == "3.10"`. Mark `observed: true` workloads as non-enforceable and render `protected_by_dependents` as a shield state, not a toggle.
]

== Permission model: who may do what

#tbl(
  (3.8cm, 5.4cm, 6.3cm),
  ("Boundary", "Implementation", "Consequence"),
  (
    ([Command socket], [`chmod("/tmp/titan_hwm.sock", 0666)`; `listen(fd, 8)`; 1024-byte request buffer], [Any local process may query; no writing possible via verbs]),
    ([Peer identity], [`accept(listen_fd_, nullptr, nullptr)` — no `SO_PEERCRED`, no UID/GID check], [No per-user permission model for THM]),
    ([Authorization services], [No polkit action, no sudoers rule, no ACL, no capability grant for THM], [Cannot delegate THM control to a UI user — there is nothing to delegate]),
    ([Daemon privilege], [`User=root`; writes `cpu.weight`, `cpu.max`, `memory.high`, `cgroup.freeze`], [All enforcement authority stays in the daemon]),
    ([System-wide grants (not THM)], [`archtitan ALL=(ALL) NOPASSWD: ALL`; login1 power actions; all NetworkManager actions], [Broad desktop convenience, but unrelated to THM policy]),
    ([Shell IPC], [#key("$XDG_RUNTIME_DIR/titan-shell.sock"), no peer authorization; legacy symlinks for five overlays], [A cockpit that drives overlays inherits no security boundary]),
    ([Config file caveat], [#path("airootfs/etc/titan-hwm/config") documented root-owned; no v3 parser found], [Treat as legacy until verified; do not expose as live control]),
  ),
)

== Controls that belong to other owners

#tbl(
  (3.6cm, 6.0cm, 5.9cm),
  ("Function", "Actual owner", "Cockpit route"),
  (
    ([Power profile], [`net.hadess.PowerProfiles` / `org.freedesktop.UPower.PowerProfiles`, `powerprofilesctl` fallback], [Settings → deep link; show current profile only]),
    ([Brightness], [`brightnessctl` / `/sys/class/backlight` in `systemcontroller.cpp`], [Quick Controls / Connectivity pane]),
    ([Game mode], [`hyprctl --batch` keywords: animations, drop shadow, blur, gaps], [Quick Controls; label as compositor effect, not THM]),
    ([Battery threshold], [udev rule granting `users` write access to `charge_control_end_threshold`], [Settings → battery page]),
    ([Network], [`org.freedesktop.NetworkManager.*` polkit rule], [Connectivity pane; deep link for changes]),
    ([Power / session], [`org.freedesktop.login1.*` polkit rule (power-off, reboot, suspend, hibernate, lock)], [Session pane; guarded buttons]),
    ([Workload enforcement], [THM autonomous loop + internal invariants], [Read-only Policy pane + `explain`]),
  ),
)

== Documentation drift to correct in the cockpit work

#tbl(
  (5.7cm, 4.1cm, 5.7cm),
  ("Stale reference", "Location", "Correct v3 fact"),
  (
    ("`titan-hwm switch system` / profile switch", path("wiki/ArchTitan-Settings.md"), "Removed in v3; no mutating CLI verb"),
    ("`titan-hwm switch system` in developer guide", path("wiki/Developer-Guide.md"), "Classifies workloads individually"),
    ("`/run/titan-hwm/telemetry.sock`", path("make_presentation.py"), "No such socket; telemetry is a JSON file"),
    ("`/tmp/titan_hwm_state`, plugin notifications over socket", path("subsystems/auto-gpu-switcher/docs/ARCHITECTURE.md"), "v1/v2 concept; current path is `/run/archtitan/thm-state.json`"),
    ("`titan-hwm profile <target>`", path("subsystems/titan-tour/src/tourcontroller.cpp"), "Verb does not exist in v3"),
    ("`cpu_temp_c`, `mem_psi_some10`", path("subsystems/titan-focus/src/pressuresampler.cpp"), "`cpu.temp_c`, `pressure.psi_some_avg10`"),
    ("Schema checks for `3.2`", path("titan-hwm-v3/benchmarks/bench_cpu_headroom.cpp"), "Docs describe v3.10; version string still 3.3.0"),
  ),
)

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Gap analysis: cockpit instruments versus this OS

#tbl(
  (2.7cm, 3.8cm, 3.6cm, 5.4cm),
  ("Cockpit element", "ArchTitan data today", "Gap", "What the hub adds"),
  (
    ("Master warning", "SwayNC notifications; `pressure.level`; `last_action`", "No prioritized common light", "Top status strip: pressure → action → notification count, colour-coded by consequence"),
    ("Attitude / trend", "Sysmon sparklines, CPU load, PSI", "No trend across CPU + memory + policy", "30-minute sparkline band with thresholds and 'why' annotation"),
    ("Engine gauges", "Sysmon gauges, `gpuModel`, THM `cpu.*`", "Two drawers, no single view", "CPU / GPU / RAM / temp gauges bound to existing controllers"),
    ("Fuel / endurance", "Battery widget in QuickSettings", "No endurance forecast", "Battery pane with power profile, threshold state, uptime"),
    ("Traffic", "`workloads[]`, `top_unmanaged[]`", "Only CLI table", "Workload strip: classified vs observed, CPU%, MEM, workspace"),
    ("Autopilot annunciator", "THM autonomous policy; focus / game / caffeine modes", "No explicit mode label", "Permanent `AUTONOMOUS · OBSERVE ONLY` badge for THM; mode chips elsewhere"),
    ("Control authority map", "QuickSettings, Settings, power menu, polkit", "No authorization legend", "Each control shows its owner and whether a gate applies"),
    ("Checklist", "Titan Menu, wiki, `titan-hwm doctor`", "No symptom → action flow", "Diagnostic card: doctor result, degraded enforcement, stale telemetry warnings"),
    ("Event log", "`decisions` (64 entries), journal", "Not visible in GUI", "Timeline pane with decision, target, PID, timestamp"),
    ("Navigation", "`Super+/` menu, keybind help", "No deep links from status", "Deep-link buttons into specific settings pages"),
    ("Comms", "Notification model in shell", "Only in QuickSettings drawer", "Notification pane in hub with DND / clear / open"),
    ([Flight recorder], [`journalctl` and telemetry JSON], [No replay view], [Snapshot card with freshness, version advisory, source paths]),
    ([Maintenance], [`titan-hwm doctor`, `slices`, `cgroups`], [CLI only], [Health panel with cgroup delegation and PSI availability]),
    ([Manual], [`archtitan-settings`], [Static status rows], [Live status model shared with hub; manual stays the manual]),
    ("Hotkeys & gestures", "Keybinds, hotzones, Waybar, SwayNC", "No cockpit entry", "`titan-hub --toggle` on `Super+O`, bottom hotzone, Waybar button, SwayNC button"),
  ),
)

#callout(title: "CENTRAL DESIGN DECISION", color: accent)[
  The hub does not copy settings pages. It answers: #strong[what is abnormal, who is in control, what changed, and where to go]. Detail remains in `archtitan-settings` and the CLI.
]

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Cockpit specification

== Placement and architecture

#tbl(
  (3.3cm, 12.2cm),
  ("Decision", "Specification"),
  (
    ("Host process", "Sixth lazy overlay inside `titan-shell`; no second long-running GUI daemon"),
    ("Why", "All state sources already live in the shell; avoids duplicate NetworkManager / PipeWire / MPRIS / notification watchers and duplicate layer-shell ownership"),
    ([Layer-shell scope], [#key("titan-hub") — anchors left/right/top/bottom, margins clearing Waybar (~52 px top, 48–64 px elsewhere), `LayerOverlay`, `exclusiveZone: 0`, keyboard `OnDemand`]),
    ("Lifecycle", "`Instantiator` (never `Loader`); inactive overlays destroyed, 500 ms unload timer, `shell.trimMemory()` → `malloc_trim(0)`"),
    ([QML module], [#path("subsystems/titan-hub/qml/"), embedded through `qrc:/hub` in `titan-shell/resources.qrc`]),
    ([C++ model], [#path("subsystems/titan-hub/src/hubstatusmodel.{h,cpp}") for live service health; optional `thmbridge.*` for telemetry and on-demand socket queries]),
    ("UI system", "Only `ArchTitan.TitanUI` TDL components and `TitanTheme.*`; no hardcoded colours in QML"),
    ([CLI contract], [#key("titan-hub --toggle | --show | --hide | --section <id>") — optional `--section <id>`; alias `titan-cockpit`]),
  ),
)

== Layout sketch

#code[
```
┌─────────────────────────────── TITAN HUB ───────────────────────────────┐
│ MASTER: PRESSURE NOMINAL   CPU 12%  MEM 41%  THM AUTONOMOUS/OBSERVE  ⏱   │
├──────────────┬────────────────────────────────────────────────────────────┤
│ OVERVIEW     │  FLIGHT DECK — at a glance                                 │
│ CONNECTIVITY │  gauges · uptime · session · SSID · volume · now playing   │
│ SOUND/MEDIA  │                                                            │
│ QUICK CTRL   │  THM POLICY — pressure · CPU PSI · memory · slices          │
│ TELEMETRY    │  workload table: classified / observed / shielded          │
│ THM POLICY   │                                                            │
│ SERVICES     │  LAST ACTION + DECISIONS timeline · doctor health           │
│ SESSION      │                                                            │
│ NOTIFICATIONS│  QUICK ACTIONS → owner labels → deep links into settings    │
│ SETTINGS     │                                                            │
├──────────────┴────────────────────────────────────────────────────────────┤
│ [Lock] [Suspend] [Power menu]        [Sysmon] [Settings] [Close (Esc)]    │
└────────────────────────────────────────────────────────────────────────────┘
```
]

== Pane-by-pane bindings

#tbl(
  (2.8cm, 6.3cm, 2.2cm, 4.2cm),
  ("Pane", "Authoritative source", "Refresh", "Action / route"),
  (
    ("Overview", "`systemCtrl`, `networkCtrl`, `audioCtrl`, `mprisCtrl`, `notifModel`", "Live / signals", "Session and notification actions"),
    ("Connectivity", "`networkCtrl`, `bluetoothCtrl`, VPN from `systemCtrl`", "Live / signals", "Quick link to NetworkManager settings"),
    ("Sound & Media", "`audioCtrl`, `mprisCtrl`", "Live / signals", "Media HUD, pavucontrol, playerctl"),
    ("Quick Controls", "`systemCtrl`: caffeine, night light, game mode, brightness, screenshot, focus", "On demand", "User-session commands; each tile names its owner"),
    ("Telemetry", "`sysmon`, `gpuModel`, THM `cpu.*` / `pressure.*`", "~1 Hz", "Open Sysmon drawer"),
    ([THM Policy], [#path("/run/archtitan/thm-state.json") + on-demand `pressure`, `scan`, `explain`, `decisions`], [1 Hz + on demand], [`explain` drill-down; no mutating verbs]),
    ([Services], [`HubStatusModel`: systemd, sockets, state files], [2–5 s], [Journal / service deep links]),
    ("Session", "`systemCtrl` lock / reboot / power menu", "On demand", "Guarded actions; power menu"),
    ("Notifications", "`notifModel`", "Live", "DND, clear, open notification"),
    ("Settings", "CLI deep links into `archtitan-settings`", "Static", "Open the correct page directly"),
  ),
)

== Authority and permission model for the hub

Four levels, made explicit in the UI:

#tbl(
  (1.4cm, 3.2cm, 4.7cm, 6.2cm),
  ("Level", "Name", "Examples", "Gate / requirement"),
  (
    ("L0", "Observe", "Telemetry, service health, decisions, notification count", "Unprivileged; read-only sources; no new authorization needed"),
    ("L1", "User-session control", "Caffeine, night light, game mode, brightness, volume, MPRIS", "Existing controllers; reversible; no root"),
    ("L2", "Privileged owner", "Power profile, network change, battery threshold, reboot", "Route to settings / polkit-owned dialogs; label the owner; audit via journal"),
    ("L3", "THM policy mutation", "Profile switch, governor, freeze, reclaim, cgroup migration", "Does not exist in v3. Requires a new authenticated channel and explicit design approval"),
  ),
)

#callout(title: "HARD SECURITY RULE", color: danger)[
  Never add mutating verbs to `/tmp/titan_hwm.sock` (mode `0666`). If L3 is ever approved, use a separate socket under `$XDG_RUNTIME_DIR`, enforce `SO_PEERCRED`, define one polkit action per operation, journal every request, and keep destructive actions opt-in as THM already does with `THM_ALLOW_DESTRUCTIVE_RECLAIM=1`.
]

== Behaviour and honesty rules

- Label THM state `AUTONOMOUS · OBSERVE ONLY` until an authenticated control API exists.
- Treat `observed: true` workloads as telemetry-only: show "NOT ENFORCED" rather than an action button.
- Render `protected_by_dependents` as a shield indicator; it is a policy result, not a user switch.
- Handle `last_action: null` as "no recent enforcement" without an error state.
- Treat `version` as advisory, tolerate `3.3.0`, and read nested keys only.
- Keep QML non-blocking: no polling loops in QML, no synchronous shell commands on the UI thread.
- Show telemetry freshness (`timestamp_ms`) and degrade gracefully when the JSON is missing or mid-rename.

== Entry points

#tbl(
  (3.0cm, 4.5cm, 8.0cm),
  ("Entry", "File", "Change"),
  (
    ([Keyboard], [#path("airootfs/etc/skel/.config/hypr/hyprland.lua") and `hyprland.conf`], [Verify `Super+O` is free, bind `titan-hub --toggle`; mirror into root and user config trees]),
    ("Menu", path("subsystems/titan-menu/data/menu.json"), "Add 'System Hub / Cockpit' entry under Panels or Shortcuts"),
    ("Hotzone", path("subsystems/titan-hotzones/configs/hotzones.toml"), "Use empty `bottom_center`; optionally `bottom_left` for services"),
    ("Waybar", path("airootfs/etc/skel/.config/waybar/config"), "Add `custom/titan-hub`: click toggles, right-click opens services, JSON tooltip with health"),
    ("SwayNC", path("airootfs/etc/skel/.config/swaync/config.json"), "Add header-grid button alongside settings"),
    ("CLI", path("airootfs/usr/local/bin/titan-hub"), "Wrapper forwarding to `titan-shell --hub|--toggle-hub|--show-hub|--hide-hub`"),
    ("Sandbox", path("airootfs/usr/local/bin/titan-exec-hook"), "Allowlist `titan-hub` / `titan-cockpit` like other shell UI commands"),
  ),
)

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Implementation plan

== Phase overview

#tbl(
  (1.5cm, 3.2cm, 5.6cm, 5.2cm),
  ("Phase", "Goal", "Deliverables", "Exit criteria"),
  (
    ("0", "Baseline audit", "Fix config drift; verify keybind collisions; record current telemetry version", "All three config trees identical; consistency scripts pass"),
    ("1", "Shell overlay MVP", "Controller properties, IPC verbs, CLI flags, `HubWindow.qml`, wrapper", "`titan-hub --toggle` opens and closes a centered overlay; overlay unloads"),
    ("2", "Telemetry federation", "`HubStatusModel`, THM bridge, nested JSON keys, THM Policy pane", "Live pressure, workloads, decisions, doctor; no stale-key reads"),
    ("3", "Desktop wiring", "Keybind, menu, hotzone, Waybar, SwayNC, layer rules", "All five entry points open the hub"),
    ("4", "Authority & deep links", "Settings CLI page selection; live status in settings; L0–L3 labels", "No misleading controls; deep links land on correct pages"),
    ("5", "Docs, CI, ISO", "Wiki pages, validation, binary staging, profile permissions", "ISO rebuild succeeds with hub included"),
    ("6", "Optional extraction", "Standalone LayerShell app only if isolation is required", "Same CLI contract preserved"),
  ),
)

== Phase 1 — controller and IPC

#path("subsystems/titan-shell/src/shellcontroller.h") additions:

#code[
```
Q_PROPERTY(bool hubActive READ hubActive WRITE setHubActive NOTIFY hubActiveChanged)
Q_PROPERTY(QString pendingHubSection READ pendingHubSection WRITE setPendingHubSection ...)

Q_INVOKABLE void registerHubWindow(QObject *window);
void toggleHub(); void showHub(); void hideHub();
signals:
  void hubActiveChanged();
  void reqHubToggle(); void reqHubShow(); void reqHubHide();
```
]

#path("subsystems/titan-shell/src/shellipc.cpp") dispatch additions: `hub-toggle`, `hub-show`, `hub-hide`; optional `hub:<section>`. #path("subsystems/titan-shell/src/main.cpp") gains CLI flags and connects IPC signals to `ShellController`; `resources.qrc` gains a `qresource prefix="/hub"`.

#path("subsystems/titan-shell/qml/ShellRoot.qml") adds a sixth `Instantiator` following the existing pattern exactly:

#code[
```
property Instantiator hubInst: Instantiator {
  active: shell.hubActive
  model: 1
  delegate: Qt.createComponent("qrc:/hub/qml/HubWindow.qml")
  onObjectAdded: (index, item) => {
    shell.registerHubWindow(item)
    if (shell.pendingHubSection) item.section = shell.pendingHubSection
    shell.pendingHubSection = ""
    item.openHub()
  }
}
property Timer hubUnload: Timer {
  interval: 500
  onTriggered: {
    const w = root.hubInst.object
    if (w && !w.hubOpen) { shell.hubActive = false; shell.trimMemory() }
  }
}
```
]

== Phase 2 — THM bridge and service model

Recommended files:

#tbl(
  (6.4cm, 9.1cm),
  ("File", "Responsibility"),
  (
    (path("subsystems/titan-hub/src/hubstatusmodel.{h,cpp}"), "Poll systemd user/system services, sockets, and state files; expose a QAbstractListModel with name, state, source, detail"),
    (path("subsystems/titan-hub/src/thmbridge.{h,cpp}"), "Read `THM_TELEMETRY_PATH` / default JSON with nested-key parser; optional on-demand socket queries (`pressure`, `scan`, `decisions`, `explain`) with timeouts"),
    (path("subsystems/titan-hub/qml/components/HubSectionRail.qml"), "Left navigation rail"),
    (path("subsystems/titan-hub/qml/components/HubOverviewCard.qml"), "Master status strip and gauges"),
    (path("subsystems/titan-hub/qml/components/HubThmPanel.qml"), "Pressure, workloads, dependency shield, decision timeline, doctor badge"),
    (path("subsystems/titan-hub/qml/components/HubServiceRow.qml"), "One live service row"),
    (path("subsystems/titan-hub/qml/components/HubQuickActionTile.qml"), "Owner-labelled quick action"),
    (path("subsystems/titan-hub/qml/HubWindow.qml"), "Root overlay window composing all panes"),
  ),
)

#callout(title: "REUSE FIRST", color: cyan)[
  Use `ThmReader` from #path("subsystems/titan-sysmon/src/thmstate.cpp") as the reference implementation for the nested-key reader. Do not write a second flat-key parser; that is exactly how `titan-focus` drifted.
]

== Phase 3 — wiring and layer rules

- Add `Super+O` in both `hyprland.lua` and `hyprland.conf`, then sync `airootfs/etc/skel`, `airootfs/root`, and `airootfs/home/archtitan` copies.
- Add layer rule for namespace `titan-hub`: `blur = true`, `ignore_alpha = 0.05`, following the `titan-sysmon` rule.
- Add menu entry, hotzone, Waybar module, and SwayNC header button.
- Add wrapper script:

#code[
```
#!/usr/bin/env bash
SHELL_BIN="$(command -v titan-shell 2>/dev/null || echo /usr/local/bin/titan-shell)"
if [[ "$*" == *"--show"* ]]; then exec "$SHELL_BIN" --show-hub
elif [[ "$*" == *"--hide"* ]]; then exec "$SHELL_BIN" --hide-hub
else exec "$SHELL_BIN" --hub; fi
```
]

== Phase 4 — settings integration

- Add CLI page selection to #path("archtitan-settings/src/main.cpp") and use it in #path("archtitan-settings/qml/Main.qml"), e.g. `archtitan-settings --page network`.
- Replace static strings in #path("archtitan-settings/qml/pages/SecurityPage.qml") and #path("archtitan-settings/qml/pages/SystemPage.qml") with the shared status model or a canonical JSON status file produced by one helper.
- Document the owner of each control next to the control itself.

== Phase 5 — validation and shipping

#code[
```
python3 scripts/self-test.py
python3 scripts/colour-lint.py
python3 scripts/palette-parity.py
python3 scripts/config-drift.py
python3 scripts/contrast-audit.py

# build shell, then stage artifacts into the ISO tree
cp <build>/titan-shell airootfs/usr/local/bin/titan-shell
install -m 755 titan-hub airootfs/usr/local/bin/titan-hub
# verify profiledef.sh permissions, then rebuild the ISO
```
]

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Validation and acceptance

== Automated checks

Most recent observed state: `config-drift.py` reported divergence in `.config/hypr/hyprland.conf` and `.config/hypr/hyprland.lua` between `skel`, `root`, and `live` trees (exit code 1). Reconcile before shipping.

#tbl(
  (4.5cm, 4.8cm, 6.2cm),
  ("Check", "What it enforces", "Hub-specific risk"),
  (
    (`colour-lint.py`, "No hardcoded colours in QML", "New panes must use `TitanTheme.*`"),
    (`palette-parity.py`, "TDL / QSS palette parity", "Owner badges and status pills must use theme colours"),
    (`contrast-audit.py`, "Text contrast", "Dense telemetry text on glass panels"),
    (`config-drift.py`, "Config tree parity", "Keybind and layer rules must exist in all trees"),
    (`self-test.py`, "General UI self-tests", "Overlay registration and CLI contract"),
    (`ui-consistency.yml`, "CI enforcement of the above", "CI must pass before merge"),
  ),
)

== Manual acceptance checklist

#tbl(
  (11.0cm, 4.5cm),
  ("Acceptance criterion", "Verified"),
  (
    ("`titan-hub --toggle` opens a centered, blurred layer-shell surface below Waybar", "☐"),
    ("Second toggle closes it; after ~500 ms the window is destroyed and memory trimmed", "☐"),
    ("No hardcoded colours; all text passes contrast audit", "☐"),
    ("Master strip shows pressure, CPU/MEM, THM mode label, notification count", "☐"),
    ("THM panel reads nested keys; `version: 3.3.0` does not break parsing", "☐"),
    ("`observed` workloads display 'NOT ENFORCED'; no fake control buttons", "☐"),
    ("`last_action: null` renders as 'no recent enforcement'", "☐"),
    ("Decision timeline comes from `decisions [N]`, not invented text", "☐"),
    ("Services pane shows live systemd / socket state, not hardcoded 'Running'", "☐"),
    ("Every privileged action routes to its owner with a visible authorization label", "☐"),
    ("Settings deep links open the correct page", "☐"),
    ("Super+O, menu, hotzone, Waybar and SwayNC all open the hub", "☐"),
    ("All three Hyprland config trees are identical", "☐"),
    ("Rebuilt ISO contains the new shell binary and wrapper with correct permissions", "☐"),
  ),
)

== Shipping checklist

1. Build `titan-shell` and copy the binary to #path("airootfs/usr/local/bin/titan-shell").
2. Install #path("airootfs/usr/local/bin/titan-hub") (and optional `titan-cockpit` alias) with mode 0755.
3. Add explicit permission entries in #path("profiledef.sh") for new binaries.
4. Sync config changes across `etc/skel`, `root`, and `home/archtitan`.
5. Create #path("wiki/Titan-Hub.md"); update Architecture, Desktop-Environment, Roadmap, QuickSettings, Menu, Sysmon, Hotzones, Building-the-ISO, and settings docs; fix stale keybind docs.
6. Rebuild the ISO; verify the hub in a QEMU boot before release.

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Risks and decisions

#tbl(
  (3.4cm, 5.3cm, 6.8cm),
  ("Risk", "Impact", "Mitigation"),
  (
    ("Hub QML crash in `titan-shell`", "All five existing overlays go down", "Small isolated `HubWindow.qml`; no blocking QML; test before enabling; keep overlay lazy"),
    ("THM version / schema drift", "Wrong gauges or false alarms", "Nested-key parser; version advisory; reuse `ThmReader`; freshness display"),
    ("Permission confusion", "Users expect THM controls that do not exist", "Visible `AUTONOMOUS · OBSERVE ONLY` badge; owner labels; no L3 tiles"),
    ("Config drift", "Hotkey works in one profile only", "Sync all three config trees; `config-drift.py` in CI"),
    ([Keybind collision], [Super+C is VS Code; other Super keys are taken], [Use Super+O after verifying both config formats]),
    ("Stale telemetry", "Cockpit shows confidently wrong state", "Show `timestamp_ms`, degrade on mid-rename reads, mark missing data"),
    ("Second settings copy", "Maintenance burden and contradictory UI", "Deep links + shared status model; no duplicated pages"),
    ("Future L3 controls", "Security regression if added to the 0666 socket", "Separate authenticated channel, polkit per action, journal audit, opt-in destructive operations"),
  ),
)

== Decisions requested before implementation

1. #strong[Integration]: shell overlay (recommended) or an explicitly isolated standalone app?
2. #strong[Scope]: v1 = glanceable cockpit + THM policy + health + deep links (recommended), or should the hub absorb full settings pages?
3. #strong[Key]: confirm `Super+O` as the cockpit key, or choose another free chord.
4. #strong[THM controls]: confirm v1 is read-only; any L3 control requires a separate security design document.

#callout(title: "NEXT ACTION", color: accent)[
  Approve the four decisions, then start Phase 0/1: reconcile configs, add `hubActive` + IPC + `HubWindow.qml`, and stage the rebuilt shell into the ISO tree. Keep THM as an instrument, not a lever.
]

#pagebreak()

// ═══════════════════════════════════════════════════════════════════════
= Appendix A — key file inventory

#tbl(
  (7.0cm, 8.5cm),
  ("Path", "Role"),
  (
    (path("subsystems/titan-shell/src/shellcontroller.h/.cpp"), "Overlay state, activation, layer-shell registration, memory trim"),
    (path("subsystems/titan-shell/src/shellipc.cpp"), "UNIX socket command dispatch"),
    (path("subsystems/titan-shell/qml/ShellRoot.qml"), "Lazy Instantiator host for all overlays"),
    (path("subsystems/titan-shell/resources.qrc"), "QML resource prefixes"),
    (path("titan-ui/qml/style/TitanTheme.qml"), "Theme singleton — the only colour source in QML"),
    (path("archtitan-settings/src/main.cpp"), "Settings entry; needs page-selection deep links"),
    (path("archtitan-settings/qml/pages/SecurityPage.qml"), "Static status strings to replace"),
    (path("archtitan-settings/qml/pages/SystemPage.qml"), "Static 'Running' rows to replace"),
    (path("subsystems/titan-quicksettings/qml/QuickSettingsWindow.qml"), "Widget patterns to reuse"),
    (path("subsystems/titan-sysmon/src/thmstate.cpp"), "Canonical nested THM JSON reader"),
    (path("subsystems/titan-menu/data/menu.json"), "Menu entries"),
    (path("subsystems/titan-hotzones/configs/hotzones.toml"), "Hotzone map"),
    (path("titan-hwm-v3/daemon/daemon.cpp"), "Policy loop, command handler, formatters"),
    (path("titan-hwm-v3/ipc/command_server.cpp"), "0666 read-only socket server"),
    (path("titan-hwm-v3/ipc/telemetry_publisher.cpp"), "1 Hz atomic JSON publisher"),
    (path("titan-hwm-v3/docs/THM_V3_STATUS_AND_ROADMAP.md"), "Authoritative invariants and roadmap"),
    (path("wiki/Titan-Hardware-Manager.md"), "Public THM v3 description"),
    (path("airootfs/usr/local/bin/titan-hwm-waybar"), "Waybar JSON consumer of THM telemetry"),
    (path("airootfs/etc/skel/.config/waybar/config"), "Status bar modules and click handlers"),
    (path("profiledef.sh"), "ISO file permission declarations"),
  ),
)

= Appendix B — quick reference

#tbl(
  (5.0cm, 10.5cm),
  ("Topic", "Reference"),
  (
    ([Hub CLI], [#key("titan-hub --toggle | --show | --hide | --section <id>")]),
    ([Shell IPC], [#key("$XDG_RUNTIME_DIR/titan-shell.sock") — `hub-toggle`, `hub-show`, `hub-hide`]),
    ([THM socket], [#key("/tmp/titan_hwm.sock") — `ping`, `status`, `pressure`, `scan`, `dump`, `workloads`, `top`, `explain`, `decisions`]),
    ([THM telemetry], [#key("/run/archtitan/thm-state.json") — nested `pressure.*`, `cpu.*`, `dependency`, `workloads[]`]),
    ([THM env], [#key("THM_TELEMETRY_PATH") and #key("THM_ALLOW_DESTRUCTIVE_RECLAIM=1")]),
    ("Safety", "CPU plane never kills; memory plane may freeze/reclaim; destructive reclaim opt-in"),
    ("Authority badge", "`AUTONOMOUS · OBSERVE ONLY` until an authenticated control API exists"),
  ),
)

= Appendix C — glossary

#tbl(
  (3.6cm, 11.9cm),
  ("Term", "Meaning in this document"),
  (
    ("Cockpit / Hub", "Proposed central OS control room; a lazy `titan-shell` overlay named `titan-hub`"),
    ("Master warning", "Top status strip prioritising pressure, enforcement actions, and notifications"),
    ("Mode annunciator", "Visible statement of who is in control — THM autonomous, focus mode, game mode"),
    ("THM", "Titan Hardware Manager v3; root-run autonomous workload and resource policy daemon"),
    ("PSI", "Pressure Stall Information from `/proc/pressure/*`; CPU and memory pressure signals"),
    ("Classified workload", "Matched a development signal; eligible for policy enforcement"),
    ("Observed workload", "Telemetry only; never throttled, frozen or reclaimed"),
    ("Dependency shield", "`protected_by_dependents`: reclaim blocked because other workloads depend on it"),
    ("L0–L3", "Hub authority levels: observe, user-session control, privileged owner, THM mutation"),
    ("TDL", "Titan Design Language; `ArchTitan.TitanUI` QML components and `TitanTheme`"),
  ),
)

#v(0.6cm)
#align(center)[
  #text(size: 9pt, fill: slate)[End of dossier — ArchTitan OS Central Cockpit / Titan Hub — Revision 1.0]
]
