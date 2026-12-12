<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Roadmap and Feature Status

This page tracks the current implementation state of **ArchTitan OS** components, distinguishing shipped production features in the active ISO build from components under active modification or development.

---

## Component & Subsystem Implementation Matrix

| Subsystem / Component | Owner | Category | Status | Location & Details |
| :--- | :--- | :--- | :--- | :--- |
| **archiso ISO Builder** | @GitGuru29 (Lead) | Build Pipeline | 🟢 **Shipped** | Full UEFI bootable ISO profile with zstd compression and custom overlay |
| **Titan Package Manager (`tpac` / `tpac-tui`)** | @GitGuru29 (Lead) | Ecosystem PM | 🟢 **Shipped** | Pure native C++20 CLI + `ncursesw` TUI, signed `.tpkg` manifests, wallpaper packs, GPG-signed GitHub Pages repo (`subsystems/titan-pm/`) |
| **Hyprland Compositor** | @GitGuru29 (Lead) | Desktop Environment | 🟢 **Shipped** | v0.53+/v0.56+ Lua & block window rules, Aquamarine VM backend, TDL 3.0 Obsidian-Indigo Liquid Glass & `qt6ct:qt5ct` / `adw-gtk-theme` sync |
| **Titan Hardware Manager (`titan-hwm`)** | @GitGuru29 (Lead) | System Daemon | 🟢 **Shipped (v3.11)** | Autonomous C++ background resource management daemon (`titan-hwm-v3/` private submodule) |
| **Titan Quick Settings / Control Center** | @GitGuru29 (Lead) | Control Center | 🟢 **Shipped** | Redesigned Control Center in unified `titan-shell` with **Titan Pulse**, live D-Bus Power Profiles, Titan Share, Calendar & live TDL 3.0 theming (`subsystems/titan-quicksettings/`) |
| **Titan System Monitor (`titan-sysmon`)** | @GitGuru29 (Lead) | Desktop Sidebar | 🟢 **Shipped** | 450px LayerShell sidebar, Hero Gauges, 0% idle CPU pause, async GPU telemetry, live D-Bus power badge (`subsystems/titan-sysmon/`) |
| **Titan Design Language 3.0 (TDL 3.0)** | @GitGuru29 (Lead) | UI Library | 🟢 **Shipped** | Obsidian-Indigo Liquid Glass `ArchTitan.TitanUI` (C++ `ThemeBackend` + `TitanWindowChrome`) + `TitanPalette.h` + live GTK3/GTK4/Qt6/Qt5 `titan-theme` sync + CI parity/contrast guards (`titan-ui/`) |
| **Titan Menu & Spotlight** | @GitGuru29 (Lead) | Launchers | 🟢 **Shipped** | LayerShell command palette, instant search, calculator & clipboard history (`subsystems/titan-menu/`, `subsystems/titan-spotlight/`) |
| **Titan Tour v2 (`titan-tour`)** | @GitGuru29 (Lead) | Onboarding | 🟢 **Shipped** | 3-island Liquid Glass Bento walkthrough with first-boot sentinel (`subsystems/titan-tour/`) |
| **Titan Hotzones (`titan-hotzones`)** | @GitGuru29 (Lead) | Pointer Gestures | 🟢 **Shipped** | 7 pointer dwell zones, 250ms dwell, exclusion box hysteresis, LayerShell OSD (`subsystems/titan-hotzones/`) |
| **Titan Wallpaper Picker & TAW** | @GitGuru29 (Lead) | Desktop Tools | 🟢 **Shipped** | Fluid thumbnail gallery + OKLab theme-adaptive wallpaper engine (`subsystems/titan-wallpaper-picker/`, `subsystems/titan-adaptive-wallpaper/`) |
| **TitanFocus (`titan-focus`)** | @GitGuru29 (Lead) | Ergonomics | 🟢 **Shipped** | Advisory-only pure C++20/Qt6 12-rule developer focus engine & lazy pill (`subsystems/titan-focus/`) |
| **Boot Ceremony & Splash** | @GitGuru29 (Lead) | Boot Experience | 🟢 **Shipped** | "Rise, Titan." 10-orb Plymouth boot animation + new **ARCHTITAN OS** emblem with atomic handover |
| **TitanFetch (CLI & GUI)** | @GitGuru29 (Lead) | System Info | 🟢 **Shipped** | Sub-millisecond CLI & Glassmorphic Technical HUD (`titanfetch-src/`) |
| **Titan Sandbox & AUR Malware Shield** | @GitGuru29 (Lead) | Security | 🟢 **Shipped** | 4-layer AUR supply-chain shield, Landlock LSM, namespaces, seccomp-BPF (`sandbox/`, `subsystems/titan-sandbox/`) |
| **ArchTitan Settings (`archtitan-settings`)** | @GitGuru29 (Lead) | System Control | 🟢 **Shipped** | Unified C++/Qt6 settings app with live D-Bus power profile sync (`archtitan-settings/`) |
| **Titan Media HUD & Power Menu** | @GitGuru29 (Lead) | Desktop Overlay | 🟢 **Shipped** | Dynamic Island overlay, Waybar center capsule, GPU/context HUD & Power Menu (`subsystems/titan-media-hud/`, `subsystems/titan-powermenu/`) |
| **ArchTitan Guard (`archtitan-guard`)** | @GitGuru29 (Lead) | Integrity | 🟢 **Shipped** | Hardened SDDM/display-manager & pacman integrity protection (`subsystems/archtitan-guard/`) |
| **Calamares Installer** | @GitGuru29 (Lead) | Installation | 🟢 **Shipped** | Calamares graphical installer with `launch-installer`, Fish default `userShell`, and `power-profiles-daemon` enablement |
| **BTRFS Snapshot Hook** | @GitGuru29 (Lead) | System Recovery | 🟢 **Shipped** | Automatic pacman pre-update BTRFS snapshots with GRUB rollback entries |
| **Titan Browser (`titan-browser`)** | @GitGuru29 (Lead) | Browser | 🟡 **Under Modification** | Legacy Qt6 WebEngine build archived at `archive/titan-browser`; smart fallback via `titan-browser-launch`; next-gen browser in development |
| **Auto GPU Switcher** | @GitGuru29 (Lead) | Performance | 🟡 **In Development** | Dynamic iGPU/dGPU offloading (`subsystems/auto-gpu-switcher/`) |
| **TITAN AI** | @Kaveesha23dil | Intelligence | 🟡 **In Development** | Unified C++ developer AI assistant (`subsystems/titan-ai/`) |
| **TITAN Task Manager** | Anuradhi-Gunawardhana | Process Control | 🟡 **In Development** | Advanced task & process scheduling manager (`subsystems/titan-task-manager/`) |
| **TITAN Share** | Zumrahassan222 | Cross-Device | 🟡 **In Development** | P2P C++ mDNS daemon & Android Jetpack Compose app ([Titan Share](Titan-Share)) |
| **TITAN Mirror** | Zumrahassan222 | Cross-Device | 🟡 **In Development** | Wayland-native screen mirroring subsystem (`subsystems/titan-mirror/`) |

