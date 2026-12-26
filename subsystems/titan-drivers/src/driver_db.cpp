#include "titan_drivers/driver_db.hpp"
#include "titan_drivers/util.hpp"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace titan::drivers {

namespace {

std::vector<DriverRule> build_rules() {
    std::vector<DriverRule> rules;

    // ── Realtek PCIe Wi-Fi 6 / 6E / 7 (rtw89) ────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-rtw89-pcie",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8852", "a85a", "b852", "b85b", "4321", "b520", "c852", "b851", "8922", "892b"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtw89 Wi-Fi 6/6E/7",
        .fallback_chipset_name = "Realtek RTL885x/RTL8922 PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "rtw89-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtw89"},
        .quirk = ModprobeQuirk{
            .id = "rtw89-aspm",
            .filename = "90-titan-realtek-rtw89.conf",
            .summary = "Disable PCIe ASPM L1/L1SS and power-save mode to prevent dropouts on Realtek Wi-Fi 6/6E/7",
            .lines = {
                "options rtw89_pci disable_aspm_l1=y disable_aspm_l1ss=y",
                "options rtw89_core disable_ps_mode=y",
            },
            .reload_mods = {
                "rtw89_8922ae", "rtw89_8852ce", "rtw89_8852bte", "rtw89_8852be",
                "rtw89_8852ae", "rtw89_8851be", "rtw89_pci", "rtw89_core",
            },
        },
        .notes = "In-kernel rtw89 handles these cards natively when linux-firmware-realtek and ASPM quirks are present.",
    });

    // ── Realtek PCIe Wi-Fi 5 (rtw88) ─────────────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-rtw88-pcie",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"d723", "b821", "c821", "b822", "c822", "c82f", "8813"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtw88 PCIe Wi-Fi",
        .fallback_chipset_name = "Realtek RTL8723DE/8821CE/8822xE Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "rtw88-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtw88"},
        .quirk = ModprobeQuirk{
            .id = "rtw88-aspm",
            .filename = "90-titan-realtek-rtw88.conf",
            .summary = "Disable PCIe ASPM and deep low-power freezes on Realtek rtw88 PCIe Wi-Fi",
            .lines = {
                "options rtw88_pci disable_aspm=y",
                "options rtw88_core disable_lps_deep=y",
            },
            .reload_mods = {
                "rtw88_8822ce", "rtw88_8822be", "rtw88_8821ce", "rtw88_8723de",
                "rtw88_8814ae", "rtw88_pci", "rtw88_core",
            },
        },
        .notes = "Fixes common RTL8821CE/RTL8822CE disconnects under PCIe power management.",
    });

    // ── Legacy Realtek PCIe Wi-Fi (rtlwifi) ──────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-rtl8723be",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"b723"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtl8723be Wi-Fi",
        .fallback_chipset_name = "Realtek RTL8723BE PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = ModprobeQuirk{
            .id = "rtl8723be-ps",
            .filename = "90-titan-realtek-rtl8723be.conf",
            .summary = "Disable firmware/link power-save and ASPM on RTL8723BE",
            .lines = {"options rtl8723be fwlps=0 ips=0 aspm=0"},
            .reload_mods = {"rtl8723be"},
        },
        .notes = "Legacy rtlwifi card. If signal is weak on single-antenna laptops, test ant_sel=1 or ant_sel=2.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-rtl8821ae",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8821", "8812"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtl8821ae Wi-Fi",
        .fallback_chipset_name = "Realtek RTL8821AE/8812AE PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = ModprobeQuirk{
            .id = "rtl8821ae-ps",
            .filename = "90-titan-realtek-rtl8821ae.conf",
            .summary = "Disable power-save and ASPM drops on RTL8821AE/8812AE",
            .lines = {"options rtl8821ae fwlps=0 ips=0 aspm=0"},
            .reload_mods = {"rtl8821ae"},
        },
        .notes = "Stabilizes legacy Realtek AC PCIe cards against AP deauths.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-rtl8188ee",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8179"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtl8188ee Wi-Fi",
        .fallback_chipset_name = "Realtek RTL8188EE PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = ModprobeQuirk{
            .id = "rtl8188ee-ps",
            .filename = "90-titan-realtek-rtl8188ee.conf",
            .summary = "Disable link/firmware power-save and ASPM on RTL8188EE",
            .lines = {"options rtl8188ee fwlps=0 ips=0 aspm=0"},
            .reload_mods = {"rtl8188ee"},
        },
        .notes = "Prevents sleep lockups on older RTL8188EE laptops.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-rtl8192ee",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"818b"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek rtl8192ee Wi-Fi",
        .fallback_chipset_name = "Realtek RTL8192EE PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = ModprobeQuirk{
            .id = "rtl8192ee-ps",
            .filename = "90-titan-realtek-rtl8192ee.conf",
            .summary = "Disable link/firmware power-save and ASPM on RTL8192EE",
            .lines = {"options rtl8192ee fwlps=0 ips=0 aspm=0"},
            .reload_mods = {"rtl8192ee"},
        },
        .notes = "Legacy rtlwifi card with ASPM/power-save stability quirk.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-rtlwifi-legacy",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8723", "8176", "8177", "8178", "8191", "8171", "8172", "8173", "8174", "8192", "8193", "002b"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek Legacy Wireless (rtlwifi)",
        .fallback_chipset_name = "Realtek Legacy 802.11n PCIe Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = std::nullopt,
        .notes = "Uses in-kernel rtlwifi module and linux-firmware-realtek.",
    });

    // ── Realtek PCIe Ethernet (1G / 2.5G / 5G) ───────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-gbe-8168",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8168", "8161", "8167", "8169", "8136", "2600"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek Gigabit Ethernet (RTL8111/8168)",
        .fallback_chipset_name = "Realtek RTL8111/8168 PCIe Gigabit Ethernet",
        .category = DeviceCategory::Ethernet,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "r8168-dkms",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"r8169"},
        .expected_firmware_dirs = {"rtl_nic"},
        .quirk = std::nullopt,
        .notes = "Uses in-kernel r8169 by default. Switch to r8168-dkms if experiencing packet drops or link resets.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-25gbe-8125",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8125", "3000"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek 2.5GbE Ethernet (RTL8125)",
        .fallback_chipset_name = "Realtek RTL8125 / Killer E3000 2.5GbE Controller",
        .category = DeviceCategory::Ethernet,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "r8125-dkms",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"r8169"},
        .expected_firmware_dirs = {"rtl_nic"},
        .quirk = std::nullopt,
        .notes = "Uses in-kernel r8169 with rtl_nic firmware; r8125-dkms is available if 2.5GbE link negotiation stalls.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-5gbe-8126",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8126", "5000"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek 5GbE Ethernet (RTL8126)",
        .fallback_chipset_name = "Realtek RTL8126 / Killer E5000 5GbE Controller",
        .category = DeviceCategory::Ethernet,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "r8126-dkms",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"r8169"},
        .expected_firmware_dirs = {"rtl_nic"},
        .quirk = std::nullopt,
        .notes = "Newer 5GbE chipset; switches seamlessly to r8126-dkms when r8169 cannot bind.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-10gbe-8127",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"8127"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek 10GbE Ethernet (RTL8127)",
        .fallback_chipset_name = "Realtek RTL8127 10GbE Controller",
        .category = DeviceCategory::Ethernet,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtl_nic"},
        .quirk = std::nullopt,
        .notes = "Supported via in-kernel r8169 + linux-firmware-realtek.",
    });

    // ── Realtek PCIe Card Readers ────────────────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-rtsx-pcie",
        .bus = BusType::Pci,
        .vendor_id = "10ec",
        .device_ids = {"5209", "5227", "5228", "5229", "522a", "5249", "524a", "5250", "525a", "5260", "5261", "5264", "5286", "5287", "5289"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek PCIe Card Reader",
        .fallback_chipset_name = "Realtek RTS52xx/RTL8411 Card Reader",
        .category = DeviceCategory::CardReader,
        .repo_packages = {},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {},
        .quirk = std::nullopt,
        .notes = "Handled natively by in-kernel rtsx_pci / sdhci_pci.",
    });

    // ── Realtek USB Wi-Fi CD-ROM Driver Mode ─────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-cdrom-modeswitch",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"1a2b"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Wi-Fi (Driver CD-ROM Mode)",
        .fallback_chipset_name = "Realtek RTL8188GU/Combo Adapter (Un-switched CD-ROM Mode)",
        .category = DeviceCategory::UsbModeswitch,
        .repo_packages = {"usb_modeswitch", "linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = std::nullopt,
        .notes = "Adapter is presenting a virtual Windows driver CD-ROM. usb_modeswitch ejects it into Wi-Fi mode (0bda:b711).",
    });

    // ── Realtek USB Wi-Fi 6 (rtw89 USB) ──────────────────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-rtw89-usb",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"b851", "b852"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Wi-Fi 6 (rtw89 USB)",
        .fallback_chipset_name = "Realtek RTL8851BU/RTL8852BU USB Wireless",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtw89-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtw89"},
        .quirk = std::nullopt,
        .notes = "Uses in-kernel rtw89 USB or rtw89-dkms-git fallback on older kernels.",
    });

    // ── Realtek USB Wi-Fi AC (RTL8811CU / RTL8821CU) ─────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-8821cu",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"c811", "c820", "c82a", "b820", "b82b", "8811", "2006", "8731"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB AC Wi-Fi (8811CU/8821CU)",
        .fallback_chipset_name = "Realtek RTL8811CU/8821CU USB 802.11ac Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtl8821cu-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"rtw88_8821cu"},
        .expected_firmware_dirs = {"rtw88"},
        .quirk = std::nullopt,
        .notes = "Supported in-kernel by rtw88_8821cu; rtl8821cu-dkms-git provides vendor DKMS + monitor/AP fallback.",
    });

    // ── Realtek USB Wi-Fi AC (RTL8822BU / RTL88x2BU) ─────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-88x2bu",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"b812", "2102", "b82c", "b81a"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB AC Wi-Fi (8822BU/88x2BU)",
        .fallback_chipset_name = "Realtek RTL8822BU USB Dual-Band 802.11ac Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtl88x2bu-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"rtw88_8822bu"},
        .expected_firmware_dirs = {"rtw88"},
        .quirk = std::nullopt,
        .notes = "Supported in-kernel by rtw88_8822bu; rtl88x2bu-dkms-git available for fallback or AP/monitor features.",
    });

    // ── Realtek USB Wi-Fi AC (RTL8812AU / 8821AU / 8814AU) ───────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-88xxau",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"8812", "8813", "881a", "881b", "881c", "0811", "0820", "0821", "0823", "8822", "a811"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB AC Wi-Fi (8812AU/8821AU/8814AU)",
        .fallback_chipset_name = "Realtek RTL88xxAU USB High-Gain Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtl88xxau-aircrack-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"rtw88_8812au", "rtw88_8821au", "rtw88_8814au"},
        .expected_firmware_dirs = {"rtw88"},
        .quirk = std::nullopt,
        .notes = "In-kernel rtw88 handles normal Wi-Fi; rtl88xxau-aircrack-dkms-git unlocks full monitor/injection.",
    });

    // ── Realtek USB Wi-Fi N (RTL8188EU / RTL8192EU / Legacy) ─────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-8188eu",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"8179", "0179", "f179", "b711"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Wi-Fi (8188EU/FTV/GU)",
        .fallback_chipset_name = "Realtek RTL8188EU/8188FTV USB Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtl8188eu-dkms-git",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"rtl8xxxu"},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = std::nullopt,
        .notes = "Uses rtl8xxxu in-kernel; falls back to rtl8188eu-dkms-git if unbound.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-8192eu",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"818b", "818c"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Wi-Fi (8192EU)",
        .fallback_chipset_name = "Realtek RTL8192EU 802.11n USB Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek", "usb_modeswitch"},
        .aur_dkms_package = "rtl8192eu-dkms",
        .prefer_dkms_when_unbound = true,
        .dkms_blacklist_modules = {"rtl8xxxu"},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = std::nullopt,
        .notes = "In-kernel rtl8xxxu or rtl8192eu-dkms fallback.",
    });

    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-rtl8xxxu-other",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"8176", "8178", "b720", "1724", "0724", "8193", "8194", "8187", "8189"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Wireless (rtl8xxxu/legacy)",
        .fallback_chipset_name = "Realtek USB 802.11n Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtlwifi"},
        .quirk = std::nullopt,
        .notes = "Handled by in-kernel rtl8xxxu / rtl8192cu / rtl8192du / rtl8187 with linux-firmware-realtek.",
    });

    // ── Realtek USB Ethernet (RTL8152 / 8153 / 8156) ─────────────────────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-ethernet",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"8150", "8152", "8153", "8155", "8156", "5401", "8050", "8053"},
        .usb_if_class_prefix = "",
        .family_name = "Realtek USB Ethernet (r8152/r8153)",
        .fallback_chipset_name = "Realtek RTL8152/8153/8156 USB LAN Adapter",
        .category = DeviceCategory::Ethernet,
        .repo_packages = {"linux-firmware-realtek"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtl_nic"},
        .quirk = std::nullopt,
        .notes = "Handled natively by r8152 / r8153_ecm kernel module.",
    });

    // ── Realtek Bluetooth (known IDs + any 0bda USB BT HCI e0:01:01) ─────
    rules.push_back(DriverRule{
        .rule_id = "realtek-usb-bluetooth",
        .bus = BusType::Usb,
        .vendor_id = "0bda",
        .device_ids = {"b009", "b00a", "b00b", "b023", "b723", "b728", "b72a", "8723", "0821", "8821", "8771", "b85c", "c82f"},
        .usb_if_class_prefix = "e0:01:01",
        .family_name = "Realtek Bluetooth (btrtl/btusb)",
        .fallback_chipset_name = "Realtek USB/Combo Bluetooth Controller",
        .category = DeviceCategory::Bluetooth,
        .repo_packages = {"linux-firmware-realtek", "bluez", "bluez-utils"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"rtl_bt"},
        .quirk = ModprobeQuirk{
            .id = "rtk-bt-autosuspend",
            .filename = "90-titan-realtek-bt.conf",
            .summary = "Disable btusb autosuspend and force HCI reset to stop Realtek Bluetooth sleep failures",
            .lines = {"options btusb enable_autosuspend=0 reset=1"},
            .reload_mods = {"btusb"},
        },
        .notes = "Requires rtl_bt firmware from linux-firmware-realtek and btusb autosuspend=0.",
    });

    return rules;
}

