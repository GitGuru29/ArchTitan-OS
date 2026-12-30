<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Sandbox & AUR Malware Shield

**Titan Sandbox** is ArchTitan OS's defense-in-depth application isolation and **4-Layer AUR Supply-Chain Malware Shield**. Built natively in C++20 on top of Linux kernel security primitives (namespaces, Landlock LSM, seccomp-BPF, capability drops, and environment scrubbing), it protects the host OS from both compromised desktop applications and malicious AUR packages.

---

## 4-Layer AUR Malware Shield

AUR supply-chain attacks (trojanized `PKGBUILD` scripts, malicious `.install` hooks, staged `curl|sh` downloaders, and credential stealers) attack at three points: **build time**, **install time**, and **runtime**. Titan Sandbox defends all three:

```mermaid
flowchart TD
    AUR["AUR Package / Local PKGBUILD"] --> L3A["Layer 3: titan-aur-scan<br>(Static PKGBUILD & .install Audit)"]
    L3A -->|CRITICAL Finding| BLOCK1["HARD BLOCK (Exit 2)<br>Zero code executed"]
    L3A -->|Clean / Reviewed| FETCH["makepkg --verifysource --nodeps<br>(Download & Checksum Verify ONLY)"]
    FETCH --> L2["Layer 2: titan-aur-build<br>Runs makepkg inside titan-sandboxd (aur-build.toml)"]
    L2 --> L1["Layer 1: titan-sandboxd v2<br>Offline CLONE_NEWNET • Zero $HOME • Secret Masking<br>Landlock LSM • Seccomp-BPF • Dropped Caps"]
    L1 --> L3B["Layer 3b: titan-aur-scan --pkg<br>(Audit .pkg.tar.zst, SUID bits, .INSTALL, persistence paths)"]
    L3B -->|CRITICAL Finding| BLOCK2["HARD BLOCK (Exit 2)<br>Refuse pacman -U"]
    L3B -->|Approved| SNAP["Best-Effort Snapper Snapshot (if configured) + pacman -U"]
    SNAP --> L4["Layer 4: Auto-Quarantine<br>Binaries added to /etc/titan-sandbox/aur-quarantine.list"]
    L4 --> EXEC["titan-exec-hook routes runtime launches -> aur-untrusted.toml<br>(Offline • Strict Seccomp • Fail-CLOSED)"]
```

### Layer 1 — Hardened `titan-sandboxd` v2 Engine
- **Unprivileged Linux Namespaces**: Mount (`MS_REC | MS_PRIVATE`), PID, User (parent↔child `pipe2` sync), IPC, UTS, and optional Network (`CLONE_NEWNET`).
- **Secret & Persistence Path Masking**: Hard-coded over-mount masking (`tmpfs`/RO or `/dev/null`) of **27 sensitive `$HOME` locations** (`.ssh`, `.gnupg`, `.aws`, `.kube`, `.docker`, `.npmrc`, `.pypirc`, `.netrc`, `.git-credentials`, `.password-store`, keyrings, `.config/systemd`, `.config/autostart`, `.config/hypr`, `.config/fish`, `.bashrc`/`.zshrc`/`.profile`, and browser profiles).
- **Zero Raw Host D-Bus Exposure**: Never bind-mounts `/run/user`. Desktop policies surgically forward only `WAYLAND_DISPLAY` and `pipewire-0` / `pulse/native`, blocking D-Bus escapes (`org.freedesktop.systemd1`).
- **Linux Landlock LSM**: Runtime ABI detection (`landlock_create_ruleset` / `landlock_restrict_self`) adds filesystem allowlisting even if mount boundaries were bypassed.
- **Hardened `libseccomp` Tiers**: Blocks `ptrace` (except explicit `dev-debug`), `mount`/`umount2`/`pivot_root`/`chroot`/`unshare`/`setns`/`bpf`/`io_uring`/`userfaultfd`, blocks `TIOCSTI`/`TIOCLINUX` terminal injection ioctls, and restricts offline `socket()` to `AF_UNIX` only.
- **Environment & Resource Hardening**: Strips `DBUS_SESSION_BUS_ADDRESS`, `SSH_AUTH_SOCK`, `AWS_*`, `*_TOKEN`, `*_SECRET`, `*_API_KEY`, `LD_PRELOAD`; enforces `PR_SET_NO_NEW_PRIVS`, `PR_SET_DUMPABLE(0)`, `RLIMIT_CORE=0`, `RLIMIT_NPROC`, and `RLIMIT_FSIZE`.

