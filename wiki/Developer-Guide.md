<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Developer Guide

Welcome to the **ArchTitan OS Developer Guide**. This document outlines the repository layout, build environments, local iteration workflows, TDL rules, and contribution practices for developers working on ArchTitan OS.

---

## Repository Tree Overview

```
ArchTitan-OS/
├── .github/                 # GitHub CI workflows & repo governance
│   ├── CODEOWNERS           # Automated review assignment for protected OS files
│   ├── pull_request_template.md # PR validation checklist
│   └── workflows/           # build-iso.yml, deploy-wiki.yml, ui-consistency.yml
├── airootfs/                # Rootfs overlay copied into the ISO image
│   ├── etc/
│   │   ├── skel/.config/    # Default user dotfiles (Hyprland, Waybar, Kitty, Fish, etc.)
│   │   ├── systemd/system/  # Custom systemd units & target wants
│   │   ├── titanpkg/        # tpac global config & repo definitions
│   │   ├── titan-hwm/       # THM configuration
│   │   └── titan-sandbox/   # Sandbox security policies
│   └── usr/
│       └── local/bin/       # Pre-installed helper scripts, tpac, tpac-tui & binaries
├── assets/                  # Canonical ArchTitan OS branding assets (logo.png, logo-mark.png)
├── archtitan-settings/      # ArchTitan Settings C++/Qt6 control center source
├── docs/                    # Public OS & subsystem planning documents
├── efiboot/                 # EFI boot image staging
├── grub/                    # GRUB bootloader configuration & unicode fonts
├── sandbox/                 # Titan Sandbox C++ daemon & policy loader source
├── scripts/                 # Build/staging helpers (install-titan-pm.sh, seed-titan-pm-db.sh, TDL lints)
├── subsystems/              # Modular OS & group subsystems
│   ├── README.md            # Subsystem index & contribution rules
│   ├── archtitan-guard/     # Display manager & pacman integrity guard
│   ├── auto-gpu-switcher/   # Auto GPU Switcher
│   ├── titan-adaptive-wallpaper/ # OKLab theme-adaptive wallpaper engine
│   ├── titan-ai/            # TITAN AI unified C++ assistant
│   ├── titan-fetch/         # TitanFetch subsystem integration
│   ├── titan-focus/         # TitanFocus advisory developer ergonomics engine
│   ├── titan-hotzones/      # Pointer dwell daemon & Zone OSD
│   ├── titan-hwm/           # Titan Hardware Manager integration docs
│   ├── titan-media-hud/     # Titan Media HUD Dynamic Island
│   ├── titan-menu/          # Central command palette
│   ├── titan-mirror/        # TITAN Mirror (Team Subsystem)
│   ├── titan-pm/            # Titan Package Manager (tpac / titanpkg) Git submodule
│   ├── titan-powermenu/     # Native Qt6 session & power menu
│   ├── titan-quicksettings/ # Redesigned Control Center & Titan Pulse
│   ├── titan-sandbox/       # Titan Sandbox & AUR shield integration
│   ├── titan-settings/      # Titan Settings integration
│   ├── titan-share/         # TITAN Share (Team Subsystem)
│   ├── titan-shell/         # ArchTitan shell & compositor glue
│   ├── titan-spotlight/     # Spotlight launcher, calculator & clipboard manager
│   ├── titan-sysmon/        # LayerShell telemetry sidebar
│   ├── titan-task-manager/  # TITAN Task Manager (Team Subsystem)
│   ├── titan-tour/          # Titan Tour v2 onboarding overlay
│   ├── titan-wallpaper-picker/ # Visual wallpaper gallery
│   └── titan-workspace-hud/ # 10-workspace Mission Control HUD
├── titan-hwm-v3/            # Titan Hardware Manager private Git submodule (proprietary)
├── titan-ui/                # Titan Design Language (TDL) QML module & TitanPalette.h
├── titanfetch-src/          # TitanFetch C++/Qt6 source code
├── wiki/                    # Project Wiki documentation (auto-deployed to GitHub Wiki)
├── install.sh               # Local host installation script
├── packages.x86_64          # Official Arch package manifest for pacstrap
├── pacman.conf              # Pacman repository configuration for ISO build
├── profiledef.sh            # archiso profile metadata, compression & permissions
└── run-vm.sh                # QEMU / KVM helper script with ISO auto-detection
```

---

## Team Ownership & Subsystem Division

Each subsystem folder under `subsystems/` follows a standardized layout:

```
subsystems/<subsystem-name>/
├── src/        ← Source code
├── tests/      ← Unit & integration tests
├── docs/       ← Subsystem documentation
├── configs/    ← Default configs for OS integration
└── README.md   ← Subsystem overview & build instructions
```

### Assignment Matrix