bool contains_id(const std::vector<std::string>& ids, const std::string& id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

const DriverRule* match_rule(const HardwareDevice& dev, const std::vector<DriverRule>& rules) {
    // Pass 1: exact vendor + device ID match.
    for (const auto& r : rules) {
        if (r.bus == dev.bus && r.vendor_id == dev.vendor_id && contains_id(r.device_ids, dev.device_id)) {
            return &r;
        }
    }
    // Pass 2: vendor + USB interface class match (catches new Realtek Bluetooth PIDs automatically).
    for (const auto& r : rules) {
        if (r.bus == dev.bus && r.vendor_id == dev.vendor_id &&
            !r.usb_if_class_prefix.empty() &&
            dev.usb_if_class.rfind(r.usb_if_class_prefix, 0) == 0) {
            return &r;
        }
    }
    return nullptr;
}

bool is_quirk_file_active(const std::string& root_prefix, const ModprobeQuirk& q) {
    const std::string path = util::in_root(root_prefix, "/etc/modprobe.d/" + q.filename);
    const std::vector<std::string> present = util::read_lines(path);
    if (present.empty()) {
        return false;
    }
    for (const auto& req_line : q.lines) {
        if (std::find(present.begin(), present.end(), req_line) == present.end()) {
            return false;
        }
    }
    return true;
}

DeviceCategory guess_generic_category(const HardwareDevice& dev) {
    if (dev.bus == BusType::Pci) {
        if (dev.pci_class.rfind("0280", 0) == 0) return DeviceCategory::Wifi;
        if (dev.pci_class.rfind("0200", 0) == 0) return DeviceCategory::Ethernet;
        if (dev.pci_class.rfind("0403", 0) == 0 || dev.pci_class.rfind("0401", 0) == 0) {
            return DeviceCategory::Audio;
        }
        if (dev.pci_class.rfind("0108", 0) == 0) return DeviceCategory::Storage;
        if (dev.pci_class.rfind("ff", 0) == 0) return DeviceCategory::CardReader;
    } else {
        if (dev.usb_if_class.rfind("e0:01:01", 0) == 0) return DeviceCategory::Bluetooth;
        if (dev.usb_if_class.rfind("02:", 0) == 0) return DeviceCategory::Ethernet;
        if (dev.usb_if_class.rfind("01:", 0) == 0) return DeviceCategory::Audio;
        if (dev.usb_if_class.rfind("08:", 0) == 0) return DeviceCategory::Storage;
    }
    return DeviceCategory::Other;
}

bool is_dkms_driver_bound(const DeviceAssessment& a) {
    if (a.aur_dkms_installed) {
        return true;
    }
    // Common out-of-tree Realtek driver names when installed
    const std::string& drv = a.device.active_driver;
    return drv == "r8168" || drv == "r8125" || drv == "r8126" ||
           drv == "8821cu" || drv == "88x2bu" || drv == "88XXau" ||
           drv == "rtl88xxau" || drv == "8188eu" || drv == "8192eu";
}

bool is_ignorable_usb_hub(const HardwareDevice& dev) {
    return dev.bus == BusType::Usb && dev.usb_class == "09";
}

}  // namespace

