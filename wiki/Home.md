<div align="center">

<img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS Logo" width="220" />

# ArchTitan OS Wiki

*Rise, Titan. — Official Technical Documentation & User Guides*

<br />

<img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-dark.png" alt="ArchTitan OS — Spatial Obsidian Desktop & Control Center" width="100%" />

</div>

---

Welcome to the **ArchTitan OS** documentation. This wiki covers everything from building the live ISO and managing ArchTitan packages with `tpac` to configuring the custom daemons, first-party applications, and Wayland LayerShell desktop interfaces that power ArchTitan OS.

> **Project status:** Active production development. Core ISO build pipeline, **TDL 3.0 Unified UI** (Spatial Obsidian Dark & Spatial Daylight Frost Light across native Qt6 apps + GTK3/GTK4/Qt6/Qt5 default apps), **native C++20 Titan Package Manager (`tpac` / `tpac-tui` + wallpaper packs)**, **THM daemon (v3.11)**, **Titan Sandbox & 4-Layer AUR Shield**, **TitanFetch**, **ArchTitan Settings**, **Titan Quick Settings / Control Center (with Titan Pulse)**, **Titan Menu**, **Titan Spotlight**, **Titan System Monitor**, **Titan Media HUD**, **Titan Tour v2**, **Titan Hotzones**, **Titan Wallpaper Picker & TAW**, **TitanFocus**, and the **"Rise, Titan."** Plymouth boot ceremony are shipped in the production ISO. Legacy Qt6 WebEngine TitanBrowser has been archived at tag `archive/titan-browser` while the next-generation browser is under development.

---

## Visual Showcase — Spatial Glass (Dark & Light)

| Spatial Obsidian (Dark Mode) | Spatial Daylight Frost (Light Mode) |
| :---: | :---: |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/desktop-dark.png" alt="ArchTitan OS Desktop — Dark Mode" width="100%" /><br /><sub><b>Desktop & Glass Waybar (Dark)</b></sub> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/desktop-light.png" alt="ArchTitan OS Desktop — Light Mode" width="100%" /><br /><sub><b>Desktop & Glass Waybar (Light)</b></sub> |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-dark.png" alt="Control Center — Dark Mode" width="100%" /><br /><sub><b>Control Center & Titan Pulse (Dark)</b></sub> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/quicksettings-light.png" alt="Control Center — Light Mode" width="100%" /><br /><sub><b>Control Center & Titan Pulse (Light)</b></sub> |
| <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/wallpaper-picker-dark.png" alt="Wallpaper Picker — Dark Mode" width="100%" /><br /><sub><b>3D Coverflow Wallpaper Picker (Dark)</b></sub> | <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/screenshots/wallpaper-picker-light.png" alt="Wallpaper Picker — Light Mode" width="100%" /><br /><sub><b>3D Coverflow Wallpaper Picker (Light)</b></sub> |

---

## What is ArchTitan?