---

## Release Roadmap

```mermaid
timeline
    title ArchTitan OS Release Roadmap
    section Milestone 1.0 (Shipped)
        Base ISO Build Pipeline : archiso, UEFI GRUB, zstd SquashFS
        Hyprland & Waybar : Catppuccin Mocha theme, dark pill bar & media capsule
        Titan Hardware Manager : Autonomous cgroups v2 + PSI service
        TitanFetch CLI & GUI : Qt6 sysfs telemetry app
        ArchTitan Settings : First-party system control center
        Titan Media HUD : Dynamic Island overlay & power menu
        Calamares Installer : launch-installer Wayland socket integration
    section Milestone 1.1 (Shipped)
        Titan System Monitor : Left-docked 450px telemetry sidebar with Hero Gauges
        Titan Menu & Spotlight : Command palette, search, calculator & clipboard
        Titan Tour v2 : 3-island Liquid Glass Bento welcome walkthrough
        Titan Hotzones : 7 pointer dwell zones with LayerShell OSD
        Wallpaper Picker & TAW : Gallery + OKLab perceptual wallpaper adaptation
        Boot Ceremony & Splash : "Rise, Titan." 10-orb first-boot ceremony
        BTRFS Snapshot Hook : Automated pre-pacman snapshots & GRUB rollback
    section Milestone 1.2 (Shipped)
        Titan Package Manager (C++20) : Native C++20 tpac / tpac-tui, signed .tpkg repo & wallpaper packs
        TDL 3.0 Unified UI : Obsidian-Indigo Liquid Glass across native Qt6 + GTK3/GTK4/Qt6/Qt5 apps
        Control Center Redesign : Unified titan-shell, Titan Pulse, live D-Bus Power Profiles, Share & Calendar
        4-Layer AUR Malware Shield : titan-aur-scan, offline titan-aur-build & Landlock v2
        TitanFocus : Advisory C++20/Qt6 developer ergonomics engine
        Shell & Branding Polish : One-word ARCHTITAN OS logo, Kitty shell . & browser launcher
    section Milestone 1.3 (Active)
        Next-Gen Titan Browser : Next-generation first-party browser architecture
        TitanShare P2P Daemon : C++ mDNS daemon + Android Compose App
        Auto GPU Switcher : Dynamic iGPU/dGPU profile switching
    section Milestone 2.0 (Future)
        TitanMirror Engine : Low-latency Wayland screen mirroring
        TITAN AI : Deep OS & project developer assistant
        TITAN Task Manager : Advanced interactive task & scheduling control
```

