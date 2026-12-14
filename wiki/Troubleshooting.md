<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Troubleshooting Guide

This guide provides solutions for common issues encountered during **ISO building**, **Virtual Machine testing**, **Wayland sessions**, **Shell switching**, **Power Profiles**, **`tpac` updates**, **Calamares installation**, and **custom daemons**.

---

## Quick Diagnostic Index

- [ISO Build Failures](#iso-build-failures)
- [Virtual Machine Issues (VirtualBox & QEMU)](#virtual-machine-issues)
- [Calamares Installer Issues](#calamares-installer-issues)
- [Shell Switching (Fish ↔ Bash) & Terminal Issues](#shell-switching-fish--bash--terminal-issues)
- [Power Profile Synchronization Issues](#power-profile-synchronization-issues)
- [TDL 3.0 Unified Theming (GTK3 / GTK4 / Qt6 / Qt5)](#tdl-30-unified-theming-gtk3--gtk4--qt6--qt5)
- [Titan Package Manager (`tpac`) Issues](#titan-package-manager-tpac-issues)
- [Hyprland & Wayland Issues](#hyprland--wayland-issues)
- [Live ISO Boot & Immutability Guard Issues](#live-iso-boot--immutability-guard-issues)
- [Titan Hardware Manager (`titan-hwm`) Issues](#titan-hardware-manager-issues)
- [TitanShare Issues](#titanshare-issues)
- [Titan Sandbox Issues](#titan-sandbox-issues)

---

## ISO Build Failures

### 1. `pacstrap` Mirror Errors or Timeout

**Symptom**: `mkarchiso` fails during initial package download with HTTP 404 or connection reset errors.

**Solution**:
1. Refresh your host mirror list before running `mkarchiso`:
   ```bash
   sudo reflector --latest 10 --protocol https --sort rate --save /etc/pacman.d/mirrorlist
   ```
2. Verify `/etc/pacman.conf` and `pacman.conf` in the repo root have valid mirrors.

---

### 2. Qt6 / LayerShell Build Failure

**Symptom**: Compiling Qt6 apps (`titan-quicksettings`, `titan-sysmon`, `titanfetch`, `archtitan-settings`) fails with missing Qt6 or `LayerShellQt` CMake targets.

**Solution**:
```bash
sudo pacman -S qt6-base qt6-declarative qt6-wayland layer-shell-qt cmake base-devel
```

---

### 3. SquashFS Memory Exhaustion (OOM During Compression)

**Symptom**: `mkarchiso` exits with `Out of memory` or `Killed` during SquashFS compression.

**Solution**:
Limit `-processors` in `profiledef.sh` or enable a swap file on the build host.

---

## Virtual Machine Issues

### 1. Hyprland Crashes / Black Screen in VirtualBox

**Solution**: Configure VirtualBox with these exact settings:
- **System → Motherboard**: Check `Enable EFI (special OSes only)`
- **Display → Screen**: Video Memory = `128 MB`, Graphics Controller = `VMSVGA`, **Enable 3D Acceleration** = Checked

### 2. QEMU Boot Failure (`No bootable device`)

**Solution**: Install OVMF UEFI firmware and QEMU:
```bash
sudo pacman -S edk2-ovmf qemu-desktop
```

---

## Calamares Installer Issues

### Calamares Fails to Launch on Live ISO (Display Permission Error)

**Solution**: Always launch Calamares via the bundled helper script (or press <kbd>Super</kbd> + <kbd>I</kbd>):
```bash
launch-installer
```
The helper sets `XDG_RUNTIME_DIR` and Wayland/XWayland root display access automatically.

---

## Shell Switching (Fish ↔ Bash) & Terminal Issues

### Kitty Still Opens Fish After Running `chsh -s /bin/bash`

**Cause**: Older `~/.config/kitty/kitty.conf` files hardcoded `shell fish`, overriding `/etc/passwd`.

**Solution**:
Ensure your `~/.config/kitty/kitty.conf` uses:
```ini
shell .
```
`shell .` tells Kitty to respect your user's configured login shell (`chsh -s /bin/bash` or `chsh -s /usr/bin/fish`). Log out and back in (or open a new login shell) for `chsh` changes to take effect.

---

## Power Profile Synchronization Issues

### Power Profile Stuck or Failing to Switch Across Control Center / Settings / Sysmon

**Solution**:
1. Verify `power-profiles-daemon` is enabled and running:
   ```bash
   sudo systemctl enable --now power-profiles-daemon.service
   powerprofilesctl list
   ```
2. Verify the Wayland polkit rule exists at `/usr/share/polkit-1/rules.d/50-archtitan-power.rules`.
3. Test cycling directly from the terminal:
   ```bash
   titan-cycle-power
   ```
   Control Center (`titan-quicksettings`), **ArchTitan Settings**, **Titan System Monitor**, and **Waybar** all subscribe to `org.freedesktop.UPower.PowerProfiles` / `net.hadess.PowerProfiles` and update live.

---

## TDL 3.0 Unified Theming (GTK3 / GTK4 / Qt6 / Qt5)

### Default GTK or Qt6 Apps Don't Match the Active ArchTitan Theme

**Solution**:
1. Ensure `qt6ct` and `adw-gtk-theme` are installed (included by default in fresh ISOs; on older/USB pen installs, install them once):
   ```bash
   sudo pacman -S --needed qt6ct adw-gtk-theme
   ```
2. Verify `QT_QPA_PLATFORMTHEME` is exported as `qt6ct:qt5ct` in `~/.config/hypr/hyprland.lua` / `hyprland.conf`.
3. Re-generate all GTK3/GTK4 CSS and Qt5/Qt6 active palettes immediately:
   ```bash
   titan-theme apply
   ```
   Restart any open GTK/Qt Widgets apps so they pick up the regenerated `~/.config/gtk-{3.0,4.0}/gtk.css` and `~/.config/qt{5,6}ct/colors/archtitan-active.conf`.

---

## Titan Package Manager (`tpac`) Issues

### 1. `tpac -Syu` Reports Signature or Keyring Error

**Solution**:
1. Confirm `/etc/titanpkg/repos.d/archtitan.json` points to `https://GitGuru29.github.io/Titan-pm`.
2. Ensure the trusted public key is installed at `/etc/titanpkg/trusted.gpg`.
3. Refresh the index and verify installed files:
   ```bash
   sudo tpac -Sy
   tpac -Qk
   ```

### 2. Running Interactive TUI

If you prefer a visual terminal interface instead of CLI flags:
```bash
tpac-tui
```

---

## Live ISO Boot & Immutability Guard Issues

### Live ISO Boot Delay (3–5 Minutes Before Plymouth/Hyprland)

**Cause**: Early boot waiting on NTP sync (`systemd-time-wait-sync.service`), immutability guard running before D-Bus, or low VM entropy during GPG keyring init.

**Fixed in ArchTitan OS**:
- `systemd-time-wait-sync.service` is unlinked from `sysinit.target.wants`.
- `archtitan-immutable-guard.service` runs under `multi-user.target` after D-Bus.
- `haveged.service` supplies instant entropy for VMs.

---

## Hyprland & Wayland Issues

### Hardware Cursor Invisible or Glitching in VMs

Ensure `~/.config/hypr/hyprland.conf` / `hyprland.lua` includes:
```ini
env = AQ_NO_MODIFIERS,1

cursor {
    no_hardware_cursors = true
}
```

---

## Titan Hardware Manager Issues

### 1. Daemon Socket Not Found (`/tmp/titan_hwm.sock` missing)

```bash
systemctl status titan-hwm
journalctl -u titan-hwm -b --no-pager -n 50
sudo systemctl restart titan-hwm
```

### 2. cgroup Sub-Slice Delegation Failure

Verify `archtitan.slice` has `Delegate=yes` and `cpu memory pids` enabled:
```bash
systemctl show -p Delegate archtitan.slice
cat /sys/fs/cgroup/archtitan.slice/cgroup.subtree_control
sudo systemctl daemon-reload && sudo systemctl restart titan-hwm
```

---

## TitanShare Issues

### Pairing PIN Missing (`/run/titanshare/titanshare-pin.json`) or Storage Permission Error

```bash
systemctl status titanshare-daemon
ls -ld /run/titanshare/ /var/lib/titanshare/received_files
sudo systemctl restart titanshare-daemon
```

---

## Titan Sandbox Issues

### Application Fails to Launch Under Sandbox Policy

1. Inspect sandbox logs and check policy mapping:
   ```bash
   tail -n 50 /var/log/titan-sandbox/exec.log
   titan-exec-hook --query <app-name>
   ```
2. Verify a policy file without launching:
   ```bash
   titan-sandboxd /etc/titan-sandbox/policies/general-gui.toml --verify
   ```
3. If an AUR binary is quarantined in `aur-untrusted.toml` and you trust it after auditing, promote it:
   ```bash
   titan-exec-hook --trust <app-name> general-gui.toml
   ```