ArchTitan OS is a custom, developer-focused Linux distribution built on [Arch Linux](https://archlinux.org) using [archiso](https://wiki.archlinux.org/title/Archiso). It ships a Wayland-native Hyprland desktop, first-party system services written in modern C++ (C++17/C++20), native Qt6 LayerShell overlays, a dedicated ecosystem package manager (`tpac` / `titanpkg` + `tpac-tui`), and a curated developer toolchain — without the idle overhead of a full GNOME or KDE stack.

The project was originally developed as **TitanArch**, an advanced Final Year Project focused on autonomous context-aware resource management for developer workflows.

---

## Quick Links

| Topic | Page |
| :--- | :--- |
| System design & layers | [Architecture](Architecture) |
| Ecosystem package manager (`tpac` & `tpac-tui`) | [Titan Package Manager](Titan-Package-Manager) |
| Build a bootable ISO | [Building the ISO](Building-the-ISO) |
| Install to disk or VM | [Installation Guide](Installation-Guide) |
| First-boot animation & Plymouth splash | [Boot Ceremony & Splash](Boot-Ceremony-and-Splash) |
| Interactive welcome walkthrough | [Titan Tour v2](Titan-Tour) |
| Pointer dwell zones & edge gestures | [Titan Hotzones & Zone OSD](Titan-Hotzones) |
| Fluid desktop wallpaper manager | [Titan Wallpaper Picker](Titan-Wallpaper-Picker) |
| Theme-adaptive OKLab wallpaper engine | [Titan Adaptive Wallpaper](Titan-Adaptive-Wallpaper) |
| Resource orchestration daemon | [Titan Hardware Manager](Titan-Hardware-Manager) |
| Hardware telemetry & gauges sidebar | [Titan System Monitor](Titan-Sysmon) |
| Control Center, Titan Pulse, Share & Calendar | [Titan Quick Settings](Titan-QuickSettings) |
| Central command palette & shortcuts | [Titan Menu](Titan-Menu) |
| Dynamic Island overlay & media HUD | [Titan Media HUD](Titan-Media-HUD) |
| Per-app sandboxing & AUR malware shield | [Titan Sandbox](Titan-Sandbox) |
| Advisory developer ergonomics engine | [TitanFocus](Titan-Focus) |
| Peer-to-peer file transfer | [Titan Share](Titan-Share) |
| System info CLI/GUI | [TitanFetch](TitanFetch) |
| Browser archive & next-gen integration | [Titan Browser](Titan-Browser) |
| System control center | [ArchTitan Settings](ArchTitan-Settings) |
| Hyprland, Waybar, shells & keybindings | [Desktop Environment](Desktop-Environment) |
| Repo layout, TDL & contributing | [Developer Guide](Developer-Guide) |
| What's done vs planned | [Roadmap & Status](Roadmap-and-Status) |
| Common issues & troubleshooting | [Troubleshooting](Troubleshooting) |

---

## Core Philosophy

1. **Wayland native** — Hyprland compositor with native Wayland LayerShell surfaces; zero legacy X11 session dependencies.
2. **Dual-layer updates (`pacman` + native C++20 `tpac`)** — Arch base packages updated via `pacman` and ArchTitan first-party packages & wallpaper packs updated atomically via signed `.tpkg` archives in `tpac` (`update` runs both; zero Python runtime dependencies).
3. **Autonomous resource awareness (< 1 GB idle RAM)** — Titan Hardware Manager (`titan-hwm`) keeps interactive desktop workflows responsive under heavy developer load while C++ precomputed theme tokens and compositor blur keep idle desktop RAM lean.
4. **First-party desktop stack** — Native C++/Qt6 desktop suite hosted in the unified `titan-shell` daemon (Control Center / Quick Settings, Menu, Spotlight, System Monitor, Media HUD, Workspace HUD) alongside ArchTitan Settings, Hotzones, Wallpaper Picker, TAW, TitanFocus, and TitanFetch.
5. **TDL 3.0 unified visual identity** — Single **Obsidian-Indigo Liquid Glass** + **Electric Violet (`#8555F5`)** / **Laser Cyan (`#00D2FF`)** design system (`ArchTitan.TitanUI` + `titan-theme`) unifying every native Qt6 app, Hyprland overlay, GTK3 (`adw-gtk-theme`), GTK4/Libadwaita, Qt6 (`qt6ct`), and Qt5 (`qt5ct`) application, plus the custom Plymouth "Rise, Titan." boot ceremony.
6. **Developer ready** — Fish + Starship default shell (with clean `chsh` Bash support in Kitty), Docker, Rust/Go/Node toolchains, and Android tooling hooks out of the box.

---

## System at a Glance

```mermaid
graph TB
    subgraph User["User Space Desktop (Wayland LayerShell & Hyprland)"]
        H[Hyprland Compositor]
        W[Waybar Status Bar]
        TQ[Titan Quick Settings & Titan Pulse]
        TM[Titan Menu & Spotlight]
        TSM[Titan System Monitor]
        THZ[Titan Hotzones & Zone OSD]
        TWP[Titan Wallpaper Picker & TAW]
        TFOC[TitanFocus Pill]
        TT[Titan Tour v2]
        HUD[Titan Media HUD Dynamic Island]
    end

    subgraph Apps["First-Party Applications & Tooling"]
        TPAC[Titan Package Manager: tpac / tpac-tui]
        TS_GUI[ArchTitan Settings]
        TF[TitanFetch]
        BL[Smart Browser Launcher]
    end

    subgraph ArchTitan["ArchTitan System Services"]
        THM[Titan Hardware Manager v3.11]
        TS[Titan Sandbox & AUR Shield]
        TSS[TitanShare P2P Daemon]
    end

    subgraph Kernel["Kernel & Subsystems"]
        CG[cgroups v2: archtitan.slice]
        PSI[PSI /proc/pressure]
        PPD[power-profiles-daemon D-Bus]
        PLY[Plymouth Boot Splash]
        DB[D-Bus & UNIX IPC]
    end

    H --> TQ
    H --> TM
    H --> TSM
    H --> THZ
    H --> TWP
    H --> TFOC
    H --> TT
    H --> HUD
    H --> TS_GUI
    H --> BL
    THZ --> TSM
    THZ --> TM
    HUD --> W
    TSM --> THM
    TSM --> PPD
    TQ --> PPD
    TS_GUI --> PPD
    THM --> CG
    THM --> PSI
    TS --> CG
    TPAC --> Apps
    PLY --> H
```

---

## Getting Started

### Try the live ISO

1. [Build the ISO](Building-the-ISO) on an Arch Linux host, or download a release when available.
2. Flash to USB and boot in **UEFI** mode.
3. Explore the live Hyprland desktop, then press **Super + I** to launch Calamares.

### Keep your installed OS up to date

```bash
update        # Updates Arch packages (pacman -Syu) + ArchTitan ecosystem (tpac -Syu)
tupdate       # Updates ArchTitan ecosystem packages only (tpac -Syu)
tpac-tui      # Launch interactive terminal UI for Titan packages
```

### Test in a VM

Use the included QEMU helper:

```bash
./run-vm.sh          # boot ISO
./run-vm.sh --disk   # boot installed qcow2
./run-vm.sh --fresh  # wipe disk + reinstall
```

See [Installation Guide → Virtual Machines](Installation-Guide#virtual-machines) for VirtualBox and QEMU details.

---

## External Resources

- [ArchTitan OS Repository](https://github.com/GitGuru29/ArchTitan-OS)
- [Titan Package Manager (`Titan-pm`) Repository](https://github.com/GitGuru29/Titan-pm)
- [Arch Linux Wiki](https://wiki.archlinux.org/)
- [Hyprland Wiki](https://wiki.hypr.land/)
- [archiso Documentation](https://wiki.archlinux.org/title/Archiso)

---

## License

- **ArchTitan OS (general project files):** Licensed under the **[Apache License 2.0](https://github.com/GitGuru29/ArchTitan-OS/blob/main/LICENSE)**.
- **Titan Hardware Manager (THM — private submodule `titan-hwm-v3/`):** **Proprietary — All Rights Reserved.** Source code and internal documentation are maintained privately; see [Titan Hardware Manager → License](Titan-Hardware-Manager#license).
- **Upstream & Third-Party Software:** Arch Linux and bundled third-party software retain their respective licenses.