### Layer 2 — Offline Sandboxed AUR Builder (`titan-aur-build`)
```bash
titan-aur-build <aur-package-name | /path/to/pkgbuild-dir> [--no-install] [--keep-build]
```
1. Stages the AUR repo in an ephemeral directory and runs `titan-aur-scan`.
2. Runs `makepkg --verifysource --nodeps` to fetch and checksum-verify sources without executing build scripts.
3. Executes `makepkg` inside `titan-sandboxd /etc/titan-sandbox/policies/aur-build.toml` (**completely offline via `CLONE_NEWNET`, zero `$HOME`, fail-closed**).
4. Audits the produced `.pkg.tar.*` archive, creates a best-effort Snapper pre-install snapshot when `snapper` is configured on Btrfs, installs via `pacman -U`, and adds new executables to `/etc/titan-sandbox/aur-quarantine.list`.

### Layer 3 — Static AUR & Package Scanner (`titan-aur-scan`)
```bash
titan-aur-scan /path/to/PKGBUILD_dir
titan-aur-scan --pkg /path/to/package.pkg.tar.zst
titan-aur-scan --json /path/to/PKGBUILD
```
Detects download-and-execute pipes (`curl | sh`), base64/hex/python obfuscated payloads, `/dev/tcp` and `nc` reverse shells, credential/wallet harvesting, `/etc/ld.so.preload` & sudoers tampering, SUID/SGID binaries, raw IP/paste stagers, and suspicious `.INSTALL` hooks. Returns exit `0` (`CLEAN`), `1` (`WARN`), or `2` (`CRITICAL` — hard block).

### Layer 4 — Runtime Auto-Quarantine & Fail-Closed `titan-exec-hook`
Newly installed AUR executables are automatically routed to `/etc/titan-sandbox/policies/aur-untrusted.toml` (offline, strict seccomp, isolated private directory, **fail-CLOSED**):

```bash
# Inspect policy resolution & quarantine status for a binary
titan-exec-hook --query my-aur-app

# List quarantined binaries and user trust overrides
titan-exec-hook --list-quarantine

# Promote a verified AUR app to a broader policy
titan-exec-hook --trust my-aur-app general-gui.toml

# Revoke trust override (returns app to aur-untrusted.toml)
titan-exec-hook --untrust my-aur-app
```

---

## Policy Files (`/etc/titan-sandbox/policies/`)

| Policy | Target | Network | Desktop Sockets | Seccomp Tier | Fail-Closed |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `aur-build.toml` | Sandboxed `makepkg` builds | Offline | None | `aur-build` | **Yes** |
| `aur-untrusted.toml` | Auto-quarantined AUR binaries | Offline | Wayland + PipeWire | `strict` | **Yes** |
| `unknown.toml` | Unclassified binaries | Offline | None | `strict` | **Yes** |
| `browser.toml` | `titan-browser-launch`, Titan Browser, Firefox, Chromium, Brave | Online | Wayland + PipeWire | `medium` | **Yes** |
| `general-gui.toml` | File managers, desktop GUI utilities | Offline | Wayland + PipeWire | `medium` | No |
| `media.toml` | MPV, VLC, Spotify | Online | Wayland + PipeWire | `medium` | No |
| `system-dev.toml` | Compilers, editors, Kitty | Offline | Wayland only | `low` | No |
| `web-dev.toml` | Node.js, Vite, Bun | Online | None | `low` | No |
| `android-dev.toml` | Android Studio, Gradle, ADB, Emulator | Online | Wayland + PipeWire | `medium` | No |

---

## Verification & Debugging

Verify any policy without launching an application:

```bash
titan-sandboxd /etc/titan-sandbox/policies/aur-build.toml --verify
```

Runtime launch and refusal logs are written to `/var/log/titan-sandbox/exec.log` and `/var/log/titan-sandbox/aur-build.log`.
