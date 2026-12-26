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

bool detect_has_battery(const fs::path& sysfs_root) {
    std::error_code ec;
    fs::path ps_dir = sysfs_root / "class" / "power_supply";
    if (!fs::is_directory(ps_dir, ec)) {
        return false;
    }
    for (const auto& entry : fs::directory_iterator(ps_dir, ec)) {
        std::string name = entry.path().filename().string();
        if (name.rfind("BAT", 0) == 0) {
            return true;
        }
        if (util::read_file_trimmed((entry.path() / "type").string()) == "Battery") {
            return true;
        }
    }
    return false;
}

bool is_laptop_chassis(const std::string& chassis_str) {
    // SMBIOS chassis types: 8 Portable, 9 Laptop, 10 Notebook, 11 Hand Held,
    // 14 Sub Notebook, 30 Tablet, 31 Convertible, 32 Detachable.
    static const std::set<std::string> laptop_types = {"8", "9", "10", "11", "14", "30", "31", "32"};
    return laptop_types.count(util::trim(chassis_str)) > 0;
}

void detect_cpu_info(const fs::path& proc_root, std::string& cpu_vendor_out, bool& hypervisor_flag_out) {
    cpu_vendor_out.clear();
    hypervisor_flag_out = false;
    for (const auto& line : util::read_lines((proc_root / "cpuinfo").string())) {
        std::string low = util::to_lower(line);
        if (cpu_vendor_out.empty() && low.rfind("vendor_id", 0) == 0) {
            if (low.find("genuineintel") != std::string::npos) {
                cpu_vendor_out = "intel";
            } else if (low.find("authenticamd") != std::string::npos) {
                cpu_vendor_out = "amd";
            }
        }
        if (!hypervisor_flag_out && low.rfind("flags", 0) == 0) {
            // Word-bounded match for "hypervisor" flag
            std::istringstream ss(low);
            std::string tok;
            while (ss >> tok) {
                if (tok == "hypervisor") {
                    hypervisor_flag_out = true;
                    break;
                }
            }
        }
    }
}

std::string detect_hypervisor_type(
    const fs::path& sysfs_root,
    const std::vector<HardwareDevice>& bus_devices,
    bool cpu_hypervisor_flag) {
    fs::path dmi_dir = sysfs_root / "class" / "dmi" / "id";
    std::string combined = util::to_lower(
        util::read_file_trimmed((dmi_dir / "sys_vendor").string()) + " " +
        util::read_file_trimmed((dmi_dir / "product_name").string()) + " " +
        util::read_file_trimmed((dmi_dir / "bios_vendor").string()) + " " +
        util::read_file_trimmed((dmi_dir / "board_vendor").string()));

    if (combined.find("qemu") != std::string::npos ||
        combined.find("kvm") != std::string::npos ||
        combined.find("bochs") != std::string::npos) {
        return "kvm";
    }
    if (combined.find("vmware") != std::string::npos) {
        return "vmware";
    }
    if (combined.find("virtualbox") != std::string::npos ||
        combined.find("innotek") != std::string::npos) {
        return "vbox";
    }
    if (combined.find("microsoft corporation") != std::string::npos &&
        combined.find("virtual machine") != std::string::npos) {
        return "hyperv";
    }

    // Check hypervisor PCI device signatures (helps inside mock/stripped VMs).
    for (const auto& d : bus_devices) {
        if (d.bus != BusType::Pci) continue;
        if (d.vendor_id == "1af4" || d.vendor_id == "1b36" || d.vendor_id == "1234") {
            return "kvm";
        }
        if (d.vendor_id == "15ad") {
            return "vmware";
        }
        if (d.vendor_id == "80ee") {
            return "vbox";
        }
        if (d.vendor_id == "1414" && d.device_id == "5353") {
            return "hyperv";
        }
    }

    if (cpu_hypervisor_flag) {
        return "kvm";
    }
    return "baremetal";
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
            if (auto it = lookup.usb_devices.find(key); it != lookup.usb_devices.end()) {
                dev.device_name = it->second;
            }
        }
        dev.kernel_candidates = lookup_modules_for_modalias(dev.modalias, alias_entries);
    }

    // Add platform virtual entries for hypervisor and laptop thermal/power policies.
    std::string cpu_vendor;
    bool cpu_hv_flag = false;
    detect_cpu_info(opts.proc_root, cpu_vendor, cpu_hv_flag);
    const std::string hv = detect_hypervisor_type(opts.sysfs_root, devices, cpu_hv_flag);

    const fs::path dmi_dir = fs::path(opts.sysfs_root) / "class" / "dmi" / "id";
    const std::string sys_vendor = util::read_file_trimmed((dmi_dir / "sys_vendor").string());
    const std::string prod_name = util::read_file_trimmed((dmi_dir / "product_name").string());
    const std::string chassis_type = util::read_file_trimmed((dmi_dir / "chassis_type").string());
    const bool is_laptop = detect_has_battery(opts.sysfs_root) || is_laptop_chassis(chassis_type);

    if (hv == "baremetal" && (is_laptop || !cpu_vendor.empty())) {
        if (is_laptop) {
            HardwareDevice plat;
            plat.bus = BusType::Platform;
            plat.sysfs_path = (fs::path(opts.sysfs_root) / "class" / "dmi" / "id").string();
            plat.slot_id = "platform:laptop";
            plat.vendor_id = "plat";
            plat.device_id = (cpu_vendor == "intel") ? "laptop-intel" :
                             (cpu_vendor == "amd" ? "laptop-amd" : "laptop");
            plat.vendor_name = sys_vendor.empty() ? "ArchTitan Platform" : sys_vendor;
            plat.device_name = prod_name.empty() ? "Laptop Power & Thermal Platform" : (prod_name + " (Laptop Platform)");
            plat.modalias = cpu_vendor;
            plat.active_driver = (cpu_vendor == "intel") ? "intel_pstate/thermal" : "acpi-cpufreq/amd_pstate";
            devices.push_back(std::move(plat));
        }
    }

    if (!hv.empty()) {
        HardwareDevice virt;
        virt.bus = BusType::Platform;
        virt.sysfs_path = (fs::path(opts.sysfs_root) / "class" / "dmi" / "id").string();
        virt.slot_id = "platform:hypervisor";
        virt.vendor_id = "virt";
        virt.device_id = hv;
        virt.vendor_name = sys_vendor.empty() ? "Hypervisor Probe" : sys_vendor;
        if (hv == "baremetal") {
            virt.device_name = "Bare-Metal Host (VM Guest Daemons Unused)";
        } else {
            virt.device_name = "Virtual Machine Guest (" + hv + ")";
        }
        virt.active_driver = hv;
        devices.push_back(std::move(virt));
    }

    return devices;
}

}  // namespace titan::drivers
