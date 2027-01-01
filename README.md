<div align="center">

<img src="assets/logo.png" alt="ArchTitan OS Logo" width="240" />

# ArchTitan OS

*Rise, Titan. — High-Performance Wayland Linux Distribution*

[![Arch Linux](https://img.shields.io/badge/Base-Arch%20Linux-1793D1?logo=arch-linux&logoColor=white)](https://archlinux.org/)
[![Compositor](https://img.shields.io/badge/Compositor-Hyprland%20(Wayland)-00C8FF?logo=wayland&logoColor=white)](https://hyprland.org/)
[![UI Framework](https://img.shields.io/badge/GUI-Qt6%20%2F%20QML-41CD52?logo=qt&logoColor=white)](https://www.qt.io/)
[![Package Manager](https://img.shields.io/badge/Ecosystem%20PM-tpac%20C%2B%2B20-0284C7)](https://github.com/GitGuru29/Titan-pm)
[![Design System](https://img.shields.io/badge/Design%20System-TDL%203.0%20Liquid%20Glass-8555F5)](titan-ui/README.md)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
[![THM License](https://img.shields.io/badge/THM_License-Proprietary-red.svg)](#license)

<br />

<img src="assets/screenshots/quicksettings-dark.png" alt="ArchTitan OS — Spatial Obsidian Desktop & Control Center" width="100%" />

</div>

---

ArchTitan OS is a custom, high-performance Linux distribution built on top of Arch Linux. Designed around the modern Wayland ecosystem, it offers a deeply integrated, aesthetically cohesive, and resource-efficient desktop tailored for power users, developers, and enthusiasts.

---

## Core Philosophy

ArchTitan embraces the Unix philosophy while providing a cohesive, pre-configured flagship experience out of the box:

- **Wayland Native:** Powered by the **Hyprland** dynamic tiling window manager with fluid animations, 1:1 touchpad relative workspace gestures, pointer hotzones, and native Qt6 LayerShell surfaces.
- **Dual-Layer Package Management:** Standard Arch Linux packages managed by `pacman`, paired with the pure native **C++20 Titan Package Manager (`tpac` / `titanpkg` + `tpac-tui`)** for signed, atomic OTA updates across all ArchTitan OS apps, daemons, and curated wallpaper packs — unified under a single `update` command with zero Python runtime dependencies.
- **Resource Aware (< 1 GB Idle RAM):** Features the **Titan Hardware Manager (THM)** — an autonomous background resource manager for desktop responsiveness — alongside **Titan System Monitor (`titan-sysmon`)** for live telemetry, **Titan Pulse** inside the Control Center, and zero-overhead compositor blur + C++ precomputed theme tokens.
- **Aesthetic First (TDL 3.0 Unified UI):** Deeply integrated **Titan Design Language 3.0 (TDL 3.0)** — **Obsidian-Indigo Liquid Glass** with **Electric Violet (`#8555F5`)** and **Laser Cyan (`#00D2FF`)** flagship accents — unified across every native Qt6/QML app (`titan-shell`, `archtitan-settings`, `titanfetch`) **and** default Linux apps (GTK3 via `adw-gtk-theme`, GTK4/Libadwaita CSS, Qt6 `qt6ct`, and Qt5 `qt5ct`).
- **Privacy & Security Focused:** Hardened process sandboxing via Linux namespaces, Landlock LSM & seccomp-BPF (`titan-sandboxd`), plus a 4-layer AUR supply-chain malware shield (`titan-aur-scan` & `titan-aur-build`).
- **System Safety:** **ArchTitan Guard** display-manager integrity protection and best-effort Snapper pre-install snapshots in `titan-aur-build` when configured on Btrfs (default installs use `ext4`; automated `pacman`/GRUB Btrfs rollback hooks remain a planned option).
- **Developer Ready:** Ships with modern CLI utilities, an optimized `fish` + `starship` default shell (with seamless `chsh` Bash switching inside Kitty), PipeWire audio, and Qt6 development toolchains.

---

## Design System — Titan Design Language 3.0 (TDL 3.0)

Every native and default surface on ArchTitan OS shares a single unified visual language — **TDL 3.0 (Spatial Glass)** with two flagship modes, **Spatial Obsidian (Dark)** and **Spatial Daylight Frost (Light)** — living in [`titan-ui/`](titan-ui/README.md): translucent glass surfaces (`#0B0A18` / `#111022` in dark; frosted daylight glass in light), luminous 1px specular borders, **Electric Violet (`#8555F5`)** + **Laser Cyan (`#00D2FF`)** flagship accents (plus Catppuccin Mocha, Latte Light, Nord, Dracula, and wallpaper-adaptive accents), and a shared component library (`TitanWindowChrome`, `TitanGlassPanel`, `TitanCard`, `TitanToggleTile`, `TitanButton`, `TitanSlider`, `TitanSwitch`, `TitanSpinner`, `TitanEmptyState`, `TitanErrorState`, …).

### Visual Showcase — Spatial Obsidian (Dark) & Spatial Daylight Frost (Light)

| Spatial Obsidian (Dark Mode) | Spatial Daylight Frost (Light Mode) |
| :---: | :---: |
| <img src="assets/screenshots/desktop-dark.png" alt="ArchTitan OS Desktop — Dark Mode" width="100%" /><br /><sub><b>Desktop & Glass Waybar (Dark)</b></sub> | <img src="assets/screenshots/desktop-light.png" alt="ArchTitan OS Desktop — Light Mode" width="100%" /><br /><sub><b>Desktop & Glass Waybar (Light)</b></sub> |
| <img src="assets/screenshots/quicksettings-dark.png" alt="Control Center Expanded — Dark Mode" width="100%" /><br /><sub><b>Control Center & Titan Pulse (Dark)</b></sub> | <img src="assets/screenshots/quicksettings-light.png" alt="Control Center Expanded — Light Mode" width="100%" /><br /><sub><b>Control Center & Titan Pulse (Light)</b></sub> |
| <img src="assets/screenshots/wallpaper-picker-dark.png" alt="Wallpaper Picker — Dark Mode" width="100%" /><br /><sub><b>3D Coverflow Wallpaper Picker (Dark)</b></sub> | <img src="assets/screenshots/wallpaper-picker-light.png" alt="Wallpaper Picker — Light Mode" width="100%" /><br /><sub><b>3D Coverflow Wallpaper Picker (Light)</b></sub> |

- **One live source of truth (`~/.config/archtitan/theme.json`):**
  - **Native QML apps (`titan-shell`, Control Center, Spotlight, Media HUD, SysMon, Power Menu, Workspace HUD, `archtitan-settings`, Wallpaper Picker):** Bind directly to C++ precomputed `ThemeBackend` tokens via `import ArchTitan.TitanUI` (zero per-frame JS overhead; Hyprland supplies blur).
  - **Native Qt Widgets apps (`titanfetch`):** Use the header-only `TitanPalette.h` mirror (69 colour + 49 scalar tokens, plus 20 fallback colours).
  - **Default & third-party Linux apps (GTK3 / GTK4 / Qt6 / Qt5):** `titan-theme` automatically renders live `@define-color` CSS for GTK3 (`adw-gtk-theme`) & GTK4/Libadwaita (`gtk-3.0/gtk.css`, `gtk-4.0/gtk.css`) plus 22-role `Fusion` palettes for **Qt6 (`qt6ct`)** and **Qt5 (`qt5ct`)** via `QT_QPA_PLATFORMTHEME=qt6ct:qt5ct` with zero background RAM overhead.
- **Enforced in CI:** Palette lint, C++/QML token parity (`palette-parity.py`), config-tree drift (`config-drift.py`), and WCAG 2.1 contrast audits (`contrast-audit.py`) run on every change (`.github/workflows/ui-consistency.yml`).
- **Preview:** `cd titan-ui && ./build.sh && QML_IMPORT_PATH=build/qml ./build/titan-ui-gallery`.

---

## System Architecture

ArchTitan bridges the gap between the modern Wayland compositor, custom middleware, and low-level Linux kernel subsystems:

```mermaid
graph TD
    subgraph "User Space (Wayland & UI)"
        H[Hyprland Compositor<br>IPC context stream]
        W[Waybar Status Panel<br>System 0.16+ & Bell Sync]
        SH[Titan Shell Daemon<br>Unified LayerShell & NotificationServer]
        MH[Titan Media HUD<br>Dynamic Island Overlay]
        QS[Titan Quick Settings<br>Control Center & Titan Pulse]
        SM[Titan System Monitor<br>LayerShell Telemetry HUD]
        HZ[Titan Hotzones & Zone OSD<br>Edge Dwell Gestures]
        SP[Titan Spotlight & Menu<br>Launcher & Command Palette]
        TB[Titan Browser v2<br>C++20 WebKitGTK + Lethe]
        K[Kitty Terminal<br>Fish / Bash + Starship]
    end

    subgraph "Core ArchTitan Applications & Tooling"
        TPAC[Titan Package Manager<br>tpac / titanpkg + tpac-tui]
        TS_APP[ArchTitan Settings<br>Unified Qt6 Control Center]
        TD[Titan Drivers<br>Hardware Scanner & Driver Stack]
        TF[TitanFetch<br>Glassmorphic Technical HUD]
        TDL[Titan Design System<br>ArchTitan.TitanUI / Qt6]
        TSD[Titan Sandbox<br>Namespaces + Landlock + Seccomp]
        THM[Titan Hardware Manager<br>Autonomous Resource Orchestration]
        GUARD[ArchTitan Guard<br>DM Integrity & X11 Safety]
    end

    subgraph "Kernel & System Subsystems"
        CG[cgroups v2 & Scheduler<br>CPU + Memory planes]
        SEC[seccomp-bpf, Landlock & Namespaces]
        PM[Power Profiles Daemon / ACPI]
        PW[PipeWire Audio / WirePlumber]
        NM[NetworkManager & BlueZ]
        DB[D-Bus IPC Bus]
    end

    %% User Space Connections
    H --- W
    H --- MH
    H --- QS
    H --- SM
    H --- HZ
    H --- SP
    H --- TB
    H --- K
    H -.->|Workspace / window context| THM
    HZ -.->|Edge Dwell Toggle| SM

    %% Tooling Interactions
    SH --- QS
    SH --- SM
    SH --- MH
    SH -.->|Bell & DND IPC| W
    MH -.->|D-Bus Control| PW
    QS -.->|D-Bus Control| NM
    QS -.->|D-Bus Control| PW
    QS -.->|PowerProfiles D-Bus| PM
    SM -.->|PowerProfiles D-Bus| PM
    TS_APP -.->|Configures| NM
    TS_APP -.->|Manages Profiles| PM
    TS_APP -.->|Scans & Applies via Polkit| TD
    TB -.->|Sandbox Execution| TSD
    TSD ==>|Enforces Policies| SEC
    TF -.->|Reads Telemetry| CG
    SM -.->|Live Telemetry| THM
    THM ==>|Enforces Resource Limits| CG
    THM -.->|Coordinates| DB
    TPAC -.->|Atomic Signed Updates| TDL
    GUARD -.->|Locks Greeter/DM| DB
```

---

## First-Party Applications & Subsystems

ArchTitan provides a suite of native C++/Qt6 applications and system utilities built specifically for the OS:

### 1. Titan Package Manager (`tpac` / `titanpkg` & `tpac-tui`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-pm/` ([GitGuru29/Titan-pm](https://github.com/GitGuru29/Titan-pm))
* Pacman-inspired, **pure native C++20** package manager dedicated to the ArchTitan OS ecosystem (signed `.tpkg` manifests covering all first-party apps, shells, themes, tools, and optional curated **wallpaper packs** — zero Python runtime dependencies):
  - **CLI (`tpac` / `titanpkg`):** Familiar pacman flags (`tpac -Sy`, `tpac -Syu`, `tpac -Ss`, `tpac -S <pkg>`, `tpac -R <pkg>`, `tpac -Qi`, `tpac -Qk`, `tpac verify`).
  - **Terminal UI (`tpac-tui` / `tpac tui`):** Native C++20 `ncursesw` interactive package manager with live search, category/state filters (including wallpaper packs), batch install/upgrade/remove, and a desktop entry.
  - **Unified OS Updates:** The shell `update` command runs `sudo pacman -Syu` followed automatically by `sudo tpac -Syu` (or run `tupdate` for ArchTitan ecosystem updates only).
  - **Security:** GPG-verified signed repository indexes hosted on GitHub Pages (`https://GitGuru29.github.io/Titan-pm`), allowed-prefix sandboxing, and protected core package guards.

### 2. Titan Hardware Manager (`titan-hwm`)
* **Lead:** `@GitGuru29` | **Location:** `titan-hwm-v3/` (private submodule) & `subsystems/titan-hwm/`
* Autonomous C++ background resource management daemon (`titan-hwm.service`) designed to preserve interactive desktop responsiveness under heavy developer workloads across CPU, memory, and I/O contention.
* Integrates with the Wayland/Hyprland desktop session, Waybar status indicators, and **Titan System Monitor (`titan-sysmon`)** via live telemetry at `/run/archtitan/thm-state.json`, with operator inspection through `titan-hwm status` and `titan-hwm metrics`.
* **Access & Licensing:** Source code, internal architecture documentation, and benchmark suites are maintained in a private Git submodule (`titan-hwm-v3/`) under **Proprietary — All Rights Reserved** terms. Authorized maintainers can initialize it with `git submodule update --init titan-hwm-v3`. See [subsystems/titan-hwm/README.md](subsystems/titan-hwm/README.md) and the [Titan Hardware Manager Wiki](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Hardware-Manager) for user-facing usage.

### 3. Titan Quick Settings / Control Center (`titan-quicksettings`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-quicksettings/`
* Redesigned Liquid Glass **Control Center** sliding open on <kbd>Super</kbd> + <kbd>N</kbd>:
  - **Titan Identity Header:** Displays the ArchTitan OS mark, active user profile, live clock/date, notifications button, and Settings shortcut.
  - **Quick Toggle Grid:** Wi-Fi (NetworkManager), Bluetooth (BlueZ), **Power Profile** (live async D-Bus sync with `power-profiles-daemon` + instant rollback on failure), Titan Share, Dark Mode, Firewall, Do Not Disturb, and Airplane Mode.
  - **Titan Pulse:** Real-time waveform telemetry card with live CPU, RAM, GPU, Power gauges, and inline Power Profile selector (`Power Saver` / `Balanced` / `Performance`).
  - **Media & Sliders:** Display brightness and PipeWire audio output sliders plus an MPRIS media controller card.
  - **Titan Share & Calendar Cards:** Inline nearby device discovery card and interactive monthly calendar with per-day event management.
  - **Compact Mode & Unified Notification Server:** Collapses into a streamlined top strip backed by the native `org.freedesktop.Notifications` server inside `titan-shell`, keeping Bell/unread badges and Do Not Disturb state synchronized across Control Center and Waybar (`titan-notifications`), alongside live TitanFocus thermal/memory advisories.

| Compact Control Center (Dark) | Compact Control Center (Light) | Notification Center |
| :---: | :---: | :---: |
| <img src="assets/screenshots/quicksettings-compact-dark.png" alt="Compact Quick Settings — Dark" width="100%" /> | <img src="assets/screenshots/quicksettings-compact-light.png" alt="Compact Quick Settings — Light" width="100%" /> | <img src="assets/screenshots/notifications-light.png" alt="Notification Center — Light" width="100%" /> |

### 4. ArchTitan Settings (`archtitan-settings`)
* **Lead:** `@GitGuru29` | **Location:** `archtitan-settings/`
* Unified C++/Qt6 system control center styled with **TDL 3.0 Obsidian-Indigo Liquid Glass** (matching Control Center) across 9 navigation pages (`Appearance`, `Display`, `Network`, `Audio`, `Power`, `Drivers`, `Security`, `System`, `About`) with RAM-hardened lazy wallpaper grids:
  - **Appearance:** ArchTitan Signature (TDL 3.0), Catppuccin Mocha/Latte, Nord, Dracula, Kanagawa & curated theme presets, Titan Adaptive Wallpaper controls, live `glassOpacity` slider, and automatic GTK3/GTK4/Qt6/Qt5 sync via `titan-theme`.
  - **Display & Audio:** Brightness, Night Light (`wlsunset` / `hyprsunset`), resolution, scaling with a **timed confirmation & revert guard** (`confirmScaleChange` / `revertScaleChange`), plus live PipeWire output/microphone/EQ profile controls.
  - **Power:** Live D-Bus power profile sync (`org.freedesktop.UPower.PowerProfiles` / `net.hadess.PowerProfiles`) and hardware-aware cycling (<kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> / <kbd>Fn</kbd> + <kbd>P</kbd> via `titan-cycle-power`).
  - **Drivers:** Hardware auto-detection and guided driver installation powered by `titan-drivers` with `wheel` Wayland Polkit authorization (`50-archtitan-drivers.rules`), `sudo -n` fallback, and explicit AUR consent prompts.
  - **Network & Security:** NetworkManager Wi-Fi scanner and asynchronous live host security telemetry (Titan Sandbox daemon/policies/running sandboxes, Secure Boot, LUKS disk encryption, and active firewall backend inspection).

### 5. Titan Browser v2 (`titan-browser`) & Lethe Metasearch
* **Lead:** `@GitGuru29` | **Location:** [`subsystems/titan-browser/`](subsystems/titan-browser/README.md) (legacy Qt6 WebEngine source archived under tag [`archive/titan-browser`](https://github.com/GitGuru29/ArchTitan-OS/tree/archive/titan-browser))
* Pure **C++20 / WebKitGTK (`webkit2gtk-4.1`)** browser ([`browser/`](subsystems/titan-browser/browser/README.md)) paired with **Lethe**, an embedded **Rust** privacy-first metasearch engine (`lethe`), built for low RAM usage via `WebKitMemoryPressureSettings` caps and automatic background **Tab Sleeping**.
* Features Chrome-style colored Tab Groups, Pinned Tabs, Tab Search (<kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>A</kbd>), Bookmarks Bar, Side Panel, Downloads Manager, DevTools (`F12`), ephemeral Incognito (<kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>N</kbd>), `titan://*` internal pages, live TDL dark/light theme sync, and **Titan Shield** (compiling `lethe-adblock` EasyList/ABP rules into WebKit C++ DFA bytecode alongside Intelligent Tracking Prevention and URL tracker stripping).
* <kbd>Super</kbd> + <kbd>W</kbd> invokes `/usr/local/bin/titan-browser-launch`, which verifies shared-library readiness (such as `libwebkit2gtk-4.1`) before launching `titan-browser` and automatically falls back cleanly to Firefox, Chromium, Brave, or other installed browsers via Titan Sandbox if needed.

### 6. Titan Sandbox & AUR Malware Shield (`titan-sandboxd`)
* **Lead:** `@GitGuru29` | **Location:** `sandbox/` & `subsystems/titan-sandbox/`
* Fine-grained application isolation engine using Linux user/mount/PID/network namespaces, **Landlock LSM**, hardened `libseccomp` tiers, secret-path masking, and capability drops configured via declarative TOML policies.
* Includes a **4-layer AUR supply-chain shield** (`titan-aur-scan`, offline sandboxed `titan-aur-build`, optional Snapper pre-install snapshots when configured, and automatic runtime quarantine via `titan-exec-hook`).

### 7. Titan System Monitor (`titan-sysmon`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-sysmon/`
* Hardware-accelerated Wayland LayerShell telemetry dashboard built in C++20/Qt6:
  - **Zero Idle Overhead:** Pauses 1 Hz polling automatically whenever the drawer is hidden (`setPanelVisible`), waking instantaneously on toggle.
  - **100% Async GPU & Hardware Telemetry:** Non-blocking async NVIDIA (`nvidia-smi`) and AMD/Intel DRM sysfs polling, plus live D-Bus Power Profile badge synced with Control Center and Waybar.
  - **Hero Gauges & THM Telemetry:** Dynamic `TitanArcItem` rings for CPU, RAM, and thermals, PSI memory/CPU pressure pills, and live THM workload inspection from `/run/archtitan/thm-state.json`.
  - Toggled via left-center screen hotzone dwell, <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd>, or `titan-sysmon --toggle`.

### 8. Titan Media HUD (`titan-media-hud`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-media-hud/`
* Modern "Dynamic Island" QML overlay and Waybar center capsule integration featuring MPRIS playback controls, album art, GPU telemetry (`titan-hud-gpu`), system context (`titan-hud-context`), and custom power menu (`titan-powermenu`).

### 9. TitanFetch (`titanfetch`)
* **Lead:** `@GitGuru29` | **Location:** `titanfetch-src/` & `subsystems/titan-fetch/`
* High-performance C++/Qt6 system information utility with sub-millisecond CLI mode (`titanfetch`) and an interactive **Glassmorphic Technical HUD** (`titanfetch --gui`).

### 10. Titan Hotzones & Zone OSD (`titan-hotzones`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-hotzones/`
* Screen edge and corner cursor dwell daemon paired with an input-transparent Wayland LayerShell radial progress ring OSD (`titan-zone-osd`). Configured via `/etc/archtitan/hotzones.toml` with 250 ms dwell, exclusion box hysteresis, and fullscreen inhibition.

### 11. Titan Menu & Titan Spotlight (`titan-menu` & `titan-spotlight`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-menu/` & `subsystems/titan-spotlight/`
* Keyboard-first LayerShell command palette & shortcut cheat sheet (`Super + /` / `Super + ?`) alongside macOS-style instant search, calculator, and clipboard history (`Super + Space` / `Super + V`).

### 12. Titan Tour v2 (`titan-tour`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-tour/`
* Cinematic first-run onboarding tour in Wayland LayerShell overlay mode featuring a 3-island Liquid Glass Bento stage, live hardware stats, and interactive keybinding/hotzone demos (`Super + F1`).

### 13. Titan Wallpaper Picker & Adaptive Wallpaper (`titan-wallpaper-picker` & `titan-adaptive-wallpaper`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-wallpaper-picker/` & `subsystems/titan-adaptive-wallpaper/`
* Grid-based wallpaper browser (<kbd>Super</kbd> + <kbd>\\</kbd>) paired with OKLab perceptual color-space theme adaptation (`titan-adaptive-wallpaper`) and sub-millisecond SHA-256 caching.

### 14. TitanFocus (`titan-focus`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-focus/`
* Advisory-only, pure C++20/Qt6/QML developer attention and ergonomics engine with a 12-rule nudge engine, Wayland idle awareness, and a lazy LayerShell focus pill (<kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>F</kbd>). Never throttles or signals user processes.

### 15. Titan Drivers (`titan-drivers`)
* **Lead:** `@GitGuru29` | **Location:** [`subsystems/titan-drivers/`](subsystems/titan-drivers/README.md)
* Pure C++20 hardware auto-detection and curated driver installation engine built directly into both the CLI (`titan-drivers`) and the **Drivers** page of ArchTitan Settings:
  - **Hardware Coverage:** Detects PCI/USB IDs, DMI laptop models, and virtualization hosts to handle Wi-Fi/Bluetooth/Ethernet (including Realtek `10ec`/`0bda` chipsets and Broadcom `14e4`), GPU stacks (`nvidia-open-dkms`, legacy NVIDIA `580xx`/`470xx`, AMD, Intel), laptop platform daemons (`thermald`, `power-profiles-daemon`, `sof-firmware`, `fprintd`), and guest VMs (QEMU/KVM, VMware, VirtualBox, Hyper-V).
  - **Wayland Polkit & AUR Safety:** Authorized via `/usr/share/polkit-1/rules.d/50-archtitan-drivers.rules` for `wheel` users on Wayland with `sudo -n` fallback and explicit user consent before building AUR packages.

### 16. Titan Shell, Workspace Overview & Power Menu (`titan-shell`, `titan-workspace-hud`, `titan-powermenu`)
* **Lead:** `@GitGuru29` | **Location:** `subsystems/titan-shell/`, [`subsystems/titan-workspace-hud/`](subsystems/titan-workspace-hud/README.md), [`subsystems/titan-powermenu/`](subsystems/titan-powermenu/README.md)
* **`titan-shell`:** Unified C++20/Qt6 LayerShell daemon hosting Control Center, System Monitor, Media HUD, Spotlight, Menu, `ext-foreign-toplevel-list-v1` / `ext-image-capture-source-v1` window previews, and the native `org.freedesktop.Notifications` server (`NotificationServer`) synchronized with Waybar via `titan-notifications`.
* **`titan-workspace-hud` & `titan-powermenu`:** Dedicated C++20/Qt6/LayerShellQt overlays for the full-screen 2×5 Workspace Overview (<kbd>Super</kbd> + <kbd>Tab</kbd> or 4-finger swipe up) with live window tiles & drag-to-relocate, and the liquid-glass Power Menu (<kbd>Super</kbd> + <kbd>Esc</kbd> or <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd>) over `$XDG_RUNTIME_DIR/titan-powermenu.sock`.

### 17. ArchTitan Guard, Display Safety & Recovery Hooks
* **Lead:** `@GitGuru29` | **Location:** `subsystems/archtitan-guard/`
* Hardened SDDM/display-manager transaction integrity protection (`archtitan-guard`), hybrid-GPU Xorg modesetting safety for SDDM (`/etc/X11/xorg.conf.d/10-hybrid-gpu-modeset-safety.conf` setting `AutoAddGPU "false"` while Hyprland drives all GPUs over Wayland/KMS), clean system Waybar (`/usr/bin/waybar`) tracking, and `QT_QPA_PLATFORM=wayland` `polkit-kde-authentication-agent-1` session startup.
* Automated pre-transaction `pacman`/GRUB Btrfs rollback hooks remain a planned design ([`docs/BTRFS_SNAPSHOT_HOOK_PLAN.md`](docs/BTRFS_SNAPSHOT_HOOK_PLAN.md)), as Calamares currently defaults installed systems to `ext4`.

### 18. ArchTitan Boot Ceremony & Splash (`archtitan-rise` & `archtitan`)
* **Lead:** `@GitGuru29` | **Location:** `airootfs/usr/share/plymouth/themes/`
* One-shot first-boot Plymouth ceremony (**"Rise, Titan."** with 10 chromatic glowing orbs and the new **ARCHTITAN OS** emblem), retiring atomically via `archtitan-wait-rise` and `archtitan-firstboot-plymouth` to the zero-delay daily splash (`archtitan`).

### 19. TITAN Share & Group Subsystems
* **TITAN Share** (`subsystems/titan-share/`): Cross-platform C++ mDNS P2P file sharing daemon + Jetpack Compose Android app, integrated directly into Control Center and Settings.
* **Auto GPU Switcher** (`subsystems/auto-gpu-switcher/`): Intelligent iGPU/dGPU dynamic switching.
* **TITAN AI** (`subsystems/titan-ai/`): Unified C++ assistant (ChatGPT, Claude, Gemini, Google Search) via `titan-ai` / `ai` or <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> inside Kitty.
* **TITAN Task Manager** (`subsystems/titan-task-manager/`): Advanced scheduling and process manager.
* **TITAN Mirror** (`subsystems/titan-mirror/`): Wayland-native screen mirroring for mobile devices.

---

## Desktop Environment & Keybindings

ArchTitan uses an optimized Hyprland desktop with smooth bezier curves, subtle shadows, and responsive window grouping. Kitty terminal uses `shell .` so it respects your login shell (`fish` by default; switch freely to `bash` with `chsh -s /bin/bash`).

```mermaid
mindmap
  root((ArchTitan OS))
    Compositor
      Hyprland (v0.55+ Lua Configuration)
      Aquamarine VM Backend Support
      Overshot & Snappy Animations
      Multi-Workspace 1:1 Gesture Swiping
    HUD & Overlays
      Waybar Status Panel
      Titan Quick Settings & Titan Pulse
      Titan Tour v2 Onboarding
      Titan Media HUD Dynamic Island
      Titan System Monitor Overlay
      Titan Zone OSD Hotzones
      TitanFocus Pill
    Launchers & Utilities
      Titan Spotlight & Titan Menu
      Titan Package Manager (tpac / tpac-tui)
      Titan Wallpaper Picker & TAW
      Calamares (launch-installer)
    Core Apps
      Kitty (Fish / Bash + Starship)
      Smart Browser Launcher (titan-browser-launch)
      ArchTitan Settings (Qt6)
      TitanFetch Glassmorphic HUD
```

### Essential Keybindings

| Shortcut | Action | Description |
| :--- | :--- | :--- |
| <kbd>Super</kbd> + <kbd>Space</kbd> | Titan Spotlight | Opens instant search, calculator, and app launcher (`titan-spotlight --toggle`) |
| <kbd>Super</kbd> + <kbd>/</kbd> / <kbd>Super</kbd> + <kbd>?</kbd> | Titan Menu | Opens Central Menu & shortcut cheat sheet (`titan-menu --toggle`) |
| <kbd>Super</kbd> + <kbd>Tab</kbd> | Workspace Overview | Toggles 10-workspace Mission Control HUD (`titan-workspace-hud --toggle`) |
| <kbd>Super</kbd> + <kbd>F1</kbd> | Virtual Tour | Launches interactive onboarding tour (`titan-tour --force`) |
| <kbd>Super</kbd> + <kbd>N</kbd> | Control Center | Opens Titan Quick Settings & Titan Pulse (`titan-quicksettings --toggle`) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>D</kbd> | System Monitor | Toggles Titan System Monitor sidebar (`titan-sysmon --toggle`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>H</kbd> | THM Quick View | Opens Titan Hardware Manager live status & scan in Kitty |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>T</kbd> | THM Top Processes | Opens live `titan-hwm top 15` view in Kitty |
| <kbd>Super</kbd> + <kbd>M</kbd> | Media HUD | Toggles Dynamic Island media overlay (`titan-media-hud --toggle`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>F</kbd> | TitanFocus | Toggles advisory focus pill (`titan-focus --toggle`) |
| <kbd>Super</kbd> + <kbd>\\</kbd> | Wallpaper Picker | Opens grid-based wallpaper selector (`titan-wallpaper-picker`) |
| <kbd>Super</kbd> + <kbd>Return</kbd> | Terminal | Opens Kitty terminal (respects user login shell — Fish default / Bash supported) |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> *(in Kitty)* | TITAN AI Search | Launches TITAN AI search prompt inside Kitty |
| <kbd>Super</kbd> + <kbd>W</kbd> | Web Browser | Launches Titan Browser or installed browser fallback (`titan-browser-launch`) |
| <kbd>Super</kbd> + <kbd>,</kbd> | ArchTitan Settings | Opens unified System Settings panel |
| <kbd>Super</kbd> + <kbd>E</kbd> | File Manager | Opens Ranger terminal file manager |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd> | Power Profile | Cycles hardware-aware power profiles (`Power Saver` ➔ `Balanced` ➔ `Performance`) |
| <kbd>Super</kbd> + <kbd>P</kbd> | Toggle Split | Toggles dwindle split orientation |
| <kbd>Super</kbd> + <kbd>V</kbd> | Clipboard History | Opens clipboard history picker (`titan-spotlight --clipboard`) |
| <kbd>Print</kbd> / <kbd>Super</kbd> + <kbd>Ctrl</kbd> + <kbd>S</kbd> | Fullscreen Screenshot | One-shot full screen capture saved to `~/Pictures/Screenshots` & copied (`titan-screenshot --full`) |
| <kbd>Super</kbd> + <kbd>Shift</kbd> + <kbd>S</kbd> / <kbd>Shift</kbd> + <kbd>Print</kbd> | Area Screenshot | Interactive area snip saved & copied to clipboard (`titan-screenshot --area`) |
| <kbd>Ctrl</kbd> + <kbd>Super</kbd> + <kbd>V</kbd> | Volume Mixer | Launches PipeWire volume control (`pavucontrol`) |
| <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>Esc</kbd> | Task Manager | Launches terminal task monitor (`btop`) |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>L</kbd> | Lock Screen | Locks session (`hyprlock`) *(Note: `Super + L` moves focus right)* |
| <kbd>Super</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>L</kbd> | Suspend | Suspends system to RAM |
| <kbd>Super</kbd> + <kbd>Q</kbd> | Close Window | Closes active window |
| <kbd>Super</kbd> + <kbd>F</kbd> / <kbd>Super</kbd> + <kbd>D</kbd> | Fullscreen / Maximize | Toggles fullscreen or maximized with gaps |
| <kbd>Super</kbd> + <kbd>I</kbd> | System Installer | Launches Calamares on live media / Settings on installed OS |
| <kbd>Super</kbd> + <kbd>Esc</kbd> / <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Delete</kbd> | Power Menu | Toggles Titan Power Menu overlay (`titan-powermenu --toggle`) |

### Touchpad Gestures & Pointer Hotzones

| Interaction | Trigger | Action |
| :--- | :--- | :--- |
| **3-Finger Swipe** | Drag / Swipe | Moves active window (with Hyprland edge snapping) |
| **3-Finger Pinch** | Pinch | Toggles window fullscreen |
| **4-Finger Horizontal** | Swipe Left / Right | 1:1 continuous workspace stepping (`r+1` / `r-1`) |
| **4-Finger Vertical** | Swipe Up / Down | Swipe Up opens (`titan-workspace-hud --open`) / Swipe Down closes (`titan-workspace-hud --close`) Titan Workspace Overview |
| **Hotzone Top-Right Corner** | Pointer Dwell (180 ms) | Toggles Control Center (`titan-quicksettings --toggle`) |
| **Hotzone Left Edge Midpoint** | Pointer Dwell (180 ms) | Toggles Titan System Monitor overlay (`titan-sysmon --toggle`) |
| **Hotzone Bottom-Right Corner** | Pointer Dwell (180 ms) | Opens Notification Center (`titan-quicksettings --notifications`) |
| **Hotzone OSD Feedback** | Screen Edge / Corner | Displays radial dwell countdown ring before action fires |

---

## Building the Live ISO

ArchTitan is built using the official Arch Linux `archiso` suite.

### Prerequisites

An Arch Linux host system with `archiso`, `base-devel`, `cmake`, and Qt6 / Wayland build dependencies installed:
```bash
sudo pacman -S archiso git base-devel cmake pkgconf wayland qt6-base qt6-declarative qt6-5compat qt6-svg qt6-wayland layer-shell-qt python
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
    C->>C: Install Titan apps, Wayland overlays, tpac/titanpkg & configs
    C->>C: Seed local tpac DB & install Hyprland, Waybar, fonts & themes
    C-->>M: airootfs assembled
    M->>M: SquashFS compression (zstd) & EFI/GRUB image packing
    M-->>U: Output: out/archtitan-YYYY.MM.DD-x86_64.iso
```

### Build Commands

```bash
# Clone the repository (with public submodules such as subsystems/titan-pm)
git clone --recurse-submodules https://github.com/GitGuru29/ArchTitan-OS.git
cd ArchTitan-OS

# Clean previous build artifacts
sudo rm -rf tmp-work out

# Build, unit-test, and stage all native C++/Qt6 binaries into airootfs/
./scripts/build-staged.sh

# Build the ISO
sudo mkarchiso -v -w tmp-work/ -o out/ ./
```

The generated `.iso` is placed in the `out/` directory.

---

## Installation & Testing

### 1. Bare Metal Installation
1. Flash the generated ISO to a USB flash drive using `dd`, BalenaEtcher, or Rufus:
   ```bash
   sudo dd if=out/archtitan-*.iso of=/dev/sdX bs=4M status=progress oflag=sync
   ```
2. Boot the target machine in **UEFI mode** (disable Secure Boot).
3. On the live desktop, launch the **Calamares Graphical Installer** (<kbd>Super</kbd> + <kbd>I</kbd>).
4. Follow the step-by-step partition and user setup wizards to complete installation.
5. After installation, keep both Arch packages and ArchTitan OS apps up to date with:
   ```bash
   update          # runs pacman -Syu + tpac -Syu
   tpac-tui        # interactive terminal UI for Titan packages
   ```

### 2. QEMU / KVM Quick Runner
Use the bundled `run-vm.sh` script (with ISO auto-detection in `out/` or `Downloads/`) to test live or installed builds in QEMU:

```bash
./run-vm.sh          # Boot the live ISO
./run-vm.sh --disk   # Boot from installed qcow2 virtual disk
./run-vm.sh --fresh  # Wipe disk and perform fresh reinstall
```

### 3. VirtualBox Configuration
When testing inside VirtualBox, ensure the following VM settings are enabled to support Wayland:
- **System ➔ Motherboard:** Check `Enable EFI (special OSes only)`
- **Display ➔ Screen:** Video Memory = `128 MB`, Graphics Controller = `VMSVGA`
- **Display ➔ Screen:** Check `Enable 3D Acceleration`

---

## Team Structure & Subsystem Ownership

ArchTitan is developed as a modular group project organized into core OS components at the root and dedicated subsystem packages in `subsystems/`.

| Component | Category | Owner | Status | Directory |
| :--- | :--- | :--- | :--- | :--- |
| **Titan Package Manager (`tpac`)** | Ecosystem PM | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-pm/` |
| **Titan Hardware Manager** | Core Daemon | @GitGuru29 (Lead) | 🟢 Shipped (v3.11) | `titan-hwm-v3/` & `subsystems/titan-hwm/` |
| **ArchTitan Settings** | Core App | @GitGuru29 (Lead) | 🟢 Shipped | `archtitan-settings/` |
| **Titan Browser v2** | Core App | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-browser/` |
| **Titan Drivers** | Core Subsystem | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-drivers/` |
| **Titan Shell Daemon** | Desktop Runtime | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-shell/` |
| **Titan Power Menu & Workspace HUD** | Desktop Overlays | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-powermenu/`, `subsystems/titan-workspace-hud/` |
| **Titan Sandbox & AUR Shield** | Core Subsystem | @GitGuru29 (Lead) | 🟢 Shipped | `sandbox/` & `subsystems/titan-sandbox/` |
| **TitanFetch** | Core Utility | @GitGuru29 (Lead) | 🟢 Shipped | `titanfetch-src/` & `subsystems/titan-fetch/` |
| **Titan Quick Settings / Control Center** | Desktop Drawer | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-quicksettings/` |
| **Titan System Monitor** | System Overlay | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-sysmon/` |
| **Titan Media HUD** | Companion App | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-media-hud/` |
| **Titan Hotzones & Zone OSD** | Interaction Daemon | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-hotzones/` |
| **Titan Menu & Spotlight** | Launchers | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-menu/`, `subsystems/titan-spotlight/` |
| **Titan Tour v2** | Onboarding HUD | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-tour/` |
| **Titan Design Language (TDL)** | UI Library | @GitGuru29 (Lead) | 🟢 Shipped | `titan-ui/` |
| **Titan Wallpaper Picker & TAW** | Desktop Utilities | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-wallpaper-picker/`, `subsystems/titan-adaptive-wallpaper/` |
| **TitanFocus** | Ergonomics Engine | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/titan-focus/` |
| **ArchTitan Guard** | Security Enforcer | @GitGuru29 (Lead) | 🟢 Shipped | `subsystems/archtitan-guard/` |
| **Titan Boot Ceremony & Splash** | Boot Experience | @GitGuru29 (Lead) | 🟢 Shipped | `airootfs/usr/share/plymouth/themes/` |
| **BTRFS Snapshot Hook** | Safety Feature | @GitGuru29 (Lead) | 🟡 Planned / Spec | `docs/BTRFS_SNAPSHOT_HOOK_PLAN.md` |
| **Auto GPU Switcher** | Subsystem | @GitGuru29 (Lead) | 🟡 In Dev | `subsystems/auto-gpu-switcher/` |
| **TITAN AI** | Subsystem | @Kaveesha23dil | 🟡 In Dev | `subsystems/titan-ai/` |
| **TITAN Task Manager** | Subsystem | Anuradhi-Gunawardhana | 🟡 In Dev | `subsystems/titan-task-manager/` |
| **TITAN Share** | Subsystem | Zumrahassan222 | 🟡 In Dev | `subsystems/titan-share/` |
| **TITAN Mirror** | Subsystem | Zumrahassan222 | 🟡 In Dev | `subsystems/titan-mirror/` |

---

## Repository Rules & Contribution Guidelines

> **All team members must review and adhere to these guidelines before submitting changes.**

### Branch Protection & Pull Requests
- The `main` branch is protected. Direct commits are restricted.
- All contributions must be submitted via a **Pull Request (PR)** targeting `main`.
- PRs require at least **1 review and approval** from `@GitGuru29` before merging.
- Contributors must work exclusively within their assigned `subsystems/<name>/` directories.

### Protected OS Core Files (`CODEOWNERS`)

| Protected Path | Purpose |
| :--- | :--- |
| `airootfs/` | Rootfs overlay (systemd units, dotfiles, desktop configs, binary overlays) |
| `archtitan-settings/` | ArchTitan Settings application source |
| `titan-hwm-v3/` | Titan Hardware Manager private submodule |
| `titanfetch-src/` | TitanFetch utility source |
| `titan-ui/` | Titan Design Language (TDL) component library & tokens |
| `sandbox/` | Titan Sandbox daemon & policy parser source |
| `subsystems/titan-pm/` | Titan Package Manager (`tpac` / `titanpkg`) submodule |
| `subsystems/titan-hotzones/` | Hotzone pointer dwell daemon & Zone OSD source |
| `subsystems/titan-sysmon/` | System Monitor layer-shell overlay source |
| `subsystems/titan-quicksettings/` | Liquid Glass QuickSettings Control Center source |
| `subsystems/titan-tour/` | Titan Tour v2 LayerShell onboarding overlay source |
| `efiboot/` & `grub/` | EFI & GRUB bootloader configurations |
| `packages.x86_64` | Package manifest for live ISO generation |
| `pacman.conf` | Pacman package manager and repository configuration |
| `profiledef.sh` | Archiso build profile definitions and permissions |
| `install.sh` & `run-vm.sh` | Host installer and QEMU virtual test harness |
| `.github/` | CI/CD automation workflows and repository governance |

### Commit Message Format

```
<type>(<scope>): <short description>

Examples:
  feat(titan-pm): add interactive tpac-tui terminal package manager
  fix(settings): synchronize power profiles via UPower D-Bus
  feat(titan-media-hud): add async album art caching and MPRIS seeker
  docs(wiki): update branding and documentation across all wiki pages
```

---

## Documentation & Resources

Comprehensive guides and technical documentation are available on the [ArchTitan OS Wiki](https://github.com/GitGuru29/ArchTitan-OS/wiki):

| Topic | Description | Link |
| :--- | :--- | :--- |
| **System Architecture** | Subsystem layers, D-Bus IPC, and kernel interfaces | [Architecture Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Architecture) |
| **Titan Package Manager (`tpac`)** | CLI, `tpac-tui`, signed `.tpkg` updates, and publishing | [Titan Package Manager](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Package-Manager) |
| **Design System (TDL)** | Tokens, components, icon policy & consistency tooling | [`titan-ui/README.md`](titan-ui/README.md) |
| **Building the ISO** | Archiso compilation steps and dependency handling | [Build Documentation](https://github.com/GitGuru29/ArchTitan-OS/wiki/Building-the-ISO) |
| **Installation Guide** | UEFI partitioning, live environment, and VM setup | [Installation Manual](https://github.com/GitGuru29/ArchTitan-OS/wiki/Installation-Guide) |
| **Boot Ceremony & Splash** | "Rise, Titan." first-boot ceremony and daily Plymouth splash | [Boot Ceremony & Splash](https://github.com/GitGuru29/ArchTitan-OS/wiki/Boot-Ceremony-and-Splash) |
| **Hardware Manager** | Autonomous background resource management CLI & service guide | [THM Documentation](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Hardware-Manager) |
| **Titan Sandbox** | Namespaces, Landlock LSM, seccomp-BPF, and AUR shield | [Sandbox Manual](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Sandbox) |
| **Titan Quick Settings** | Redesigned Control Center, Titan Pulse, Titan Share & Calendar | [Quick Settings Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-QuickSettings) |
| **Titan System Monitor** | Real-time layer-shell telemetry HUD with zero idle overhead | [System Monitor Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Sysmon) |
| **Titan Menu** | Keyboard-first command palette & shortcut cheat sheet | [Titan Menu Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Menu) |
| **Titan Media HUD** | Dynamic Island overlay and power menu | [Media HUD Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Media-HUD) |
| **Titan Hotzones & OSD** | Edge & corner cursor dwell daemon and OSD visualizer | [Hotzones Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Hotzones) |
| **Titan Tour v2** | Cinematic LayerShell interactive onboarding walkthrough | [Titan Tour Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Tour) |
| **Titan Wallpaper Picker & TAW** | Visual wallpaper gallery and OKLab adaptive wallpaper engine | [Wallpaper Picker](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Wallpaper-Picker) · [TAW](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Adaptive-Wallpaper) |
| **TitanFocus** | Advisory developer focus & ergonomics engine | [TitanFocus Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Focus) |
| **Titan Browser v2** | C++20 WebKitGTK browser, Lethe metasearch & smart launcher | [Titan Browser Docs](subsystems/titan-browser/README.md) · [Browser Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Browser) |
| **Titan Drivers** | Hardware scanner, GPU/Wi-Fi/laptop/VM driver stack & Polkit rules | [`subsystems/titan-drivers/README.md`](subsystems/titan-drivers/README.md) |
| **Titan Power Menu & Overview** | LayerShell power overlay and 2×5 Workspace Overview HUD | [`titan-powermenu`](subsystems/titan-powermenu/README.md) · [`titan-workspace-hud`](subsystems/titan-workspace-hud/README.md) |
| **ArchTitan Settings** | System control center, Display revert guard, Drivers & Security telemetry | [Settings Manual](https://github.com/GitGuru29/ArchTitan-OS/wiki/ArchTitan-Settings) |
| **TitanFetch** | Sub-millisecond CLI & Glassmorphic HUD system info utility | [TitanFetch Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/TitanFetch) |
| **Titan Share** | P2P file sharing daemon, Android client & storage layout | [Titan Share Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Titan-Share) |
| **Desktop Environment** | Hyprland config, Waybar, shells, and keybindings | [Desktop Configuration](https://github.com/GitGuru29/ArchTitan-OS/wiki/Desktop-Environment) |
| **Developer Guide** | Repo layout, TDL rules, and contributor standards | [Developer Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Developer-Guide) |
| **Roadmap & Status** | Implementation matrix and release milestones | [Roadmap & Status](https://github.com/GitGuru29/ArchTitan-OS/wiki/Roadmap-and-Status) |
| **Troubleshooting** | ISO builds, VMs, shell switching, and daemon diagnostics | [Troubleshooting Guide](https://github.com/GitGuru29/ArchTitan-OS/wiki/Troubleshooting) |

---

## License

- **ArchTitan OS (general project files):** Licensed under the **[Apache License 2.0](LICENSE)**.
- **Titan Hardware Manager (THM — private submodule `titan-hwm-v3/`):** **Proprietary — All Rights Reserved.** Source code, internal documentation, and future development of THM are maintained privately; no open-source license or patent grant is provided for the private THM codebase.
- **Upstream & Third-Party Software:** Arch Linux and bundled upstream packages remain subject to their respective licenses.

<br />

---

<div align="center">

<img src="assets/logo.png" alt="ArchTitan OS Logo" width="150" />

### **ArchTitan OS**
*Rise, Titan. — High-Performance Wayland Linux Distribution*

[![License](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)
[![THM License](https://img.shields.io/badge/THM_License-Proprietary-red.svg)](#license)
[![GitHub](https://img.shields.io/badge/GitHub-ArchTitan--OS-181717?logo=github)](https://github.com/GitGuru29/ArchTitan-OS)

</div>
