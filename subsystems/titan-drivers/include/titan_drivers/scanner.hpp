#pragma once

#include "titan_drivers/types.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace titan::drivers {

/// Lightweight lookup of vendor and device labels from hwdata pci.ids / usb.ids.
struct HwIdLookup {
    std::unordered_map<std::string, std::string> pci_vendors;
    std::unordered_map<std::string, std::string> pci_devices;  // key: "vvvv:dddd"
    std::unordered_map<std::string, std::string> usb_vendors;
    std::unordered_map<std::string, std::string> usb_devices;  // key: "vvvv:dddd"
};

/// Scan PCI and USB buses under sysfs and resolve modalias candidates.
std::vector<HardwareDevice> scan_sysfs_devices(const ScanOptions& opts);

/// Load matching driver names from modules.alias for the specified kernel release.
std::vector<std::string> lookup_modules_for_modalias(
    const std::string& modalias,
    const std::vector<std::pair<std::string, std::string>>& alias_entries);

}  // namespace titan::drivers

