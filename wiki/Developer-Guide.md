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

### 1. Titan Package Manager (`tpac` / `tpac-tui` — Native C++20)

```bash
# Build & stage native C++20 tpac / titanpkg / tpac-tui binaries into airootfs/
./scripts/install-titan-pm.sh

# Build & run tests inside the Titan-pm submodule
cd subsystems/titan-pm
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
cmake --build cpp/build -j$(nproc)
ctest --test-dir cpp/build --output-on-failure
```

### 2. Titan UI & Unified Shell (`titan-ui`, `titan-quicksettings`, `titan-shell`)

```bash
# Rebuild ArchTitan.TitanUI (TDL 3.0) and install into airootfs
./titan-ui/build.sh

# Rebuild unified titan-shell (bundles Quick Settings, Spotlight, Media HUD, SysMon, Workspace HUD)
./subsystems/titan-shell/build.sh
```

> **Important:** `/usr/local/bin/titan-quicksettings` and `/usr/local/bin/titan-sysmon` in `airootfs/` are wrapper shims forwarding to unified `titan-shell`. Never overwrite those shims with standalone test binaries.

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

### 6. Live ISO Testing via QEMU & USB Pen Drive Sync

```bash
# Build & test ISO in QEMU
sudo rm -rf tmp-work out
sudo mkarchiso -v -w tmp-work/ -o out/ ./
./run-vm.sh

# Or sync compiled TitanUI, titan-shell, archtitan-settings, TDL 3.0 configs & tpac
# directly onto a mounted ArchTitan USB pen drive (/run/media/$USER/ARCHTITAN):
./scripts/sync-to-pen.sh
```

---

## Coding Standards & Conventions

- **C++**: C++17 or C++20 standard. Prefer async `QProcess` / non-blocking D-Bus over blocking `waitForFinished()` on UI threads.
- **IPC & Sockets**: Handle socket write errors gracefully and clean up socket files on `SIGINT`/`SIGTERM`.
- **Systemd**: System services use `Type=simple` or `Type=exec` and log to `journald`.
- **Shell Scripts**: Pass `shellcheck` with zero warnings and proper error handling.
- **Zero Private THM Leaks**: Never stage or commit `titan-hwm-v3` sources, binaries, or proprietary internals into public branches.

---

## Titan Design Language 3.0 (TDL 3.0) & UI Changes

Every native and default user-facing surface draws from a single live palette (`~/.config/archtitan/theme.json`): **Obsidian-Indigo Liquid Glass** (`ArchTitan Signature`, Electric Violet `#8555F5` + Laser Cyan `#00D2FF`), with full support for Catppuccin Mocha, Latte Light, Nord, Dracula, and wallpaper-adaptive accents.

### Token sources (single source of truth)

| Consumer | File / Engine | Notes |
| :--- | :--- | :--- |
| Native QML apps & `titan-shell` | `titan-ui/qml/style/TitanTheme.qml` + C++ `ThemeBackend` | `import ArchTitan.TitanUI`; `titan-quicksettings/qml/style/TitanTheme.qml` and `titan-shell/qml/ui/Tokens.qml` alias directly to `ArchTitan.TitanUI`. |
| Qt Widgets apps (`titanfetch`, …) | `titan-ui/include/TitanPalette.h` | Header-only 1:1 mirror (64 colour + 49 scalar tokens); `TitanPalette::qss("@token")` substitutes `@token` / `@tokenRGB`. |
| GTK3 / GTK4 / Qt6 / Qt5 default apps | `airootfs/usr/local/bin/titan-theme` | Renders live `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css` (`adw-gtk-theme`), and 22-role `qt6ct` / `qt5ct` palettes (`QT_QPA_PLATFORMTHEME=qt6ct:qt5ct`). |
| Pre-login / installer / boot | `airootfs/usr/share/sddm/…`, `airootfs/etc/calamares/…`, `airootfs/usr/share/grub/…` | Baseline tokens — lint-guarded in CI. |

### Rules

- **Never hard-code a colour.** Use `TitanTheme.*` in QML (`bgPanel`, `bgCard`, `borderPanel`, `borderTopSpec`, `accentFill`, …) and `TitanPalette::*` in C++/QSS.
- **Reuse shared primitives:** Use `TitanWindowChrome`, `TitanGlassPanel`, `TitanCard`, `TitanButton`, `TitanToggleTile`, and `TitanSlider` from `ArchTitan.TitanUI` instead of duplicating local controls.
- **Data exceptions:** Mark swatch/label pairs with `// tdl-allow` or list the file in `scripts/colour-allow.txt`.
- **Keep header & config trees in lockstep:** `scripts/palette-parity.py` enforces C++/QML parity (`titan-ui/include/TitanPalette.h` ≡ `airootfs/usr/include/archtitan/TitanPalette.h`) and `scripts/config-drift.py` keeps `airootfs/etc/skel`, `airootfs/home/archtitan`, and `airootfs/root` synchronized.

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
