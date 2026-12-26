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

void make_fake_unit(const fs::path& root, const std::string& unit, const std::string& wanted_by) {
    write_file(root / "usr/lib/systemd/system" / unit,
               "[Unit]\nDescription=Mock " + unit + "\n[Install]\nWantedBy=" + wanted_by + "\n");
}

void enable_fake_unit_symlink(const fs::path& root, const std::string& unit, const std::string& target) {
    fs::path wants = root / "etc/systemd/system" / (target + ".wants");
    fs::create_directories(wants);
    std::error_code ec;
    fs::create_symlink("/usr/lib/systemd/system/" + unit, wants / unit, ec);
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

void test_baremetal_realtek_broadcom_hybrid_gpu_laptop() {
    fs::path tmp = fs::temp_directory_path() / ("titan-drivers-test-" + std::to_string(getpid()));
    fs::remove_all(tmp);
    fs::path sysfs = tmp / "sys";
    fs::path proc = tmp / "proc";
    fs::path root = tmp / "root";

    const std::string kver = "7.3.9-test";
    write_file(root / "usr/lib/modules" / kver / "modules.alias",
               "alias pci:v000010ECd0000B852sv*sd*bc*sc*i* rtw89_8852be\n"
               "alias pci:v000010ECd00008125sv*sd*bc*sc*i* r8169\n"
               "alias usb:v0BDApC811d*dc*dsc*dp*icFFiscFFipFFin* rtw88_8821cu\n");

    for (const auto& fw : {"rtw89", "rtl_nic", "rtl_bt", "rtw88", "i915", "amdgpu"}) {
        write_file(root / "usr/lib/firmware" / fw / "placeholder.bin", "fw\n");
    }

    make_fake_pkg(root, "linux-firmware-realtek", "20261124-1");
    make_fake_pkg(root, "bluez", "5.80-1");
    make_fake_pkg(root, "bluez-utils", "5.80-1");
    make_fake_pkg(root, "usb_modeswitch", "2.6.3-1");
    make_fake_pkg(root, "mesa", "26.3.1-1");
    make_fake_pkg(root, "vulkan-intel", "26.3.1-1");
    make_fake_pkg(root, "intel-media-driver", "26.3.5-1");
    make_fake_pkg(root, "linux-firmware-intel", "20261124-1");
    make_fake_pkg(root, "vulkan-radeon", "26.3.1-1");
    make_fake_pkg(root, "linux-firmware-amdgpu", "20261124-1");
    make_fake_pkg(root, "broadcom-wl-dkms", "6.30-1");
    make_fake_pkg(root, "thermald", "2.5.13-1");
    make_fake_pkg(root, "power-profiles-daemon", "0.30-1");
    make_fake_pkg(root, "fprintd", "1.94.5-2");

    // Mock laptop DMI + Intel CPU + battery + unused Hyper-V daemon enabled
    write_file(sysfs / "class/dmi/id/sys_vendor", "LENOVO\n");
    write_file(sysfs / "class/dmi/id/product_name", "IdeaPad Pro\n");
    write_file(sysfs / "class/dmi/id/chassis_type", "10\n");
    write_file(sysfs / "class/power_supply/BAT0/type", "Battery\n");
    write_file(proc / "cpuinfo", "processor\t: 0\nvendor_id\t: GenuineIntel\nflags\t\t: fpu lm\n");

    make_fake_unit(root, "thermald.service", "multi-user.target");
    make_fake_unit(root, "hv_kvp_daemon.service", "multi-user.target");
    enable_fake_unit_symlink(root, "hv_kvp_daemon.service", "multi-user.target");

    // 1. Realtek RTL8852BE Wi-Fi 6
    make_fake_pci(sysfs, "0000:02:00.0", "10ec", "b852", "028000",
                  "pci:v000010ECd0000B852sv000017AAsd00003800bc02sc80i00",
                  "rtw89_8852be", "wlan0");

    // 2. Realtek RTL8125 2.5GbE
    make_fake_pci(sysfs, "0000:03:00.0", "10ec", "8125", "020000",
                  "pci:v000010ECd00008125sv000017AAsd00003800bc02sc00i00",
                  "r8169", "enp3s0");

    // 3. Unbound Realtek USB 8821CU
    make_fake_usb(sysfs, "1-3", "0bda", "c811", "00", "ff", "ff", "ff",
                  "usb:v0BDApC811d0200dc00dsc00dp00icFFiscFFipFFin00",
                  "", "802.11ac NIC");

    // 4. Realtek USB CD-ROM mode 0bda:1a2b
    make_fake_usb(sysfs, "1-4", "0bda", "1a2b", "00", "08", "06", "50",
                  "usb:v0BDAp1A2Bd0200dc00dsc00dp00ic08isc06ip50in00",
                  "usb-storage", "Realtek Driver CDROM");

    // 5. Realtek USB Bluetooth
    make_fake_usb(sysfs, "1-5", "0bda", "b999", "e0", "e0", "01", "01",
                  "usb:v0BDApB999d0200dcE0dsc01dp01icE0isc01ip01in00",
                  "btusb", "Bluetooth Radio");

    // 6. Broadcom BCM43142 (14e4:4365) requiring broadcom-wl-dkms & b43 blacklist
    make_fake_pci(sysfs, "0000:04:00.0", "14e4", "4365", "028000",
                  "pci:v000014E4d00004365sv00001028sd00000016bc02sc80i00",
                  "bcma-pci-bridge");

    // 7. Intel Iris Xe iGPU (8086:9a49)
    make_fake_pci(sysfs, "0000:00:02.0", "8086", "9a49", "030000",
                  "pci:v00008086d00009A49sv000017AAsd00003800bc03sc00i00",
                  "i915");

    // 8. Hybrid NVIDIA Turing+ dGPU (10de:1f91 GTX 1650 Mobile) on nouveau
    make_fake_pci(sysfs, "0000:01:00.0", "10de", "1f91", "030200",
                  "pci:v000010DEd00001F91sv000017AAsd00003800bc03sc02i00",
                  "nouveau");

    // 9. NVIDIA Pascal MX350 (10de:1c94) -> Maxwell/Pascal/Volta 580xx detection check
    make_fake_pci(sysfs, "0000:05:00.0", "10de", "1c94", "030200",
                  "pci:v000010DEd00001C94sv000017AAsd00003800bc03sc02i00",
                  "nouveau");

    // 10. USB Fingerprint Sensor (Goodix)
    make_fake_usb(sysfs, "1-6", "27c6", "550c", "ff", "ff", "00", "00",
                  "usb:v27C6p550Cd0100dcFFdsc00dp00icFFisc00ip00in00",
                  "", "Goodix Fingerprint Sensor");

    // 10b. Laptop SOF / Multimedia Audio (PCI class 040100)
    make_fake_pci(sysfs, "0000:00:1f.3", "8086", "a0c8", "040100",
                  "pci:v00008086d0000A0C8sv000017AAsd00003800bc04sc01i00",
                  "sof-audio-pci-intel-tgl");
    make_fake_pkg(root, "sof-firmware", "2026.02-1");
    make_fake_pkg(root, "alsa-ucm-conf", "1.2.16-1");
    make_fake_pkg(root, "pipewire", "1.4.0-1");
    make_fake_pkg(root, "wireplumber", "0.5.8-1");

    // 11. Unrelated Intel NVMe (omitted by default, included with --all)
    make_fake_pci(sysfs, "0000:00:0e.0", "8086", "a77f", "010802",
                  "pci:v00008086d0000A77Fsv000017AAsd00003800bc01sc08i02",
                  "nvme");

    ScanOptions opts;
    opts.sysfs_root = sysfs.string();
    opts.proc_root = proc.string();
    opts.root_prefix = root.string();
    opts.kernel_release = kver;
    opts.pci_ids_path = "";
    opts.usb_ids_path = "";

    auto devs = scan_sysfs_devices(opts);
    // 11 bus devices + 1 audio + 2 platform virtual entries = 14
    assert(devs.size() == 14);

    auto res = assess_devices(devs, opts);
    assert(res.size() == 13);  // NVMe omitted in default curated mode

    const auto* sof = find_by_slot(res, "0000:00:1f.3");
    assert(sof && sof->rule_id == "audio-platform-sof" && sof->status == DriverStatus::Healthy);

    const auto* bcm = find_by_slot(res, "0000:04:00.0");
    assert(bcm && bcm->rule_id == "broadcom-wl-sta");
    assert(bcm->quirk.has_value() && bcm->quirk->load_after_unload == "wl");

    const auto* igpu = find_by_slot(res, "0000:00:02.0");
    assert(igpu && igpu->rule_id == "gpu-intel-graphics" && igpu->status == DriverStatus::Healthy);

    const auto* nv_open = find_by_slot(res, "0000:01:00.0");
    assert(nv_open && nv_open->rule_id == "gpu-nvidia-open");
    assert(std::find(nv_open->repo_packages.begin(), nv_open->repo_packages.end(), "nvidia-prime") != nv_open->repo_packages.end());

    const auto* nv_580 = find_by_slot(res, "0000:05:00.0");
    assert(nv_580 && nv_580->rule_id == "gpu-nvidia-580xx");
    assert(nv_580->aur_dkms_package == "nvidia-580xx-dkms");
    assert(nv_580->aur_auto_queue);

    const auto* fp = find_by_slot(res, "1-6");
    assert(fp && fp->rule_id == "biometric-fingerprint" && fp->status == DriverStatus::Healthy);

    const auto* lap = find_by_slot(res, "platform:laptop");
    assert(lap && lap->rule_id == "platform-laptop-power");
    assert(lap->status == DriverStatus::QuirkRecommended);  // thermald.service not yet enabled

    const auto* hyp = find_by_slot(res, "platform:hypervisor");
    assert(hyp && hyp->rule_id == "platform-hypervisor" && hyp->device.device_id == "baremetal");
    assert(hyp->status == DriverStatus::QuirkRecommended);  // hv_kvp_daemon.service should be disabled!

    // Realtek-only filter excludes Broadcom, GPUs, Fingerprint, and Platform
    ScanOptions rtk_opts = opts;
    rtk_opts.realtek_only = true;
    auto rtk_res = assess_devices(devs, rtk_opts);
    assert(rtk_res.size() == 5);

    // Pre-mark official GPU/headers/dkms packages so Calamares test runs without invoking pacman
    for (const auto& p : {"linux-headers", "dkms", "nvidia-open-dkms", "nvidia-utils",
                          "libva-nvidia-driver", "nvidia-settings", "nvidia-prime"}) {
        make_fake_pkg(root, p, "1.0-1");
    }

    auto res2 = assess_devices(devs, opts);
    ApplyOptions cal_opts;
    cal_opts.calamares_mode = true;
    auto rep = apply_recommendations(res2, opts, cal_opts);
    assert(rep.ok);
    assert(fs::exists(root / "etc/modprobe.d/90-titan-realtek-rtw89.conf"));
    assert(fs::exists(root / "etc/modprobe.d/90-titan-realtek-bt.conf"));
    assert(fs::exists(root / "etc/modprobe.d/90-titan-broadcom-wl.conf"));
    assert(fs::exists(root / "etc/modprobe.d/90-titan-nvidia.conf"));
    assert(fs::exists(root / "etc/systemd/system/multi-user.target.wants/thermald.service"));
    assert(!fs::exists(root / "etc/systemd/system/multi-user.target.wants/hv_kvp_daemon.service"));

    std::string drivers_list = util::read_file_trimmed((root / "etc/archtitan-postinstall/drivers.list").string());
    assert(drivers_list.find("AUR=rtl8821cu-dkms-git") != std::string::npos);
    assert(drivers_list.find("AUR=nvidia-580xx-dkms") != std::string::npos);

    fs::remove_all(tmp);
}

void test_vm_guest_detection() {
    fs::path tmp = fs::temp_directory_path() / ("titan-drivers-vm-" + std::to_string(getpid()));
    fs::remove_all(tmp);
    fs::path sysfs = tmp / "sys";
    fs::path proc = tmp / "proc";
    fs::path root = tmp / "root";

    write_file(sysfs / "class/dmi/id/sys_vendor", "QEMU\n");
    write_file(sysfs / "class/dmi/id/product_name", "Standard PC (Q35 + ICH9, 2009)\n");
    write_file(proc / "cpuinfo", "processor\t: 0\nvendor_id\t: GenuineIntel\nflags\t\t: hypervisor\n");
    make_fake_pci(sysfs, "0000:00:02.0", "1af4", "1050", "030000",
                  "pci:v00001AF4d00001050sv00001AF4sd00001100bc03sc00i00",
                  "virtio-pci");
    make_fake_pkg(root, "qemu-guest-agent", "11.1.4-1");
    make_fake_pkg(root, "spice-vdagent", "0.23.0-1");
    make_fake_unit(root, "qemu-guest-agent.service", "multi-user.target");

    ScanOptions opts;
    opts.sysfs_root = sysfs.string();
    opts.proc_root = proc.string();
    opts.root_prefix = root.string();
    opts.pci_ids_path = "";
    opts.usb_ids_path = "";

    auto devs = scan_sysfs_devices(opts);
    auto res = assess_devices(devs, opts);
    assert(!find_by_slot(res, "platform:laptop"));
    const auto* hyp = find_by_slot(res, "platform:hypervisor");
    assert(hyp && hyp->device.device_id == "kvm");
    assert(hyp->status == DriverStatus::QuirkRecommended);  // qemu-guest-agent.service not yet enabled

    ApplyOptions cal_opts;
    cal_opts.calamares_mode = true;
    auto rep = apply_recommendations(res, opts, cal_opts);
    assert(rep.ok);
    assert(fs::exists(root / "etc/systemd/system/multi-user.target.wants/qemu-guest-agent.service"));

    fs::remove_all(tmp);
}

}  // namespace

int main() {
    test_baremetal_realtek_broadcom_hybrid_gpu_laptop();
    test_vm_guest_detection();
    std::cout << "All titan-drivers v2 tests (Realtek, Broadcom, GPU, Laptop, VM) passed.\n";
    return 0;
}
