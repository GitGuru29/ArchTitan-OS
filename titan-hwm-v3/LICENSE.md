# Titan Hardware Manager (THM) v3 — Licensing Architecture

Copyright © 2024–2026 ArchTitan OS Authors & Contributors.

The Titan Hardware Manager (THM) suite is distributed under strong copyleft licenses from the GNU General Public License family, structured into tiers according to architectural complexity, kernel privilege requirements, and system uniqueness.

---

## 1. High-Complexity Core & System Daemon (GNU AGPL v3 or later)

The core hardware governor, background system daemon, cgroup v2 enforcement planes, predictive PSI memory pressure reclaim algorithms, process dependency graphs, and IPC communication buses are licensed under the **GNU Affero General Public License Version 3 or later** (`AGPL-3.0-or-later`):

* **Daemon**: `daemon/` (`titan-hwm-daemon`)
* **Core Governance**: `core/` (`protected_registry`, `signal_utils`, `types`)
* **Enforcement Plane**: `enforcement/` (`cgroup_controller`, `enforcement_plane`)
* **Policy & Memory Reclaim**: `policy/` (`policy_engine`, `reclaim_engine`)
* **Workload Topology & Dependency Graph**: `workload/` (`dependency_graph`, `ownership_graph`, `workload_manager`)
* **Hardware & Pressure Metrics**: `resources/` (`pressure_level`, `io_pressure`, `smt_topology`, `input_feedforward`)
* **Heuristics & Workload Classification**: `classifier/` (`fusion_classifier`, `execution_detector`)
* **IPC Infrastructure**: `ipc/` (`command_server`, `telemetry_publisher`, `workspace_monitor`)

### Why AGPL-3.0-or-later?
The kernel-level cgroups v2 integration, tree-based PID recycling immunity via pidfd, and non-linear memory pressure mitigation represent high-rarity, proprietary-sensitive system software. The GNU AGPL ensures that any organization or vendor hosting, modifying, or delivering THM's services across a network, container bridge, or private cloud interface MUST make the complete corresponding source code available under the same copyleft terms.

See [COPYING.AGPL](COPYING.AGPL) or [LICENSE](LICENSE) for the full license text.

---

## 2. Client Tools, Integration Scripts & Test Suites (GNU GPL v3 or later)

User-facing command-line utilities, status reporting tools, desktop integration plugins, and benchmark harnesses are licensed under the **GNU General Public License Version 3 or later** (`GPL-3.0-or-later`):

* **CLI Client**: `cli/` (`titan_hwm_cli.cpp` / `titan-hwm`)
* **Waybar Module**: `airootfs/usr/local/bin/titan-hwm-waybar`
* **First-Run Experience**: `airootfs/usr/local/bin/titan-thm-first-run`
* **Benchmark Harnesses**: `benchmarks/` (`bench_cpu_headroom.cpp`, shell suites)
* **Unit & Integration Tests**: `tests/` (`test_runner.cpp`)
* **Build Definitions**: `CMakeLists.txt`, `build.sh`

### Interoperability Under GPLv3 Section 13
Section 13 of the GNU General Public License Version 3 explicitly permits linking and combining GPL-licensed code with AGPL-licensed code into a unified system, preserving copyleft guarantees across both tiers while enabling clean client-server isolation.

See [COPYING](COPYING) for the full license text.

