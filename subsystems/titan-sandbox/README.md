# Titan Sandbox (`subsystems/titan-sandbox`)

> **Owner:** [@GitGuru29](https://github.com/GitGuru29)  
> **Subsystem:** Titan Sandbox & 4-Layer AUR Malware Shield  
> **Language:** C++20 (`titan-sandboxd`), Python 3 (`titan-aur-scan`), Bash (`titan-aur-build`, `titan-exec-hook`)  
> **Status:** ✅ Production Hardened (v2)

## Overview

`subsystems/titan-sandbox` contains the open-source ArchTitan OS application sandbox engine and 4-Layer AUR Supply-Chain Malware Shield:

- **Layer 1 (`src/titan-sandboxd.cpp`)** — Unprivileged Linux namespace + Landlock LSM + `libseccomp` + capability-drop + secret-masking isolation engine (no setuid required).
- **Layer 2 (`airootfs/usr/local/bin/titan-aur-build` + `aur-build.toml`)** — Offline sandboxed `makepkg` builder with optional Snapper snapshot (when configured) and auto-quarantine registration.
- **Layer 3 (`airootfs/usr/local/bin/titan-aur-scan`)** — Zero-dependency static scanner for `PKGBUILD`, `.install` scripts, and `.pkg.tar.*` archives.
- **Layer 4 (`airootfs/usr/local/bin/titan-exec-hook` + `aur-untrusted.toml`)** — Fail-closed launch dispatcher with AUR auto-quarantine and `--trust`/`--untrust` management.

## Build & Install

```bash
./subsystems/titan-sandbox/build.sh
```

Compiles `titan-sandboxd` with CMake (`libseccomp`, `libcap`) and stages the binary into `airootfs/usr/local/bin/titan-sandboxd`.

## Run Security Tests

```bash
python3 subsystems/titan-sandbox/tests/test_aur_shield.py
```

## Documentation

- Full architecture & policy guide: [`wiki/Titan-Sandbox.md`](../../wiki/Titan-Sandbox.md)