| Subsystem / Application | Assigned Owner | Role | Location |
| :--- | :--- | :--- | :--- |
| **Titan Package Manager (`tpac`)** | @GitGuru29 (Lead) | Ecosystem PM | `subsystems/titan-pm/` |
| **Titan Hardware Manager** | @GitGuru29 (Lead) | Lead Subsystem | `titan-hwm-v3/` & `subsystems/titan-hwm/` |
| **Titan Design Language (TDL)** | @GitGuru29 (Lead) | UI Library | `titan-ui/` |
| **Titan Quick Settings / Control Center** | @GitGuru29 (Lead) | Desktop Shell | `subsystems/titan-quicksettings/` |
| **Titan System Monitor** | @GitGuru29 (Lead) | Desktop Overlay | `subsystems/titan-sysmon/` |
| **TitanFetch** | @GitGuru29 (Lead) | Lead Subsystem | `subsystems/titan-fetch/` & `titanfetch-src/` |
| **Titan Sandbox & AUR Shield** | @GitGuru29 (Lead) | Security | `subsystems/titan-sandbox/` & `sandbox/` |
| **Titan Media HUD** | @GitGuru29 (Lead) | Desktop Overlay | `subsystems/titan-media-hud/` |
| **Titan Browser** | @GitGuru29 (Lead) | Core App *(Under Modification)* | Archived at tag `archive/titan-browser` |
| **ArchTitan Settings** | @GitGuru29 (Lead) | Core Application | `archtitan-settings/` & `subsystems/titan-settings/` |
| **Auto GPU Switcher** | @GitGuru29 (Lead) | Lead Subsystem | `subsystems/auto-gpu-switcher/` |
| **TITAN AI** | @Kaveesha23dil | Group Subsystem | `subsystems/titan-ai/` |
| **TITAN Task Manager** | Anuradhi-Gunawardhana | Group Subsystem | `subsystems/titan-task-manager/` |
| **TITAN Share** | Zumrahassan222 | Group Subsystem | `subsystems/titan-share/` ([Titan Share](Titan-Share)) |
| **TITAN Mirror** | Zumrahassan222 | Group Subsystem | `subsystems/titan-mirror/` |

---

## Development Environment Setup

### Required Packages (Arch Host)

```bash
sudo pacman -S --needed \
    archiso git base-devel cmake qt6-base qt6-declarative qt6-wayland \
    layer-shell-qt python qemu-desktop edk2-ovmf virt-viewer
```

---

## Local Component Iteration Workflows

### 1. Titan Package Manager (`tpac` / `tpac-tui`)

```bash
# Sync staged airootfs files from subsystems/titan-pm/
./scripts/install-titan-pm.sh

# Run unit tests inside the Titan-pm submodule
cd subsystems/titan-pm
python3 -m unittest discover -s tests
```

### 2. Titan Quick Settings / Control Center (`titan-quicksettings`)

```bash
cd subsystems/titan-quicksettings
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/titan-quicksettings
```

### 3. Titan System Monitor (`titan-sysmon`)

```bash
cd subsystems/titan-sysmon
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/titan-sysmon
```

### 4. ArchTitan Settings (`archtitan-settings`)

```bash
cd archtitan-settings
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/archtitan-settings
```

### 5. Titan Hardware Manager (`titan-hwm` — Authorized Maintainers)

`titan-hwm-v3/` is maintained in a private Git submodule (Proprietary — All Rights Reserved). Authorized maintainers can initialize, compile, and install it locally:

```bash
git submodule update --init titan-hwm-v3
./install.sh
```

### 6. Live ISO Testing via QEMU

```bash
sudo rm -rf tmp-work out
sudo mkarchiso -v -w tmp-work/ -o out/ ./
./run-vm.sh
```

---

## Coding Standards & Conventions

- **C++**: C++17 or C++20 standard. Prefer async `QProcess` / non-blocking D-Bus over blocking `waitForFinished()` on UI threads.
- **IPC & Sockets**: Handle socket write errors gracefully and clean up socket files on `SIGINT`/`SIGTERM`.
- **Systemd**: System services use `Type=simple` or `Type=exec` and log to `journald`.
- **Shell Scripts**: Pass `shellcheck` with zero warnings and proper error handling.
- **Zero Private THM Leaks**: Never stage or commit `titan-hwm-v3` sources, binaries, or proprietary internals into public branches.

---

## Titan Design Language (TDL) & UI Changes

Every user-facing surface draws from a single palette: **Catppuccin Mocha** surfaces with a wallpaper-adaptive accent.

### Token sources (single source of truth)

| Consumer | File | Notes |
| :--- | :--- | :--- |
| QML apps | `titan-ui/qml/style/TitanTheme.qml` | `import ArchTitan.TitanUI`; colour tokens bind live from `~/.config/archtitan/theme.json`. |
| Qt Widgets apps | `titan-ui/include/TitanPalette.h` | Header-only; `TitanPalette::qss("@token")` substitutes `@token` / `@tokenRGB`. |
| Pre-login / installer / boot | `airootfs/usr/share/sddm/…`, `airootfs/etc/calamares/…`, `airootfs/usr/share/grub/…` | Inline the Mocha baseline — lint-guarded in CI. |

### Rules

- **Never hard-code a colour.** Use `TitanTheme.*` in QML and `TitanPalette::*` in C++/QSS.
- **Data exceptions:** Mark swatch/label pairs with `// tdl-allow` or list the file in `scripts/colour-allow.txt`.
- **Keep header copies identical:** `scripts/palette-parity.py` enforces parity with `titan-ui/include/TitanPalette.h`.

### Before you push

```bash
python3 scripts/self-test.py && python3 scripts/colour-lint.py \
  && python3 scripts/palette-parity.py && python3 scripts/config-drift.py \
  && python3 scripts/contrast-audit.py
```

---

## Submitting Pull Requests & Governance

1. **Branching**: Create a dedicated branch off `main`: `git checkout -b feat/subsystem-name`.
2. **Scoping**: Work exclusively inside your assigned `subsystems/<name>/` directory.
3. **OS Core Protection**: Core OS files (`airootfs/`, `efiboot/`, `grub/`, `profiledef.sh`, `packages.x86_64`, `install.sh`) are protected via `.github/CODEOWNERS` and require `@GitGuru29` approval.
4. **PR Checklist**: Complete `.github/pull_request_template.md` and ensure CI passes.
5. **Validation**: Verify locally or in QEMU (`./run-vm.sh`) before requesting review.
