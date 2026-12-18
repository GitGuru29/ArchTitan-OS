# Titan Drivers (`titan-drivers`)

Hardware-aware driver detection, Realtek quirk provisioning, and Calamares / first-boot driver installer for **ArchTitan OS**.

## Capabilities

- **Zero-assumption sysfs probing:** Inspects `/sys/bus/pci/devices` and `/sys/bus/usb/devices` (including composite USB interface classes and CD-ROM driver-mode dongles), resolves vendor/device labels via `/usr/share/hwdata/{pci,usb}.ids`, and queries `<kver>/modules.alias` via POSIX `fnmatch`.
- **Realtek stability matrix:**
  - **PCIe Wi-Fi (`rtw89`, `rtw88`, `rtl8723be`, `rtl8821ae`, `rtl8188ee`, `rtl8192ee`):** Verifies `linux-firmware-realtek` and deploys non-destructive `/etc/modprobe.d/90-titan-realtek-*.conf` ASPM/power-save quirks. Auto-queues `rtw89-dkms-git` / `rtw88-dkms-git` if unbound.
  - **USB Wi-Fi (`rtl8811cu`/`8821cu`, `8822bu`, `8812au`/`8814au`, `8188eu`/`gu`/`ftv`, `8192eu`, CD-ROM `0bda:1a2b`):** Ensures `usb_modeswitch` + firmware, auto-queues AUR DKMS (`rtl8821cu-dkms-git`, `rtl88x2bu-dkms-git`, `rtl88xxau-aircrack-dkms-git`, etc.) when unbound, and offers in-kernel vs DKMS/monitor switching (`titan-drivers switch`).
  - **Ethernet (`r8169` vs `r8168-dkms`, `r8125-dkms`, `r8126-dkms`, USB `r8152`):** Preserves stable in-kernel `r8169` + `rtl_nic` firmware by default while providing 1-command switching to out-of-tree DKMS (`r8168-dkms` / `r8125-dkms` / `r8126-dkms`) with automatic `r8169` blacklist management.
  - **Bluetooth (`btusb`/`btrtl`):** Matches known Realtek BT IDs plus any `0bda` USB Bluetooth HCI (`e0:01:01`) device, ensuring `rtl_bt` firmware, `bluez`, and `btusb enable_autosuspend=0 reset=1`.
- **Hybrid Installer Integration:**
  - **Live ISO:** `titan-drivers-live.service` runs `titan-drivers apply --live-quirks --reload` before `NetworkManager` / `bluetooth`.
  - **Calamares:** `shellprocess.conf` runs `titan-drivers install --calamares` before `initcpio`, baking `/etc/modprobe.d/*.conf`, attempting online `pacman` installs, and writing `/etc/archtitan-postinstall/drivers.list` for offline fallback or AUR DKMS compilation on first boot via `archtitan-postinstall`.
  - **Settings UI:** Integrated into `archtitan-settings` (`DriversPage.qml` + `DriversManager` backend).

## Build & Test

```bash
./subsystems/titan-drivers/build.sh
```

