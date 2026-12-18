#include "titan_drivers/scanner.hpp"
#include "titan_drivers/util.hpp"

#include <algorithm>
#include <filesystem>
#include <fnmatch.h>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace titan::drivers {

namespace {

using AliasList = std::vector<std::pair<std::string, std::string>>;

/// Load modules.alias entries, selecting the best matching path inside root_prefix.
AliasList load_modules_alias(const ScanOptions& opts) {
    AliasList entries;
    std::string kver = util::detect_kernel_release(opts.kernel_release);

    std::vector<std::string> candidates;
    if (!kver.empty()) {
        candidates.push_back(util::in_root(opts.root_prefix, "/usr/lib/modules/" + kver + "/modules.alias"));
        candidates.push_back(util::in_root(opts.root_prefix, "/lib/modules/" + kver + "/modules.alias"));
    }

    // Fallback: inspect first kernel module directory present in root_prefix
    if (candidates.empty() || !fs::exists(candidates.front())) {
        std::error_code ec;
        std::string mod_root = util::in_root(opts.root_prefix, "/usr/lib/modules");
        if (fs::is_directory(mod_root, ec)) {
            for (const auto& entry : fs::directory_iterator(mod_root, ec)) {
                fs::path p = entry.path() / "modules.alias";
                if (fs::exists(p, ec)) {
                    candidates.push_back(p.string());
                }
            }
        }
    }

    std::string alias_path;
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::is_regular_file(c, ec)) {
            alias_path = c;
            break;
        }
    }
    if (alias_path.empty()) {
        return entries;
    }

    std::ifstream ifs(alias_path);
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.rfind("alias ", 0) != 0) {
            continue;
        }
        // Only keep pci: and usb: aliases so matching stays very fast.
        size_t p1 = 6;
        size_t space = line.find(' ', p1);
        if (space == std::string::npos) {
            continue;
        }
        std::string pattern = line.substr(p1, space - p1);
        if (pattern.rfind("pci:", 0) != 0 && pattern.rfind("usb:", 0) != 0) {
            continue;
        }
        std::string mod = util::trim(line.substr(space + 1));
        if (!mod.empty()) {
            entries.emplace_back(std::move(pattern), std::move(mod));
        }
    }
    return entries;
}

/// Stream pci.ids or usb.ids collecting vendor and device names only for needed_vendors.
void parse_ids_file(
    const std::string& path,
    const std::set<std::string>& needed_vendors,
    std::unordered_map<std::string, std::string>& vendors_out,
    std::unordered_map<std::string, std::string>& devices_out) {
    if (path.empty() || needed_vendors.empty()) {
        return;
    }
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        return;
    }
    std::string current_vendor;
    bool keep_vendor = false;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (line[0] != '\t') {
            // Top-level class lines start with 'C ' in hwdata; stop or skip.
            if (line.size() >= 6 && std::isxdigit(static_cast<unsigned char>(line[0]))) {
                std::string vid = util::to_lower(line.substr(0, 4));
                keep_vendor = needed_vendors.count(vid) > 0;
                if (keep_vendor) {
                    current_vendor = vid;
                    vendors_out[vid] = util::trim(line.substr(4));
                } else {
                    current_vendor.clear();
                }
            } else {
                keep_vendor = false;
                current_vendor.clear();
            }
        } else if (keep_vendor && line.size() >= 7 && line[1] != '\t' &&
                   std::isxdigit(static_cast<unsigned char>(line[1]))) {
            std::string did = util::to_lower(line.substr(1, 4));
            std::string name = util::trim(line.substr(5));
            devices_out[current_vendor + ":" + did] = name;
        }
    }
}

std::string find_net_iface_under(const fs::path& base_dir) {
    std::error_code ec;
    fs::path net_dir = base_dir / "net";
    if (!fs::is_directory(net_dir, ec)) {
        return "";
    }
    for (const auto& entry : fs::directory_iterator(net_dir, ec)) {
        return entry.path().filename().string();
    }
    return "";
}

