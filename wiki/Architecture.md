<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Architecture

ArchTitan OS is organized into four layers. Each layer has a clear responsibility, and custom services sit between the Wayland compositor and the kernel rather than patching behavior at the application level.

---

## Layer Overview

```mermaid
graph TD
    subgraph L4["Application Layer"]
        TPAC[Titan Package Manager<br>tpac / tpac-tui]
        TS_GUI[ArchTitan Settings]
        TF[TitanFetch]
        BL[Smart Browser Launcher]
        Cal[Calamares Installer]
        Apps[Dev Tools & Compilers]
    end

    subgraph L3["System Services & Overlays"]
        THM[Titan Hardware Manager v3.11]
        TS[Titan Sandbox & AUR Shield]
        HUD[Titan Media HUD Dynamic Island]
        TSM[Titan System Monitor]
        TQ[Titan Quick Settings & Titan Pulse]
        TM[Titan Menu & Spotlight]
        THZ[Titan Hotzones & Zone OSD]
        TWP[Titan Wallpaper Picker & TAW]
        TFOC[TitanFocus]
        TT[Titan Tour v2]
        Slices[archtitan.slice cgroups]
    end

    subgraph L2["Desktop Environment Layer"]
        H[Hyprland Compositor]
        WB[Waybar Status Bar]
        SW[SwayNC / Notifications]
        SDDM[SDDM Display Manager]
    end

    subgraph L1["Base System Layer"]
        Arch[Arch Linux + linux kernel]
        Pac[pacman + tpac]
        SysD[systemd + power-profiles-daemon]
        Pipe[PipeWire / NetworkManager / BlueZ]
    end

    L4 --> L3
    L3 --> L2
    L2 --> L1
```

| Layer | Purpose | Key Technologies |
| :--- | :--- | :--- |
| **Base** | Bootable rootfs, kernel, firmware, power & networking | archiso, pacstrap, mkinitcpio, systemd, `power-profiles-daemon` |
| **Desktop** | Wayland session, input, unified TDL 3.0 visuals (GTK3/GTK4/Qt6/Qt5), session management | Hyprland, `titan-shell`, Waybar, SwayNC, `titan-theme` (`adw-gtk-theme`, `qt6ct`/`qt5ct`), SDDM, PipeWire |
| **Services & Overlays** | Workload-aware resource control, app isolation, unified LayerShell overlays & sidebars | C++17/C++20 daemons, cgroups v2, PSI, Landlock, seccomp, Qt6 LayerShell (`ArchTitan.TitanUI`) |
| **Application** | Native C++20 package management, TDL 3.0 settings GUI, telemetry, browser launcher, and installer | `tpac` / `tpac-tui` (C++20), ArchTitan Settings (Qt6), TitanFetch (Qt6), `titan-browser-launch`, Calamares |

---

## ISO Build Pipeline

