#include "titan_drivers/applier.hpp"
#include "titan_drivers/driver_db.hpp"
#include "titan_drivers/scanner.hpp"
#include "titan_drivers/util.hpp"

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;
using namespace titan::drivers;

namespace {

void write_file(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream ofs(p, std::ios::trunc);
    assert(ofs.is_open());
    ofs << content;
}

void make_fake_pkg(const fs::path& root, const std::string& pkg, const std::string& ver) {
    write_file(root / "var/lib/pacman/local" / (pkg + "-" + ver) / "desc", "%NAME%\n" + pkg + "\n");
}

void make_fake_pci(
    const fs::path& sysfs,
    const std::string& slot,
    const std::string& vendor,
    const std::string& device,
    const std::string& cls,
    const std::string& modalias,
    const std::string& driver_name,
    const std::string& net_if = "") {
    fs::path dev = sysfs / "bus/pci/devices" / slot;
    fs::create_directories(dev);
    write_file(dev / "vendor", "0x" + vendor + "\n");
    write_file(dev / "device", "0x" + device + "\n");
    write_file(dev / "subsystem_vendor", "0x17aa\n");
    write_file(dev / "subsystem_device", "0x3800\n");
    write_file(dev / "class", "0x" + cls + "\n");
    write_file(dev / "modalias", modalias + "\n");

    if (!driver_name.empty()) {
        fs::path drv_target = sysfs / "bus/pci/drivers" / driver_name;
        fs::create_directories(drv_target);
        fs::create_symlink(drv_target, dev / "driver");
    }
    if (!net_if.empty()) {
        fs::create_directories(dev / "net" / net_if);
    }
}

void make_fake_usb(
    const fs::path& sysfs,
    const std::string& slot,
    const std::string& vid,
    const std::string& pid,
    const std::string& dev_cls,
    const std::string& ic,
    const std::string& isc,
    const std::string& ip,
    const std::string& if_modalias,
    const std::string& driver_name,
    const std::string& product_name) {
    fs::path dev = sysfs / "bus/usb/devices" / slot;
    fs::create_directories(dev);
    write_file(dev / "idVendor", vid + "\n");
    write_file(dev / "idProduct", pid + "\n");
    write_file(dev / "bDeviceClass", dev_cls + "\n");
    write_file(dev / "product", product_name + "\n");

    fs::path iface = dev / (slot + ":1.0");
    fs::create_directories(iface);
    write_file(iface / "bInterfaceClass", ic + "\n");
    write_file(iface / "bInterfaceSubClass", isc + "\n");
    write_file(iface / "bInterfaceProtocol", ip + "\n");
    write_file(iface / "modalias", if_modalias + "\n");

    if (!driver_name.empty()) {
        fs::path drv_target = sysfs / "bus/usb/drivers" / driver_name;
        fs::create_directories(drv_target);
        fs::create_symlink(drv_target, iface / "driver");
    }
}

const DeviceAssessment* find_by_slot(const std::vector<DeviceAssessment>& list, const std::string& slot) {
    for (const auto& item : list) {
        if (item.device.slot_id == slot) {
            return &item;
        }
    }
    return nullptr;
}

}  // namespace