HardwareDevice read_pci_device(const fs::path& dev_path) {
    HardwareDevice dev;
    dev.bus = BusType::Pci;
    dev.sysfs_path = dev_path.string();
    dev.slot_id = dev_path.filename().string();
    dev.vendor_id = util::normalize_hex4(util::read_file_trimmed((dev_path / "vendor").string()));
    dev.device_id = util::normalize_hex4(util::read_file_trimmed((dev_path / "device").string()));
    dev.subsys_vendor = util::normalize_hex4(util::read_file_trimmed((dev_path / "subsystem_vendor").string()));
    dev.subsys_device = util::normalize_hex4(util::read_file_trimmed((dev_path / "subsystem_device").string()));
    dev.pci_class = util::normalize_hex_class(util::read_file_trimmed((dev_path / "class").string()), 6);
    dev.modalias = util::read_file_trimmed((dev_path / "modalias").string());
    dev.active_driver = util::read_symlink_basename((dev_path / "driver").string());
    dev.net_interface = find_net_iface_under(dev_path);
    return dev;
}

HardwareDevice read_usb_device(const fs::path& dev_path) {
    HardwareDevice dev;
    dev.bus = BusType::Usb;
    dev.sysfs_path = dev_path.string();
    dev.slot_id = dev_path.filename().string();
    dev.vendor_id = util::normalize_hex4(util::read_file_trimmed((dev_path / "idVendor").string()));
    dev.device_id = util::normalize_hex4(util::read_file_trimmed((dev_path / "idProduct").string()));
    dev.usb_class = util::normalize_hex_class(util::read_file_trimmed((dev_path / "bDeviceClass").string()), 2);

    std::string mfg = util::read_file_trimmed((dev_path / "manufacturer").string());
    std::string prod = util::read_file_trimmed((dev_path / "product").string());
    if (!mfg.empty()) {
        dev.vendor_name = mfg;
    }
    if (!prod.empty()) {
        dev.device_name = prod;
    }

    // For USB devices in Linux sysfs, real function drivers bind to "<slot>:<cfg>.<if>" child interfaces.
    std::error_code ec;
    std::vector<fs::path> if_dirs;
    const std::string if_prefix = dev.slot_id + ":";
    for (const auto& entry : fs::directory_iterator(dev_path, ec)) {
        std::string name = entry.path().filename().string();
        if (name.rfind(if_prefix, 0) == 0 && fs::is_directory(entry.path(), ec)) {
            if_dirs.push_back(entry.path());
        }
    }
    std::sort(if_dirs.begin(), if_dirs.end());

    for (const auto& if_dir : if_dirs) {
        std::string ic = util::normalize_hex_class(util::read_file_trimmed((if_dir / "bInterfaceClass").string()), 2);
        std::string isc = util::normalize_hex_class(util::read_file_trimmed((if_dir / "bInterfaceSubClass").string()), 2);
        std::string ip = util::normalize_hex_class(util::read_file_trimmed((if_dir / "bInterfaceProtocol").string()), 2);
        std::string if_sig = ic + ":" + isc + ":" + ip;
        if (dev.usb_if_class.empty()) {
            dev.usb_if_class = if_sig;
        }

        if (dev.modalias.empty()) {
            dev.modalias = util::read_file_trimmed((if_dir / "modalias").string());
        }
        std::string drv = util::read_symlink_basename((if_dir / "driver").string());
        if (!drv.empty() && dev.active_driver.empty()) {
            dev.active_driver = drv;
        } else if (!drv.empty() && dev.active_driver == "usb-storage") {
            dev.active_driver = drv;
        }
        if (dev.net_interface.empty()) {
            dev.net_interface = find_net_iface_under(if_dir);
        }
    }

    if (dev.modalias.empty()) {
        dev.modalias = util::read_file_trimmed((dev_path / "modalias").string());
    }
    return dev;
}

}  // namespace

