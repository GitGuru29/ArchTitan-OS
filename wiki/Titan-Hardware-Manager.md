<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Hardware Manager (`titan-hwm`)

The **Titan Hardware Manager (`titan-hwm`)** is ArchTitan OS's autonomous background resource management service. Written in C++, THM monitors CPU, memory, I/O, and thermal load to keep interactive desktop sessions smooth while heavy developer workloads (compilers, editors, containers, and local services) run in the background.

---

## Overview

- **Autonomous Operation**: Runs continuously as a systemd service (`titan-hwm.service`) under `archtitan.slice` with no manual profile switching required.
- **Desktop Integration**: Coordinates with the Wayland/Hyprland session and streams status telemetry to **Waybar**, **Titan System Monitor (`titan-sysmon`)**, and **TitanFetch**.
- **Safe Defaults**: Protects critical system daemons, audio pipelines, and active interactive work from disruptive resource contention.

---

## CLI & Operator Commands (`titan-hwm`)

The daemon exposes a local control socket and publishes live telemetry to `/run/archtitan/thm-state.json` for desktop consumers.

```bash
# Check systemd service status
systemctl status titan-hwm

# Query current daemon status
titan-hwm status

# Display live terminal telemetry metrics
titan-hwm metrics

# Inspect recent service logs
journalctl -u titan-hwm -b --no-pager -n 50
```

### Desktop Shortcuts & Waybar Integration

| Trigger | Action |
| :--- | :--- |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>H</kbd> | Open **THM Quick View** (`titan-hwm status` & recent `scan` in Kitty) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>T</kbd> | Open **THM Top 15** workload summary (`titan-hwm top 15`) |
| Left-click `THM` module in Waybar | Show live status & recent tracked workloads |
| Right-click `THM` module in Waybar | Run `titan-hwm scan` summary |

---

## System Integration Paths

| Path | Purpose |
| :--- | :--- |
| `/usr/local/bin/titan-hwm-daemon` | Autonomous resource manager daemon executable |
| `/usr/local/bin/titan-hwm` | CLI utility for status and telemetry queries |
| `/usr/local/bin/titan-hwm-waybar` | Waybar status indicator helper |
| `/etc/titan-hwm/config` | System-level configuration file |
| `/etc/systemd/system/archtitan.slice` | Systemd cgroup delegation slice |
| `/etc/systemd/system/titan-hwm.service` | Systemd service unit |
| `/tmp/titan_hwm.sock` | Local UNIX domain IPC socket |
| `/run/archtitan/thm-state.json` | Live telemetry state consumed by `titan-sysmon`, `titanfetch`, and Waybar |

---

## Source Access (Private Submodule)

THM source code, internal architecture documentation, and test/benchmark harnesses are maintained in a private Git submodule mounted at `titan-hwm-v3/` in the ArchTitan OS repository.

Authorized maintainers with repository access can initialize and build THM locally:

```bash
git submodule update --init titan-hwm-v3
cd titan-hwm-v3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

---

## License

Unlike general ArchTitan OS project files (which are licensed under the [Apache License 2.0](https://github.com/GitGuru29/ArchTitan-OS/blob/main/LICENSE)), the **Titan Hardware Manager (THM)** source code, internal architecture documentation, and future development in `titan-hwm-v3/` are **Proprietary — All Rights Reserved** (Copyright © Siluna Dangalla / `@GitGuru29`). No open-source license or patent license is granted for the private THM codebase.
