#pragma once

#include "titan_drivers/types.hpp"

#include <string>
#include <vector>

namespace titan::drivers {

/// Curated hardware rule entry matching specific Realtek/related devices.
struct DriverRule {
    std::string rule_id;
    BusType bus = BusType::Pci;
    std::string vendor_id;
    std::vector<std::string> device_ids;    // empty means match by interface class prefix
    std::string usb_if_class_prefix;        // e.g. "e0:01:01" for USB Bluetooth HCI
    std::string family_name;
    std::string fallback_chipset_name;
    DeviceCategory category = DeviceCategory::Other;
    std::vector<std::string> repo_packages;
    std::string aur_dkms_package;
    bool prefer_dkms_when_unbound = true;
    std::vector<std::string> dkms_blacklist_modules;
    std::vector<std::string> expected_firmware_dirs;
    std::optional<ModprobeQuirk> quirk;
    std::string notes;
};

/// Return the full built-in table of curated Realtek & companion driver rules.
const std::vector<DriverRule>& builtin_driver_rules();

/// Evaluate all discovered hardware devices against the driver rule matrix and local system state.
std::vector<DeviceAssessment> assess_devices(
    const std::vector<HardwareDevice>& devices,
    const ScanOptions& opts);

/// Check whether a pacman package appears installed under root_prefix/var/lib/pacman/local.
bool is_pacman_package_installed(const std::string& root_prefix, const std::string& pkg_name);

/// Render human-readable terminal table and JSON scan output.
std::string format_scan_human(const std::vector<DeviceAssessment>& assessments);
std::string format_scan_json(const std::vector<DeviceAssessment>& assessments);

}  // namespace titan::drivers