The repository is an [archiso](https://wiki.archlinux.org/title/Archiso) profile. `profiledef.sh` defines image metadata, compression, and file permissions for the live environment.

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant MK as mkarchiso
    participant PS as pacstrap
    participant AI as airootfs overlay
    participant OUT as out/*.iso

    Dev->>MK: mkarchiso -v -w tmp-work -o out ./
    MK->>PS: Install packages.x86_64
    PS-->>MK: Bootstrap rootfs
    MK->>AI: Merge airootfs/ configs, scripts & binaries
    AI->>AI: Stage Titan apps, LayerShell overlays, tpac/titanpkg & seeded DB
    MK->>MK: SquashFS (zstd) + GRUB/EFI boot
    MK->>OUT: archtitan-YYYY.MM.DD-x86_64.iso
```

### Key paths

| Path | Role |
| :--- | :--- |
| `profiledef.sh` | ISO name, boot modes, squashfs options, permission map |
| `packages.x86_64` | Package list installed into live/install target |
| `pacman.conf` | Mirror and repo configuration for the build |
| `airootfs/` | Overlay copied onto the rootfs (configs, systemd units, `tpac`, binaries) |
| `grub/` / `efiboot/` | Bootloader configuration & unicode font resources |
| `subsystems/` | Dedicated directories for OS & group subsystems (`titan-pm`, `titan-quicksettings`, `titan-sysmon`, `titan-menu`, `titan-spotlight`, `titan-media-hud`, `titan-hotzones`, `titan-wallpaper-picker`, `titan-adaptive-wallpaper`, `titan-focus`, `titan-tour`, `titan-sandbox`, `titan-share`, `titan-hwm`, etc.) |
| `titan-ui/` | Titan Design Language 3.0 (TDL 3.0) QML module (`ArchTitan.TitanUI` — C++ `ThemeBackend` + `TitanWindowChrome`) & `TitanPalette.h` |
| `archtitan-settings/` | ArchTitan Settings C++/Qt6 control center source |
| `titan-hwm-v3/` | Titan Hardware Manager private Git submodule (proprietary C++ resource management daemon) |
| `titanfetch-src/` | TitanFetch C++/Qt6 application source |
| `sandbox/` | Titan Sandbox C++ daemon & policy loader source |
| `airootfs/usr/share/plymouth/themes/` | Plymouth boot splash themes (including "Rise, Titan." ceremony) |
| `.github/` | GitHub Actions CI workflows (`build-iso.yml`, `deploy-wiki.yml`, `ui-consistency.yml`), CODEOWNERS, and PR template |

---

## Titan Hardware Manager (`titan-hwm`)

THM is ArchTitan's autonomous C++ background resource management service running under `archtitan.slice`. It coordinates with the Hyprland session and Linux kernel resource controls to keep interactive foreground workflows responsive during heavy CPU, memory, and I/O load while publishing live telemetry to desktop widgets and `titan-sysmon`.

Source code and internal design specifications are maintained in the private `titan-hwm-v3/` submodule. For user-facing CLI commands and service integration details, see the [Titan Hardware Manager](Titan-Hardware-Manager) guide.

---

## Titan Sandbox — Launch Interception

Every user-initiated app launch from Hyprland keybindings goes through `titan-exec-hook`, which resolves a TOML policy and delegates to `titan-sandboxd`. System `exec-once` daemons (Waybar, PipeWire, etc.) are intentionally **not** sandboxed.

```mermaid
flowchart TD
    A[User keybind / launcher] --> H[titan-exec-hook]
    H --> M{Policy map lookup}
    M -->|titan-browser / firefox / chromium| B[browser.toml]
    M -->|archtitan-settings / code| D[system-dev.toml]
    M -->|AUR quarantined binary| Q[aur-untrusted.toml]
    M -->|unknown| U[unknown.toml]
    B --> S[titan-sandboxd]
    D --> S
    Q --> S
    U --> S
    S --> N[Namespaces + Landlock + seccomp + caps]
    N --> E[exec real binary]
```

Policies define filesystem allowlists, network access, device nodes, and syscall risk tiers. See [Titan Sandbox](Titan-Sandbox) for full details on the 4-layer AUR shield and policy authoring.

---

## IPC & State Files

| Path | Purpose |
| :--- | :--- |
| `/tmp/titan_hwm.sock` | THM UNIX socket — CLI queries (`titan-hwm status`) |
| `/run/archtitan/thm-state.json` | Live telemetry (pressure, memory, workloads) read by CLI/Waybar/titan-sysmon/titanfetch |
| `org.freedesktop.UPower.PowerProfiles` | System D-Bus power profile bus synced live across Control Center, Settings, Sysmon, and Waybar |
| `/usr/local/bin/titan-hud-gpu` | Telemetry provider script for Titan Media HUD |
| `/usr/local/bin/titan-hud-context` | Workspace focus & THM state reader for Titan Media HUD |
| `/var/log/titan-sandbox/exec.log` | Sandbox launch and policy resolution logs |
| `/var/lib/titanpkg/` | Titan Package Manager (`tpac`) local installed package database |

---

## Security Model

- **THM runs as root** — required for cgroup management and kernel resource controls. Managed via `titan-hwm.service` under `archtitan.slice`.
- **Sandbox runs per-app** — reduces blast radius of compromised GUI apps and quarantines newly installed AUR executables with Landlock LSM, namespaces, secret masking, and seccomp-BPF.
- **Signed First-Party Updates** — `tpac` verifies GPG signatures on the ArchTitan repository index and restricts writes to configured `allowed_prefixes`.
- **Live ISO Immutability Guard** — `archtitan-immutable-guard.service` handles squashfs/overlayfs immutability with non-blocking error flags (`ExecStart=-`, `SuccessExitStatus=0 1 2 255`) ensuring live booting never hangs.
- **Live ISO** — screen lock is disabled (`Super+Alt+L` / `Ctrl+Alt+L` noop) to prevent lockout; Calamares runs via `launch-installer` handling Wayland/XWayland root socket permissions.

---

## TitanShare Architecture & Storage Path Resolution

TitanShare operates as a native C++ daemon coupled with an Android Jetpack Compose application:
* **Base Storage Resolution**: Root execution defaults to `/var/lib/titanshare`, normal user to `$HOME/.local/share/titanshare`, and fallback to `/tmp/titanshare`.
* **Sanitized File Layout**: Received files are saved in `<DATA_DIR>/received_files` with strict path traversal sanitization; outgoing files are staged in `<DATA_DIR>/send_to_android`.
* **Systemd Sandboxing & IPC**: Runs under systemd with `ProtectSystem=strict`, `StateDirectory=titanshare`, and `RuntimeDirectory=titanshare`. Generates runtime pairing PINs at `/run/titanshare/titanshare-pin.json` monitored by ArchTitan Settings GUI (`QFileSystemWatcher`) and surfaced inside Control Center.
* **Protected Status**: Protected by THM to prevent disruption during high-volume LAN transfers. See [Titan Share](Titan-Share) for full specs.

---

## Group Subsystems in Active Development

- **TitanShare** — mDNS P2P file transfer daemon & Android app ([Titan Share](Titan-Share))
- **TitanMirror** — Wayland-native Android screen mirroring
- **Auto GPU Switcher** — automated iGPU/dGPU PRIME routing
- **TITAN AI** — Unified C++ developer AI assistant (`subsystems/titan-ai/`)
- **TITAN Task Manager** — advanced process scheduling manager
- **Next-Gen Titan Browser** — next-generation first-party browser ([Titan Browser](Titan-Browser))

See [Roadmap & Status](Roadmap-and-Status) for the complete implementation matrix.
