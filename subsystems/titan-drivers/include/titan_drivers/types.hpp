#pragma once

#include <optional>
#include <string>
#include <vector>

namespace titan::drivers {

enum class BusType {
    Pci,
    Usb,
    Platform,
};

enum class DeviceCategory {
    Wifi,
    Ethernet,
    Bluetooth,
    UsbModeswitch,
    Gpu,
    Audio,
    Biometric,
    Thermal,
    Virtualization,
    CardReader,
    Storage,
    Other,
};

enum class DriverStatus {
    Healthy,
    QuirkRecommended,
    FirmwareMissing,
    UnboundNeedsDriver,
    ModeswitchNeeded,
    DkmsActive,
};

/// Persistent modprobe quirk configuration rule.
struct ModprobeQuirk {
    std::string id;
    std::string filename;                  // e.g. "90-titan-realtek-rtw89.conf"
    std::string summary;
    std::vector<std::string> lines;        // exact lines written to /etc/modprobe.d/<filename>
    std::vector<std::string> reload_mods;  // modules to unload via modprobe -r before loading
    std::string load_after_unload;         // optional module to modprobe after unloading (e.g. "wl")
};

/// Enumerated hardware or platform entry discovered under sysfs/proc.
struct HardwareDevice {
    BusType bus = BusType::Pci;
    std::string sysfs_path;
    std::string slot_id;          // e.g. "0000:02:00.0", "1-3", or "platform:hypervisor"
    std::string vendor_id;        // lowercase 4-hex e.g. "10ec", "14e4", "10de", or "virt"/"plat"
    std::string device_id;        // lowercase 4-hex e.g. "b852", "1c94", or "kvm"/"laptop"
    std::string subsys_vendor;
    std::string subsys_device;
    std::string pci_class;        // lowercase 6-hex e.g. "028000"
    std::string usb_class;        // device class e.g. "e0" or "00"
    std::string usb_if_class;     // primary interface class:sub:proto e.g. "e0:01:01" or "08:06:50"
    std::string modalias;
    std::string vendor_name;
    std::string device_name;
    std::string active_driver;    // currently bound kernel driver or empty
    std::string net_interface;    // e.g. "wlan0", "enp3s0", or empty
    std::vector<std::string> kernel_candidates;  // from modules.alias
};

/// Evaluation result pairing a discovered device with packages, firmware, quirks, and units.
struct DeviceAssessment {
    HardwareDevice device;
    bool matched = false;
    bool is_realtek = false;
    std::string rule_id;
    std::string family_name;      // e.g. "Realtek rtw89 Wi-Fi 6/6E/7"
    std::string chipset_name;
    DeviceCategory category = DeviceCategory::Other;
    DriverStatus status = DriverStatus::Healthy;

    std::vector<std::string> repo_packages;
    std::vector<std::string> missing_repo_packages;
    std::string aur_dkms_package;
    bool aur_dkms_installed = false;
    bool aur_auto_queue = false;
    std::vector<std::string> dkms_blacklist_modules;

    std::vector<std::string> expected_firmware_dirs;
    bool firmware_present = true;

    std::optional<ModprobeQuirk> quirk;
    bool quirk_applied = false;

    std::vector<std::string> systemd_enable_units;
    std::vector<std::string> systemd_disable_units;

    std::string notes;
};

/// Context gathered across buses for cross-device rules (e.g. hybrid Optimus iGPU+dGPU).
struct HardwareContext {
    bool has_intel_igpu = false;
    bool has_amd_igpu = false;
    bool has_nvidia_gpu = false;
    bool is_laptop = false;
    std::string cpu_vendor;       // "intel", "amd", or empty
    std::string hypervisor;       // "kvm", "vmware", "vbox", "hyperv", or "baremetal"
};

/// Paths and options controlling sysfs and chroot/host evaluation.
struct ScanOptions {
    std::string sysfs_root = "/sys";
    std::string proc_root = "/proc";
    std::string root_prefix = "/";
    std::string kernel_release;
    std::string pci_ids_path = "/usr/share/hwdata/pci.ids";
    std::string usb_ids_path = "/usr/share/hwdata/usb.ids";
    bool include_all_vendors = false;
    bool realtek_only = false;
};

/// Options passed to apply/install actions.
struct ApplyOptions {
    bool dry_run = false;
    bool quirks_only = false;
    bool live_quirks = false;
    bool calamares_mode = false;
    bool with_aur = false;
    bool reload_modules = false;
    bool rebuild_initramfs = false;
    bool yes = false;
};

/// Summary returned by apply/install/switch operations.
struct ApplyReport {
    bool ok = true;
    int exit_code = 0;
    std::vector<std::string> actions;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::vector<std::string> queued_aur_packages;
    bool reboot_recommended = false;
};

std::string to_string(BusType b);
std::string to_string(DeviceCategory c);
std::string to_string(DriverStatus s);

}  // namespace titan::drivers