int main() {
    fs::path tmp = fs::temp_directory_path() / ("titan-drivers-test-" + std::to_string(getpid()));
    fs::remove_all(tmp);
    fs::path sysfs = tmp / "sys";
    fs::path root = tmp / "root";

    // Kernel alias file + firmware dirs + partial installed packages
    const std::string kver = "7.3.9-test";
    write_file(root / "usr/lib/modules" / kver / "modules.alias",
               "alias pci:v000010ECd0000B852sv*sd*bc*sc*i* rtw89_8852be\n"
               "alias pci:v000010ECd00008125sv*sd*bc*sc*i* r8169\n"
               "alias usb:v0BDApC811d*dc*dsc*dp*icFFiscFFipFFin* rtw88_8821cu\n");

    for (const auto& fw : {"rtw89", "rtl_nic", "rtl_bt", "rtw88"}) {
        write_file(root / "usr/lib/firmware" / fw / "placeholder.bin", "fw\n");
    }

    make_fake_pkg(root, "linux-firmware-realtek", "20261124-1");
    make_fake_pkg(root, "bluez", "5.80-1");
    make_fake_pkg(root, "bluez-utils", "5.80-1");
    make_fake_pkg(root, "usb_modeswitch", "2.6.3-1");
    // Omit linux-headers and dkms intentionally so test asserts auto-adding them for unbound 8821cu!

    // 1. Realtek RTL8852BE Wi-Fi 6 bound to rtw89_8852be without quirk
    make_fake_pci(sysfs, "0000:02:00.0", "10ec", "b852", "028000",
                  "pci:v000010ECd0000B852sv000017AAsd00003800bc02sc80i00",
                  "rtw89_8852be", "wlan0");

    // 2. Realtek RTL8125 2.5GbE bound to r8169
    make_fake_pci(sysfs, "0000:03:00.0", "10ec", "8125", "020000",
                  "pci:v000010ECd00008125sv000017AAsd00003800bc02sc00i00",
                  "r8169", "enp3s0");

    // 3. Unbound Realtek USB Wi-Fi 8821CU (must trigger UnboundNeedsDriver + AUTO-QUEUE rtl8821cu-dkms-git)
    make_fake_usb(sysfs, "1-3", "0bda", "c811", "00", "ff", "ff", "ff",
                  "usb:v0BDApC811d0200dc00dsc00dp00icFFiscFFipFFin00",
                  "", "802.11ac NIC");

    // 4. Realtek USB Wi-Fi stuck in CDROM mode (0bda:1a2b)
    make_fake_usb(sysfs, "1-4", "0bda", "1a2b", "00", "08", "06", "50",
                  "usb:v0BDAp1A2Bd0200dc00dsc00dp00ic08isc06ip50in00",
                  "usb-storage", "Realtek Driver CDROM");

    // 5. Realtek Bluetooth via class fallback (unknown PID 0bda:b999 with interface e0:01:01)
    make_fake_usb(sysfs, "1-5", "0bda", "b999", "e0", "e0", "01", "01",
                  "usb:v0BDApB999d0200dcE0dsc01dp01icE0isc01ip01in00",
                  "btusb", "Bluetooth Radio");

    // 6. Intel NVMe non-Realtek device (filtered out by default, included with --all)
    make_fake_pci(sysfs, "0000:00:0e.0", "8086", "a77f", "010802",
                  "pci:v00008086d0000A77Fsv000017AAsd00003800bc01sc08i02",
                  "nvme");

    ScanOptions opts;
    opts.sysfs_root = sysfs.string();
    opts.root_prefix = root.string();
    opts.kernel_release = kver;
    opts.pci_ids_path = "";
    opts.usb_ids_path = "";

    auto devs = scan_sysfs_devices(opts);
    assert(devs.size() == 6);

    auto res = assess_devices(devs, opts);
    assert(res.size() == 5);  // non-Realtek Intel NVMe omitted by default

    const auto* rtw89 = find_by_slot(res, "0000:02:00.0");
    assert(rtw89 && rtw89->rule_id == "realtek-rtw89-pcie");
    assert(rtw89->status == DriverStatus::QuirkRecommended);
    assert(rtw89->device.net_interface == "wlan0");
    assert(!rtw89->device.kernel_candidates.empty() && rtw89->device.kernel_candidates[0] == "rtw89_8852be");

    const auto* r8125 = find_by_slot(res, "0000:03:00.0");
    assert(r8125 && r8125->rule_id == "realtek-25gbe-8125");
    assert(r8125->status == DriverStatus::Healthy);
    assert(r8125->aur_dkms_package == "r8125-dkms");
    assert(!r8125->aur_auto_queue);

    const auto* usb8821 = find_by_slot(res, "1-3");
    assert(usb8821 && usb8821->rule_id == "realtek-usb-8821cu");
    assert(usb8821->status == DriverStatus::UnboundNeedsDriver);
    assert(usb8821->aur_auto_queue);
    assert(usb8821->aur_dkms_package == "rtl8821cu-dkms-git");

    const auto* cdrom = find_by_slot(res, "1-4");
    assert(cdrom && cdrom->status == DriverStatus::ModeswitchNeeded);

    const auto* bt = find_by_slot(res, "1-5");
    assert(bt && bt->rule_id == "realtek-usb-bluetooth");
    assert(bt->status == DriverStatus::QuirkRecommended);

    // JSON output check
    std::string json = format_scan_json(res);
    assert(json.find("\"device_count\": 5") != std::string::npos);
    assert(json.find("\"rtw89-aspm\"") != std::string::npos);

    // Simulate Calamares writes into root without running pacman by pre-marking headers/dkms
    make_fake_pkg(root, "linux-headers", "7.3.9-1");
    make_fake_pkg(root, "dkms", "3.4.5-1");
    auto res2 = assess_devices(devs, opts);
    ApplyOptions cal_opts;
    cal_opts.calamares_mode = true;
    auto rep = apply_recommendations(res2, opts, cal_opts);
    assert(rep.ok);
    assert(fs::exists(root / "etc/modprobe.d/90-titan-realtek-rtw89.conf"));
    assert(fs::exists(root / "etc/modprobe.d/90-titan-realtek-bt.conf"));
    assert(fs::exists(root / "etc/archtitan-postinstall/drivers.list"));

    std::string drivers_list = util::read_file_trimmed((root / "etc/archtitan-postinstall/drivers.list").string());
    assert(drivers_list.find("AUR=rtl8821cu-dkms-git") != std::string::npos);

    // Re-assess now verifies quirk_applied == true
    auto res3 = assess_devices(devs, opts);
    const auto* rtw89_after = find_by_slot(res3, "0000:02:00.0");
    assert(rtw89_after && rtw89_after->quirk_applied);
    assert(rtw89_after->status == DriverStatus::Healthy);

    // Switch dry-run test
    ApplyOptions sw_opts;
    sw_opts.dry_run = true;
    auto sw_rep = switch_device_driver(res3, "0000:03:00.0", "dkms", opts, sw_opts);
    assert(sw_rep.ok);
    assert(!sw_rep.actions.empty());

    // Include-all test
    opts.include_all_vendors = true;
    auto all_res = assess_devices(devs, opts);
    assert(all_res.size() == 6);

    fs::remove_all(tmp);
    std::cout << "All titan-drivers tests passed.\n";
    return 0;
}

