#pragma once

#include "titan_drivers/types.hpp"

#include <string>
#include <vector>

namespace titan::drivers {

/// Apply recommended repo packages, modprobe quirks, and optional AUR DKMS queuing/installation.
ApplyReport apply_recommendations(
    const std::vector<DeviceAssessment>& assessments,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts);

/// Switch a specific device (matched by slot_id, "vendor:device", or rule_id) to "dkms" or "kernel".
ApplyReport switch_device_driver(
    const std::vector<DeviceAssessment>& assessments,
    const std::string& selector,
    const std::string& target_mode,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts);

/// Enable or disable a specific modprobe quirk rule explicitly.
ApplyReport set_quirk_enabled(
    const std::vector<DeviceAssessment>& assessments,
    const std::string& rule_or_quirk_id,
    bool enabled,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts);

}  // namespace titan::drivers

