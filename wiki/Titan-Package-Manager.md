<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Package Manager (`tpac` / `titanpkg` & `tpac-tui`)

**Titan Package Manager** (`tpac` / `titanpkg`) is ArchTitan OS's dedicated, pacman-inspired **pure native C++20** package manager for installing, upgrading, verifying, and removing first-party ArchTitan OS applications, overlays, themes, curated wallpaper packs, and system utilities — completely independent of upstream Arch Linux repositories and with **zero Python runtime dependencies** on the OS.

- **Repository:** [GitGuru29/Titan-pm](https://github.com/GitGuru29/Titan-pm) (mounted as a submodule at `subsystems/titan-pm/`)
- **Default Package Repo:** `https://GitGuru29.github.io/Titan-pm`

---

## Architecture & Update Flow

ArchTitan OS uses a clean **dual-layer update model**:
- **`pacman`** manages base Arch Linux packages (kernel, drivers, libraries, upstream apps).
- **`tpac` (`titanpkg`)** manages all first-party ArchTitan OS packages (`.tpkg` signed archives) delivered directly from the `Titan-pm` GitHub Pages repository.

```mermaid
flowchart TD
    subgraph User["User & Shell"]
        UPD["update alias (Fish & Bash)"]
        CLI["tpac / titanpkg (Native C++20 CLI)"]
        TUI["tpac-tui (Native C++20 ncursesw TUI)"]
    end

    subgraph Engine["Native C++20 Engine (libcurl + libarchive + OpenSSL)"]
        SYNC["Sync & Signature Verification (GPG)"]
        TX["Atomic Installer & Prefix Guard"]
        DB["Local Package DB (/var/lib/titanpkg)"]
    end

    subgraph Remote["GitHub Pages Repository"]
        REPO["https://GitGuru29.github.io/Titan-pm<br>index.json + index.json.sig + *.tpkg"]
    end

    UPD -->|1. sudo pacman -Syu| PAC["Arch Linux pacman"]
    UPD -->|2. sudo tpac -Syu| CLI
    TUI --> Engine
    CLI --> Engine
    SYNC <-->|HTTPS + GPG Verify| REPO
    SYNC --> TX
    TX --> DB
```

---

## Everyday Usage (`tpac` CLI)

`tpac` intentionally mirrors `pacman` syntax so Arch users feel immediately at home:

| Command | Action |
| :--- | :--- |
| `update` | Runs `sudo pacman -Syu` followed by `sudo tpac -Syu` (both Fish & Bash) |
| `tupdate` | Runs `sudo tpac -Syu` (ArchTitan OS packages only) |
| `sudo tpac -Sy` | Refresh remote repository index |
| `sudo tpac -Syu` | Sync index and upgrade all installed ArchTitan packages |
| `tpac -Ss <query>` | Search available packages in the ArchTitan repo |
| `sudo tpac -S <pkg>` | Install or upgrade a specific Titan package |
| `sudo tpac -R <pkg>` | Remove an installed Titan package |
| `tpac -Q` | List all installed Titan packages |
| `tpac -Qi <pkg>` | Show detailed metadata, version, and dependencies for a package |
| `tpac -Qk [pkg]` | Verify installed files against recorded SHA-256 checksums |
| `tpac tui` / `tpac-tui` | Open the interactive terminal package manager UI |

---

## Interactive Terminal App (`tpac-tui`)

`tpac-tui` is a built-in, native C++20 `ncursesw` interactive application bundled directly into ArchTitan OS (also launchable from Spotlight / App Menu via **Titan Package Manager**):

- **Filter tabs:** All, Installed, Upgradable, Available, Wallpaper Packs, and Protected packages.
- **Live search (`/`):** Filter packages instantaneously by name or description.
- **Navigation:** Arrow keys or Vim bindings (`j`/`k` to navigate, `v` to verify checksums, `i` to install/upgrade, `r` to remove, `u` to sync/upgrade all, `q` to quit).
- **Minimal RAM & zero Python overhead:** Native ELF binary running cleanly even in minimal TTY recovery sessions.

---

## Managed Ecosystem Packages & Curated Wallpaper Packs

| Category | Packages |
| :--- | :--- |
| **Core & Security** | `titanpkg`, `titan-hwm`, `archtitan-guard`, `titan-sandbox`, `titan-ui` |
| **Desktop Shell & Overlays** | `titan-shell`, `titan-quicksettings`, `titan-sysmon`, `titan-media-hud`, `titan-menu`, `titan-spotlight`, `titan-powermenu`, `titan-workspace-hud`, `titan-hotzones`, `titan-tour`, `titan-focus` |
| **Utilities & Themes** | `titan-settings`, `titanfetch`, `titan-adaptive-wallpaper`, `titan-ai`, `archtitan-themes`, `archtitan-tools` |
| **Wallpaper Packs (Optional)** | `titan-wallpapers-*` (install into `/usr/share/backgrounds/archtitan/packs/` and appear automatically in **Titan Wallpaper Picker** & **ArchTitan Settings**) |

> **Protected packages:** `titan-hwm`, `titanpkg`, `archtitan-guard`, and `titan-ui` are marked in `/etc/titanpkg/titanpkg.json` under `protected_packages` to prevent accidental removal of critical OS infrastructure.

---

## Configuration & File Locations

| Path | Role |
| :--- | :--- |
| `/usr/local/bin/tpac` | Primary native C++20 CLI binary (`titanpkg` symlink) |
| `/usr/local/bin/tpac-tui` | Native C++20 `ncursesw` interactive TUI binary |
| `/etc/titanpkg/titanpkg.json` | Global settings, `allowed_prefixes`, `protected_packages`, `siglevel` |
| `/etc/titanpkg/repos.d/archtitan.json` | Active remote repository configuration |
| `/etc/titanpkg/trusted.gpg` | Trusted GPG keyring for signature verification |
| `/var/lib/titanpkg/` | Local installed package database |
| `/var/cache/titanpkg/` | Downloaded `.tpkg` package cache |
| `/usr/share/applications/titanpkg-tui.desktop` | Desktop menu launcher for `tpac-tui` |

---

## Publishing & ISO Seeding (Maintainers)

1. **Stage `tpac` into `airootfs/`:**
   ```bash
   ./scripts/install-titan-pm.sh
   ```
2. **Build & publish `.tpkg` packages:**
   Push or trigger the `.github/workflows/repo.yml` workflow in [GitGuru29/Titan-pm](https://github.com/GitGuru29/Titan-pm) to build manifests, sign `index.json` with `GPG_PRIVATE_KEY`, export `archtitan.gpg`, and deploy to GitHub Pages.
3. **Pre-seed installed DB during ISO build:**
   `scripts/seed-titan-pm-db.sh` seeds `/var/lib/titanpkg` inside the target rootfs so freshly installed ArchTitan OS systems immediately recognize shipped versions and receive clean OTA upgrades via `tpac -Syu`.