---

## Detailed Milestone Summary

- **Milestone 1.0 — Core Foundation (Shipped):** Bootable UEFI ArchTitan ISO, Hyprland + Waybar, THM background daemon, TitanFetch, ArchTitan Settings, Titan Media HUD, and Calamares.
- **Milestone 1.1 — Interaction Layer & Visual Polish (Shipped):** `titan-sysmon`, `titan-menu`, `titan-spotlight`, `titan-tour`, `titan-hotzones`, `titan-wallpaper-picker`, `titan-adaptive-wallpaper`, "Rise, Titan." Plymouth boot ceremony, and BTRFS snapshots.
- **Milestone 1.2 — Ecosystem Updates, TDL 3.0 Unified UI & Security (Shipped):**
  - **TDL 3.0 Unified UI:** Obsidian-Indigo Liquid Glass flagship palette (`#8555F5` Electric Violet + `#00D2FF` Laser Cyan), C++ precomputed `ThemeBackend` tokens, `TitanWindowChrome`, de-shadowed `titan-shell` / Control Center, unified `archtitan-settings`, and zero-RAM-overhead GTK3 (`adw-gtk-theme`) / GTK4 / Qt6 (`qt6ct`) / Qt5 (`qt5ct`) theming via `titan-theme`.
  - **Native C++20 Titan Package Manager (`tpac` / `tpac-tui`)** with zero Python runtime dependencies, signed `.tpkg` manifests, optional curated wallpaper packs, and unified `update` workflow.
  - **Control Center Redesign (`titan-quicksettings` inside `titan-shell`)** featuring **Titan Pulse**, live D-Bus power profile synchronization across the entire OS, inline **Titan Share**, and interactive **Calendar**.
  - **4-Layer AUR Supply-Chain Malware Shield** (`titan-sandboxd` v2 with Landlock LSM, `titan-aur-scan`, `titan-aur-build`, auto-quarantine).
  - **Performance & RAM Hardening (< 1 GB idle target):** 0% idle SysMon polling pause, async GPU telemetry, bounded QML wallpaper thumbnail decoding, and **Kitty `shell .`** Bash/Fish interoperability.
- **Milestone 1.3 — Next-Gen Browser & Cross-Device Ecosystem (Active):** Next-generation first-party Titan Browser, TitanShare desktop/Android P2P workflows, and Auto GPU Switcher.
- **Milestone 2.0 — Intelligence & Mirroring (Future):** TITAN AI project introspection, TitanMirror low-latency Wayland mirroring, and TITAN Task Manager.
