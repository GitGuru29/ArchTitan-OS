<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Building the ISO

ArchTitan OS is built with the official Arch Linux `archiso` tooling. You need a running Arch Linux (or Arch-based) host with sufficient disk space and network access.

---

## Prerequisites

### Required packages

```bash
sudo pacman -S archiso git base-devel cmake pkgconf wayland qt6-base qt6-declarative qt6-5compat qt6-svg qt6-wayland layer-shell-qt python
```

| Package | Why |
| :--- | :--- |
| `archiso` | ISO generation (`mkarchiso`) |
| `base-devel` + `cmake` + `pkgconf` + `wayland` | Compiles native C++/Qt6 ArchTitan apps, Wayland protocols, and subsystems |
| `qt6-base`, `qt6-declarative`, `qt6-5compat`, `qt6-svg`, `qt6-wayland`, `layer-shell-qt` | Build & LayerShell dependencies for `titan-ui`, `titan-shell`, `titan-tour`, `titan-powermenu`, `titan-focus`, `titan-hotzones`, `titanfetch`, and `archtitan-settings` |
| `python` | Used by `tpac` (`titanpkg`) staging/seeding scripts and UI consistency checks |

### Hardware recommendations

| Resource | Minimum | Recommended |
| :--- | :--- | :--- |
| Free disk | 15 GB | 30 GB+ |
| RAM | 4 GB | 8 GB+ |
| CPU | 2 cores | 4+ cores |

---

## Clone & Prepare

```bash
# Clone with public submodules (including subsystems/titan-pm)
git clone --recurse-submodules https://github.com/GitGuru29/ArchTitan-OS.git
cd ArchTitan-OS
```

Clean previous artifacts before a fresh build:

```bash
sudo rm -rf tmp-work out
```

Optionally refresh staged `tpac` (`titanpkg`) files from `subsystems/titan-pm/`:

```bash
./scripts/install-titan-pm.sh
```

Build, unit-test, and stage all native C++/Qt6 subsystems into `airootfs/` before running `mkarchiso`:

```bash
./scripts/build-staged.sh
```

---

## Build Command

```bash
sudo mkarchiso -v -w tmp-work/ -o out/ ./
```

### Flags explained

| Flag | Meaning |
| :--- | :--- |
| `-v` | Verbose output |
| `-w tmp-work/` | Build workspace (can be deleted after success) |
| `-o out/` | Output directory for the final ISO |
| `./` | Path to this archiso profile (repo root) |

On success, the ISO appears as:

```
out/archtitan-YYYY.MM.DD-x86_64.iso
```

The date comes from `profiledef.sh` → `iso_version`.

---

## Build Pipeline Internals

```mermaid
flowchart TD
    A[mkarchiso starts] --> B[pacstrap packages.x86_64]
    B --> C[Copy airootfs overlay]
    C --> D[Install Titan binaries, LayerShell overlays & TitanUI]
    C --> E[Stage tpac / titanpkg CLI, TUI & repo configs]
    C --> F[Install systemd units, polkit rules & sandbox policies]
    C --> G[Seed local tpac DB via scripts/seed-titan-pm-db.sh]
    D --> H[Apply profiledef.sh permissions]
    E --> H
    F --> H
    G --> H
    H --> I[mkinitcpio for live image]
    I --> J[SquashFS compress airootfs with zstd]
    J --> K[Assemble EFI + GRUB boot structure & fonts]
    K --> L[Write ISO to out/]
```

### What `profiledef.sh` controls

- **ISO identity** — name, label, publisher, version string
- **Boot mode** — UEFI via GRUB (`bootmodes=('uefi.grub')`)
- **Compression** — SquashFS with zstd
- **File permissions** — shadow files, sandbox log dirs, executable permissions for all binaries (`titan-quicksettings`, `titan-sysmon`, `titan-media-hud`, `titan-browser-launch`, `tpac`, `tpac-tui`, etc.) and systemd units

---

## Rebuilding Individual Components

During development you can rebuild individual applications and services without running a full ISO build cycle:

### Titan Design Language (`titan-ui`)
```bash
cd titan-ui
./build.sh
```

### Titan Quick Settings / Control Center (`titan-quicksettings`)
```bash
cd subsystems/titan-quicksettings
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cmake --install build
```

### Titan System Monitor (`titan-sysmon`)
```bash
cd subsystems/titan-sysmon
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cmake --install build
```

### TitanFetch (`titanfetch`)
```bash
cd titanfetch-src
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cp build/titanfetch /usr/bin/titanfetch
```

### ArchTitan Settings (`archtitan-settings`)
```bash
cd archtitan-settings
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cp build/archtitan-settings /usr/local/bin/archtitan-settings
```

### Titan Media HUD (`titan-media-hud`)
```bash
cd subsystems/titan-media-hud
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
sudo cp build/titan-media-hud /usr/local/bin/titan-media-hud
```

### Titan Package Manager (`tpac` / `tpac-tui`)
```bash
./scripts/install-titan-pm.sh
```

### Titan Hardware Manager (`titan-hwm` — Authorized Maintainers)
```bash
git submodule update --init titan-hwm-v3
./install.sh
```

---

## Reproducible Builds

Set `SOURCE_DATE_EPOCH` before building to pin timestamps in the ISO label and version:

```bash
export SOURCE_DATE_EPOCH=$(date -d '2026-01-01' +%s)
sudo mkarchiso -v -w tmp-work/ -o out/ ./
```

---

## Verify the ISO

```bash
# Check file type
file out/archtitan-*.iso

# Mount and inspect (optional)
sudo mount -o loop out/archtitan-*.iso /mnt
ls /mnt/arch/
sudo umount /mnt
```

---

## Quick VM Smoke Test

```bash
./run-vm.sh
```

`run-vm.sh` automatically detects the latest built ISO in `out/` or `Downloads/`. Requires `qemu-system-x86_64` and `edk2-ovmf`. See [Installation Guide → QEMU](Installation-Guide#qemukvm-recommended-for-development).

---

## Common Build Failures

| Symptom | Likely cause | Fix |
| :--- | :--- | :--- |
| `pacstrap` mirror errors | Stale mirror list | Edit `pacman.conf` or run `reflector` on host |
| Qt6 / LayerShell headers not found | Missing Qt6 dev packages | `sudo pacman -S qt6-base qt6-declarative qt6-wayland layer-shell-qt cmake` |
| Permission denied on `out/` | Previous root-owned files | `sudo rm -rf out tmp-work` |
| SquashFS OOM | Low RAM during compression | Limit `-processors` in `profiledef.sh` or enable swap |

More details: [Troubleshooting → ISO Build Failures](Troubleshooting#iso-build-failures).