const std::vector<DriverRule>& builtin_driver_rules() {
    static const std::vector<DriverRule> rules = build_rules();
    return rules;
}

bool is_pacman_package_installed(const std::string& root_prefix, const std::string& pkg_name) {
    if (pkg_name.empty()) {
        return true;
    }
    std::error_code ec;
    const std::string db_dir = util::in_root(root_prefix, "/var/lib/pacman/local");
    if (!fs::is_directory(db_dir, ec)) {
        return false;
    }
    const std::string prefix = pkg_name + "-";
    for (const auto& entry : fs::directory_iterator(db_dir, ec)) {
        if (!entry.is_directory(ec)) {
            continue;
        }
        std::string dirname = entry.path().filename().string();
        if (dirname.size() > prefix.size() && dirname.rfind(prefix, 0) == 0) {
            // Confirm next segment looks like a version (digit) to avoid matching foo-bar for foo.
            if (std::isdigit(static_cast<unsigned char>(dirname[prefix.size()]))) {
                fs::path desc = entry.path() / "desc";
                if (fs::exists(desc, ec) && fs::file_size(desc, ec) > 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

std::vector<DeviceAssessment> assess_devices(
    const std::vector<HardwareDevice>& devices,
    const ScanOptions& opts) {
    std::vector<DeviceAssessment> out;
    const auto& rules = builtin_driver_rules();

    for (const auto& dev : devices) {
        const DriverRule* rule = match_rule(dev, rules);
        const bool is_rtk = (dev.vendor_id == "10ec" || dev.vendor_id == "0bda");

        if (is_ignorable_usb_hub(dev) && !opts.include_all_vendors) {
            continue;
        }
        if (opts.realtek_only && !is_rtk) {
            continue;
        }
        if (!is_rtk && !rule && !opts.include_all_vendors) {
            continue;
        }

        DeviceAssessment a;
        a.device = dev;
        a.is_realtek = is_rtk;

        if (rule) {
            a.matched = true;
            a.rule_id = rule->rule_id;
            a.family_name = rule->family_name;
            a.chipset_name = dev.device_name.empty() ? rule->fallback_chipset_name : dev.device_name;
            a.category = rule->category;
            a.repo_packages = rule->repo_packages;
            a.aur_dkms_package = rule->aur_dkms_package;
            a.dkms_blacklist_modules = rule->dkms_blacklist_modules;
            a.expected_firmware_dirs = rule->expected_firmware_dirs;
            a.quirk = rule->quirk;
            a.notes = rule->notes;
        } else {
            a.matched = false;
            a.rule_id = is_rtk ? "realtek-generic" : "generic-hardware";
            a.family_name = is_rtk ? "Realtek Device" : "Hardware Device";
            a.chipset_name = dev.device_name.empty()
                                 ? (dev.vendor_id + ":" + dev.device_id)
                                 : dev.device_name;
            a.category = guess_generic_category(dev);
            if (is_rtk && (a.category == DeviceCategory::Wifi ||
                           a.category == DeviceCategory::Ethernet ||
                           a.category == DeviceCategory::Bluetooth)) {
                a.repo_packages = {"linux-firmware-realtek"};
            }
            a.notes = dev.active_driver.empty()
                          ? "No active kernel driver bound."
                          : ("Managed by active kernel driver '" + dev.active_driver + "'.");
        }

        // Check installed repo packages
        for (const auto& pkg : a.repo_packages) {
            if (!is_pacman_package_installed(opts.root_prefix, pkg)) {
                a.missing_repo_packages.push_back(pkg);
            }
        }

        // Check expected firmware directories under <root>/usr/lib/firmware
        for (const auto& fw_dir : a.expected_firmware_dirs) {
            std::error_code ec;
            fs::path p = util::in_root(opts.root_prefix, "/usr/lib/firmware/" + fw_dir);
            if (!fs::is_directory(p, ec) || fs::is_empty(p, ec)) {
                a.firmware_present = false;
                break;
            }
        }

        // Check whether AUR DKMS package is already installed
        if (!a.aur_dkms_package.empty()) {
            a.aur_dkms_installed = is_pacman_package_installed(opts.root_prefix, a.aur_dkms_package);
        }

        // Check whether recommended modprobe quirk is written
        if (a.quirk.has_value()) {
            a.quirk_applied = is_quirk_file_active(opts.root_prefix, *a.quirk);
        }

        // Determine assessment status and whether AUR DKMS should auto-queue
        if (a.category == DeviceCategory::UsbModeswitch) {
            a.status = DriverStatus::ModeswitchNeeded;
        } else if (dev.active_driver.empty()) {
            // Only flag unbound status for matched rules or functional hardware classes
            // (network 02*, display 03*, audio 04*, storage 0106/0108, USB 0c03).
            const bool functional_pci =
                (dev.bus == BusType::Pci) &&
                (dev.pci_class.rfind("02", 0) == 0 || dev.pci_class.rfind("03", 0) == 0 ||
                 dev.pci_class.rfind("04", 0) == 0 || dev.pci_class.rfind("0108", 0) == 0 ||
                 dev.pci_class.rfind("0106", 0) == 0 || dev.pci_class.rfind("0c03", 0) == 0);
            const bool is_usb = (dev.bus == BusType::Usb);
            if (rule || functional_pci || is_usb) {
                a.status = DriverStatus::UnboundNeedsDriver;
                if (rule && rule->prefer_dkms_when_unbound && !a.aur_dkms_package.empty() && !a.aur_dkms_installed) {
                    a.aur_auto_queue = true;
                    for (const auto& dep : {std::string("linux-headers"), std::string("dkms")}) {
                        if (std::find(a.repo_packages.begin(), a.repo_packages.end(), dep) == a.repo_packages.end()) {
                            a.repo_packages.push_back(dep);
                        }
                        if (!is_pacman_package_installed(opts.root_prefix, dep) &&
                            std::find(a.missing_repo_packages.begin(), a.missing_repo_packages.end(), dep) ==
                                a.missing_repo_packages.end()) {
                            a.missing_repo_packages.push_back(dep);
                        }
                    }
                }
            }
        } else if (!a.firmware_present || !a.missing_repo_packages.empty()) {
            a.status = DriverStatus::FirmwareMissing;
        } else if (is_dkms_driver_bound(a)) {
            a.status = DriverStatus::DkmsActive;
        } else if (a.quirk.has_value() && !a.quirk_applied) {
            a.status = DriverStatus::QuirkRecommended;
        } else {
            a.status = DriverStatus::Healthy;
        }

        out.push_back(std::move(a));
    }

    return out;
}

std::string format_scan_human(const std::vector<DeviceAssessment>& assessments) {
    std::ostringstream os;
    os << "ArchTitan Hardware & Driver Probe (" << assessments.size() << " device(s))\n";
    os << std::string(78, '=') << "\n";

    if (assessments.empty()) {
        os << "No matching devices found.\n";
        return os.str();
    }

    for (const auto& a : assessments) {
        os << "[" << to_string(a.device.bus) << " " << a.device.slot_id << "] "
           << a.device.vendor_id << ":" << a.device.device_id
           << " — " << a.chipset_name << "\n";
        os << "  Category : " << to_string(a.category)
           << " | Status: " << to_string(a.status) << "\n";
        os << "  Driver   : " << (a.device.active_driver.empty() ? "(none)" : a.device.active_driver);
        if (!a.device.net_interface.empty()) {
            os << " (iface: " << a.device.net_interface << ")";
        }
        os << "\n";
        if (!a.device.kernel_candidates.empty()) {
            os << "  In-Kernel: ";
            for (size_t i = 0; i < a.device.kernel_candidates.size(); ++i) {
                if (i > 0) os << ", ";
                os << a.device.kernel_candidates[i];
            }
            os << "\n";
        }
        if (!a.repo_packages.empty()) {
            os << "  Repo Pkgs: ";
            for (size_t i = 0; i < a.repo_packages.size(); ++i) {
                if (i > 0) os << ", ";
                os << a.repo_packages[i];
            }
            if (!a.missing_repo_packages.empty()) {
                os << " (missing " << a.missing_repo_packages.size() << ")";
            }
            os << "\n";
        }
        if (!a.aur_dkms_package.empty()) {
            os << "  DKMS Alt : " << a.aur_dkms_package
               << (a.aur_dkms_installed ? " [installed]" :
                   (a.aur_auto_queue ? " [AUTO-QUEUE]" : " [optional]"))
               << "\n";
        }
        if (a.quirk.has_value()) {
            os << "  Quirk    : " << a.quirk->filename
               << (a.quirk_applied ? " [active]" : " [pending]") << " — "
               << a.quirk->summary << "\n";
        }
        if (!a.notes.empty()) {
            os << "  Note     : " << a.notes << "\n";
        }
        os << "\n";
    }
    return os.str();
}

namespace {

void emit_json_str_array(std::ostringstream& os, const std::vector<std::string>& arr) {
    os << "[";
    for (size_t i = 0; i < arr.size(); ++i) {
        if (i > 0) os << ",";
        os << "\"" << util::json_escape(arr[i]) << "\"";
    }
    os << "]";
}

}  // namespace

std::string format_scan_json(const std::vector<DeviceAssessment>& assessments) {
    std::ostringstream os;
    size_t attention = 0;
    for (const auto& a : assessments) {
        if (a.status != DriverStatus::Healthy && a.status != DriverStatus::DkmsActive) {
            ++attention;
        }
    }

    os << "{\n";
    os << "  \"kernel\": \"" << util::json_escape(util::detect_kernel_release()) << "\",\n";
    os << "  \"device_count\": " << assessments.size() << ",\n";
    os << "  \"attention_count\": " << attention << ",\n";
    os << "  \"devices\": [\n";

    for (size_t i = 0; i < assessments.size(); ++i) {
        const auto& a = assessments[i];
        const auto& d = a.device;
        os << "    {\n";
        os << "      \"bus\": \"" << to_string(d.bus) << "\",\n";
        os << "      \"slot\": \"" << util::json_escape(d.slot_id) << "\",\n";
        os << "      \"vendor_id\": \"" << util::json_escape(d.vendor_id) << "\",\n";
        os << "      \"device_id\": \"" << util::json_escape(d.device_id) << "\",\n";
        os << "      \"vendor_name\": \"" << util::json_escape(d.vendor_name) << "\",\n";
        os << "      \"chipset_name\": \"" << util::json_escape(a.chipset_name) << "\",\n";
        os << "      \"family_name\": \"" << util::json_escape(a.family_name) << "\",\n";
        os << "      \"rule_id\": \"" << util::json_escape(a.rule_id) << "\",\n";
        os << "      \"category\": \"" << to_string(a.category) << "\",\n";
        os << "      \"status\": \"" << to_string(a.status) << "\",\n";
        os << "      \"is_realtek\": " << (a.is_realtek ? "true" : "false") << ",\n";
        os << "      \"active_driver\": \"" << util::json_escape(d.active_driver) << "\",\n";
        os << "      \"net_interface\": \"" << util::json_escape(d.net_interface) << "\",\n";
        os << "      \"modalias\": \"" << util::json_escape(d.modalias) << "\",\n";
        os << "      \"kernel_candidates\": ";
        emit_json_str_array(os, d.kernel_candidates);
        os << ",\n";
        os << "      \"repo_packages\": ";
        emit_json_str_array(os, a.repo_packages);
        os << ",\n";
        os << "      \"missing_repo_packages\": ";
        emit_json_str_array(os, a.missing_repo_packages);
        os << ",\n";
        os << "      \"firmware_present\": " << (a.firmware_present ? "true" : "false") << ",\n";
        os << "      \"aur_dkms_package\": \"" << util::json_escape(a.aur_dkms_package) << "\",\n";
        os << "      \"aur_dkms_installed\": " << (a.aur_dkms_installed ? "true" : "false") << ",\n";
        os << "      \"aur_auto_queue\": " << (a.aur_auto_queue ? "true" : "false") << ",\n";
        os << "      \"dkms_blacklist_modules\": ";
        emit_json_str_array(os, a.dkms_blacklist_modules);
        os << ",\n";
        os << "      \"has_quirk\": " << (a.quirk.has_value() ? "true" : "false") << ",\n";
        os << "      \"quirk_id\": \"" << (a.quirk.has_value() ? util::json_escape(a.quirk->id) : "") << "\",\n";
        os << "      \"quirk_file\": \"" << (a.quirk.has_value() ? util::json_escape(a.quirk->filename) : "") << "\",\n";
        os << "      \"quirk_summary\": \"" << (a.quirk.has_value() ? util::json_escape(a.quirk->summary) : "") << "\",\n";
        os << "      \"quirk_applied\": " << (a.quirk_applied ? "true" : "false") << ",\n";
        os << "      \"notes\": \"" << util::json_escape(a.notes) << "\"\n";
        os << "    }" << (i + 1 < assessments.size() ? "," : "") << "\n";
    }
    os << "  ]\n";
    os << "}\n";
    return os.str();
}

}  // namespace titan::drivers