std::vector<std::string> lookup_modules_for_modalias(
    const std::string& modalias,
    const AliasList& alias_entries) {
    std::vector<std::string> matched;
    if (modalias.empty()) {
        return matched;
    }
    for (const auto& [pattern, mod] : alias_entries) {
        if (fnmatch(pattern.c_str(), modalias.c_str(), 0) == 0) {
            if (std::find(matched.begin(), matched.end(), mod) == matched.end()) {
                matched.push_back(mod);
            }
        }
    }
    return matched;
}

std::vector<HardwareDevice> scan_sysfs_devices(const ScanOptions& opts) {
    std::vector<HardwareDevice> devices;
    std::set<std::string> pci_vendors_needed;
    std::set<std::string> usb_vendors_needed;

    std::error_code ec;
    const fs::path pci_dir = fs::path(opts.sysfs_root) / "bus" / "pci" / "devices";
    if (fs::is_directory(pci_dir, ec)) {
        std::vector<fs::path> pci_entries;
        for (const auto& entry : fs::directory_iterator(pci_dir, ec)) {
            pci_entries.push_back(entry.path());
        }
        std::sort(pci_entries.begin(), pci_entries.end());
        for (const auto& p : pci_entries) {
            HardwareDevice dev = read_pci_device(p);
            if (!dev.vendor_id.empty() && !dev.device_id.empty()) {
                pci_vendors_needed.insert(dev.vendor_id);
                devices.push_back(std::move(dev));
            }
        }
    }

    const fs::path usb_dir = fs::path(opts.sysfs_root) / "bus" / "usb" / "devices";
    if (fs::is_directory(usb_dir, ec)) {
        std::vector<fs::path> usb_entries;
        for (const auto& entry : fs::directory_iterator(usb_dir, ec)) {
            std::string name = entry.path().filename().string();
            // Skip child interface entries (1-3:1.0) and root hubs (usb1, usb2).
            if (name.find(':') != std::string::npos || name.rfind("usb", 0) == 0) {
                continue;
            }
            usb_entries.push_back(entry.path());
        }
        std::sort(usb_entries.begin(), usb_entries.end());
        for (const auto& p : usb_entries) {
            HardwareDevice dev = read_usb_device(p);
            if (!dev.vendor_id.empty() && !dev.device_id.empty()) {
                usb_vendors_needed.insert(dev.vendor_id);
                devices.push_back(std::move(dev));
            }
        }
    }

    HwIdLookup lookup;
    parse_ids_file(opts.pci_ids_path, pci_vendors_needed, lookup.pci_vendors, lookup.pci_devices);
    parse_ids_file(opts.usb_ids_path, usb_vendors_needed, lookup.usb_vendors, lookup.usb_devices);

    AliasList alias_entries = load_modules_alias(opts);

    for (auto& dev : devices) {
        std::string key = dev.vendor_id + ":" + dev.device_id;
        if (dev.bus == BusType::Pci) {
            if (auto it = lookup.pci_vendors.find(dev.vendor_id); it != lookup.pci_vendors.end()) {
                dev.vendor_name = it->second;
            }
            if (auto it = lookup.pci_devices.find(key); it != lookup.pci_devices.end()) {
                dev.device_name = it->second;
            }
        } else {
            if (auto it = lookup.usb_vendors.find(dev.vendor_id); it != lookup.usb_vendors.end()) {
                dev.vendor_name = it->second;
            }
            // Prefer usb.ids label if available, otherwise keep sysfs USB product string.
            if (auto it = lookup.usb_devices.find(key); it != lookup.usb_devices.end()) {
                dev.device_name = it->second;
            }
        }
        dev.kernel_candidates = lookup_modules_for_modalias(dev.modalias, alias_entries);
    }

    return devices;
}

}  // namespace titan::drivers

