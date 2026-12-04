# Titan Hardware Manager (THM)

> **Owner:** [@GitGuru29](https://github.com/GitGuru29)  
> **Subsystem:** Titan Hardware Manager  
> **Language:** C++  
> **Status:** ✅ Active Development (Private Submodule)

## Overview

Titan Hardware Manager (THM) is the autonomous background resource management subsystem of ArchTitan OS. It monitors system CPU, memory, I/O, and thermal conditions to maintain interactive desktop responsiveness under heavy developer workloads, exposing a CLI (`titan-hwm`), Waybar indicator, and telemetry stream for `titan-sysmon`.

## User-Facing Features

- Autonomous background resource management (`titan-hwm.service`)
- CPU, memory, I/O, and thermal telemetry reporting
- CLI inspection (`titan-hwm status`, `titan-hwm metrics`)
- Waybar status integration (`titan-hwm-waybar`)
- Session guard (`archtitan-session-guard`)

## Canonical Source (Private Submodule)

THM source code, internal architecture docs, and benchmark suites live in the private Git submodule mounted at `titan-hwm-v3/`.

Authorized maintainers can initialize and build the submodule locally:

```bash
git submodule update --init titan-hwm-v3
cd titan-hwm-v3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

## Folder Structure

```
subsystems/titan-hwm/         ← public integration & config stubs only
├── configs/                  ← Default config files shipped into the OS
└── README.md
```

## Related

- User & Operator Guide: [`/wiki/Titan-Hardware-Manager.md`](../../wiki/Titan-Hardware-Manager.md)

## License

**Proprietary — All Rights Reserved.**

The Titan Hardware Manager (THM) source code, internal documentation, and related assets in the private `titan-hwm-v3/` repository are proprietary and confidential to Siluna Dangalla (`@GitGuru29`). No open-source license or patent license is granted for the private THM codebase.
