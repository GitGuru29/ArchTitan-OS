# Titan Drivers (`titan-drivers`)

Hardware-aware driver detection, stability quirk provisioning, and Calamares / first-boot driver installer for **ArchTitan OS**.

## Supported Hardware Families

- **Realtek (`10ec` PCI / `0bda` USB):**
  - PCIe Wi-Fi (`rtw89`, `rtw88`, `rtl8723be`, `rtl8821ae`, `rtl8188ee`, `rtl8192ee`, `rtlwifi`) with `linux-firmware-realtek` verification, ASPM/power-save `/etc/modprobe.d/` quirks, and AUR DKMS fallback (`rtw89-dkms-git`, `rtw88-dkms-git`).
  - USB Wi-Fi (`rtl8811cu`/`8821cu`, `8822bu`, `8812au`/`8814au`, `8188eu`/`ftv`/`gu`, `8192eu`, `0bda:1a2b` CD-ROM modeswitch via `usb_modeswitch`) and AUR DKMS switching.
  - Ethernet (`r8169` + `rtl_nic` firmware, optional `r8168-dkms` / `r8125-dkms` / `r8126-dkms` switch, USB `r8152`).
  - Bluetooth (`0bda` known PIDs + `e0:01:01` USB HCI catch-all) with `bluez`/`bluez-utils` and `btusb enable_autosuspend=0 reset=1`.
- **Broadcom (`14e4`):** `broadcom-wl-dkms` + `linux-headers` + conflicting `b43`/`bcma`/`ssb` blacklisting (`90-titan-broadcom-wl.conf`), plus `brcmfmac` (`linux-firmware-broadcom`) and `b43` (`b43-fwcutter`).
- **GPUs (`10de` NVIDIA, `1002` AMD, `8086` Intel, VM GPUs):**
  - Turing+ NVIDIA -> `nvidia-open-dkms`, `nvidia-utils`, `libva-nvidia-driver`, `nvidia-prime` (on hybrid iGPU+dGPU laptops), plus `90-titan-nvidia.conf` (`modeset=1 fbdev=1`) and `nvidia-suspend`/`hibernate`/`resume` services.
  - Maxwell/Pascal/Volta NVIDIA -> `nvidia-580xx-dkms` (AUR), Kepler -> `nvidia-470xx-dkms`.
  - AMD -> `mesa`, `vulkan-radeon`, `linux-firmware-amdgpu`/`radeon`; Intel -> `mesa`, `vulkan-intel`, `intel-media-driver`/`libva-intel-driver`, `linux-firmware-intel`.
- **Laptop Platform:** `thermald` + `power-profiles-daemon` on Intel laptops, `power-profiles-daemon` on AMD laptops, `sof-firmware` + `alsa-ucm-conf` on HDA/SOF audio controllers, and `fprintd` for USB fingerprint sensors.
- **Virtual Machines:** Detects QEMU/KVM, VMware, VirtualBox, and Hyper-V via DMI/CPUID/PCI signatures, installing matching guest tools (`qemu-guest-agent`/`spice-vdagent`, `open-vm-tools`, `virtualbox-guest-utils`, `hyperv`) and disabling unused guest services on bare metal and mismatched hypervisors.

## Build & Test

```bash
./subsystems/titan-drivers/build.sh
```
