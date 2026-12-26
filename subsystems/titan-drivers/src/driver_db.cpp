#include "titan_drivers/driver_db.hpp"
#include "titan_drivers/util.hpp"

#include <algorithm>
#include <cctype>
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
            .load_after_unload = "",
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
            .load_after_unload = "",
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
            .load_after_unload = "",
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
            .load_after_unload = "",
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
            .load_after_unload = "",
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
            .load_after_unload = "",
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

    // ── Realtek PCIe Ethernet (1G / 2.5G / 5G / 10G) ─────────────────────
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

    // ── Broadcom Wi-Fi (STA proprietary wl, FullMAC brcmfmac, Legacy b43) ─
    rules.push_back(DriverRule{
        .rule_id = "broadcom-wl-sta",
        .bus = BusType::Pci,
        .vendor_id = "14e4",
        .device_ids = {
            "0576", "4311", "4312", "4313", "4315", "4328", "4329", "432a",
            "432b", "432c", "432d", "4331", "4353", "4357", "4358", "4359",
            "4360", "4365", "43a0", "43b1", "4727", "a8d8",
        },
        .usb_if_class_prefix = "",
        .family_name = "Broadcom Wireless STA (broadcom-wl-dkms)",
        .fallback_chipset_name = "Broadcom BCM43xx 802.11 Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"broadcom-wl-dkms", "linux-headers", "dkms"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {},
        .quirk = ModprobeQuirk{
            .id = "broadcom-wl-blacklist",
            .filename = "90-titan-broadcom-wl.conf",
            .summary = "Blacklist conflicting b43/bcma/ssb/brcmsmac modules so Broadcom STA (wl) binds cleanly",
            .lines = {
                "blacklist b43",
                "blacklist b43legacy",
                "blacklist bcma",
                "blacklist brcmsmac",
                "blacklist ssb",
            },
            .reload_mods = {"b43", "b43legacy", "brcmsmac", "bcma", "ssb"},
            .load_after_unload = "wl",
        },
        .notes = "Requires broadcom-wl-dkms (from [extra]) and conflicting open-source Broadcom modules blacklisted.",
    });

    rules.push_back(DriverRule{
        .rule_id = "broadcom-brcmfmac",
        .bus = BusType::Pci,
        .vendor_id = "14e4",
        .device_ids = {
            "43a3", "43ba", "43bb", "43bc", "43c3", "43c4", "43c5", "43d3",
            "43d9", "43dc", "43ec", "43e9", "43ef", "4354", "4355", "440d",
            "4415", "4417", "4425", "4433", "4464", "4488", "449d", "aa31",
            "aa52",
        },
        .usb_if_class_prefix = "",
        .family_name = "Broadcom FullMAC Wireless (brcmfmac)",
        .fallback_chipset_name = "Broadcom BCM4350/43602/437x Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-broadcom"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {"brcm"},
        .quirk = std::nullopt,
        .notes = "Handled natively by in-kernel brcmfmac with linux-firmware-broadcom.",
    });

    rules.push_back(DriverRule{
        .rule_id = "broadcom-b43",
        .bus = BusType::Pci,
        .vendor_id = "14e4",
        .device_ids = {
            "4301", "4306", "4307", "4318", "4319", "4320", "4321", "4322",
            "4324", "4325", "4350", "4351", "a8d6",
        },
        .usb_if_class_prefix = "",
        .family_name = "Broadcom Legacy Wireless (b43)",
        .fallback_chipset_name = "Broadcom Legacy BCM43xx Wireless Adapter",
        .category = DeviceCategory::Wifi,
        .repo_packages = {"linux-firmware-broadcom", "b43-fwcutter"},
        .aur_dkms_package = "",
        .prefer_dkms_when_unbound = false,
        .dkms_blacklist_modules = {},
        .expected_firmware_dirs = {},
        .quirk = std::nullopt,
        .notes = "Legacy b43 adapter. Use b43-fwcutter if microcode firmware extraction is needed.",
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
            .load_after_unload = "",
        },
        .notes = "Requires rtl_bt firmware from linux-firmware-realtek and btusb autosuspend=0.",
    });

    return rules;
}

bool contains_id(const std::vector<std::string>& ids, const std::string& id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

void add_unique(std::vector<std::string>& dst, const std::string& val) {
    if (!val.empty() && std::find(dst.begin(), dst.end(), val) == dst.end()) {
        dst.push_back(val);
    }
}

unsigned long parse_hex_id(const std::string& hex4) {
    if (hex4.empty()) return 0;
    return std::strtoul(hex4.c_str(), nullptr, 16);
}

const DriverRule* match_rule(const HardwareDevice& dev, const std::vector<DriverRule>& rules) {
    for (const auto& r : rules) {
        if (r.bus == dev.bus && r.vendor_id == dev.vendor_id && contains_id(r.device_ids, dev.device_id)) {
            return &r;
        }
    }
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

bool is_systemd_unit_present(const std::string& root_prefix, const std::string& unit) {
    std::error_code ec;
    return fs::exists(util::in_root(root_prefix, "/usr/lib/systemd/system/" + unit), ec) ||
           fs::exists(util::in_root(root_prefix, "/etc/systemd/system/" + unit), ec);
}

bool is_systemd_unit_enabled(const std::string& root_prefix, const std::string& unit) {
    std::error_code ec;
    const fs::path sys_dir = util::in_root(root_prefix, "/etc/systemd/system");
    if (!fs::is_directory(sys_dir, ec)) {
        return false;
    }
    for (const auto& entry : fs::directory_iterator(sys_dir, ec)) {
        if (!entry.is_directory(ec)) continue;
        const std::string name = entry.path().filename().string();
        if (name.size() > 6 && name.rfind(".wants") == name.size() - 6) {
            if (fs::exists(entry.path() / unit, ec)) {
                return true;
            }
        }
    }
    return false;
}

DeviceCategory guess_generic_category(const HardwareDevice& dev) {
    if (dev.bus == BusType::Platform) {
        return (dev.vendor_id == "virt") ? DeviceCategory::Virtualization : DeviceCategory::Thermal;
    }
    if (dev.bus == BusType::Pci) {
        if (dev.pci_class.rfind("0280", 0) == 0) return DeviceCategory::Wifi;
        if (dev.pci_class.rfind("0200", 0) == 0) return DeviceCategory::Ethernet;
        if (dev.pci_class.rfind("03", 0) == 0)   return DeviceCategory::Gpu;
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
    const std::string& drv = a.device.active_driver;
    return drv == "r8168" || drv == "r8125" || drv == "r8126" ||
           drv == "8821cu" || drv == "88x2bu" || drv == "88XXau" ||
           drv == "rtl88xxau" || drv == "8188eu" || drv == "8192eu" ||
           drv == "wl";
}

bool is_ignorable_usb_hub(const HardwareDevice& dev) {
    return dev.bus == BusType::Usb && dev.usb_class == "09";
}

enum class NvidiaGen { TuringPlus, MaxwellPascalVolta, KeplerLegacy };

NvidiaGen classify_nvidia_gen(const HardwareDevice& dev) {
    const std::string upper = dev.device_name;
    auto has_tok = [&](const std::string& tok) {
        return upper.find(tok) != std::string::npos;
    };
    if (has_tok("TU1") || has_tok("GA1") || has_tok("AD1") || has_tok("GB1") || has_tok("GB2") || has_tok("GH1") ||
        has_tok("RTX ") || has_tok("GTX 16") || has_tok("MX450") || has_tok("MX550")) {
        return NvidiaGen::TuringPlus;
    }
    if (has_tok("GM1") || has_tok("GM2") || has_tok("GP1") || has_tok("GV1") ||
        has_tok("GTX 9") || has_tok("GTX 10") || has_tok("MX1") || has_tok("MX2") || has_tok("MX3")) {
        return NvidiaGen::MaxwellPascalVolta;
    }
    if (has_tok("GK1") || has_tok("GK2") || has_tok("GT 6") || has_tok("GTX 6") || has_tok("GTX 7")) {
        return NvidiaGen::KeplerLegacy;
    }
    const unsigned long did = parse_hex_id(dev.device_id);
    if (did >= 0x1e00) return NvidiaGen::TuringPlus;
    if (did >= 0x1340) return NvidiaGen::MaxwellPascalVolta;
    return NvidiaGen::KeplerLegacy;
}

bool is_fingerprint_usb(const HardwareDevice& dev) {
    if (dev.bus != BusType::Usb) return false;
    std::string low = util::to_lower(dev.device_name);
    if (low.find("fingerprint") != std::string::npos ||
        low.find("biometric") != std::string::npos ||
        low.find("touchstrip") != std::string::npos ||
        low.find("match-on-chip") != std::string::npos) {
        return true;
    }
    if (dev.vendor_id == "27c6" || dev.vendor_id == "138a" ||
        dev.vendor_id == "1c7a" || dev.vendor_id == "2808") {
        return true;
    }
    if (dev.vendor_id == "06cb") {
        static const std::set<std::string> syn_fp = {"009a", "00a2", "00b7", "00bd", "00cb", "00df", "00fc"};
        return syn_fp.count(dev.device_id) > 0;
    }
    if (dev.vendor_id == "04f3") {
        const unsigned long pid = parse_hex_id(dev.device_id);
        return pid >= 0x0c00 && pid <= 0x0cff;
    }
    return false;
}

HardwareContext build_hardware_context(const std::vector<HardwareDevice>& devices) {
    HardwareContext ctx;
    for (const auto& d : devices) {
        if (d.bus == BusType::Pci && d.pci_class.rfind("03", 0) == 0) {
            if (d.vendor_id == "8086") ctx.has_intel_igpu = true;
            else if (d.vendor_id == "1002") ctx.has_amd_igpu = true;
            else if (d.vendor_id == "10de") ctx.has_nvidia_gpu = true;
        } else if (d.bus == BusType::Platform) {
            if (d.slot_id == "platform:laptop") {
                ctx.is_laptop = true;
                ctx.cpu_vendor = d.modalias;
            } else if (d.slot_id == "platform:hypervisor") {
                ctx.hypervisor = d.device_id;
            }
        }
    }
    return ctx;
}

bool assess_dynamic_special_rule(
    const HardwareDevice& dev,
    const HardwareContext& ctx,
    const ScanOptions& opts,
    DeviceAssessment& a) {
    const std::string hdr_pkg = util::kernel_headers_package(util::detect_kernel_release(opts.kernel_release));

    // 1. GPUs (NVIDIA, AMD, Intel, VM display adapters)
    if (dev.bus == BusType::Pci && dev.pci_class.rfind("03", 0) == 0) {
        a.category = DeviceCategory::Gpu;
        a.chipset_name = dev.device_name.empty() ? (dev.vendor_id + ":" + dev.device_id) : dev.device_name;
        const bool is_hybrid = (ctx.has_intel_igpu || ctx.has_amd_igpu);

        if (dev.vendor_id == "10de") {
            a.matched = true;
            const NvidiaGen gen = classify_nvidia_gen(dev);
            const bool nv_580 = is_pacman_package_installed(opts.root_prefix, "nvidia-580xx-dkms");
            const bool nv_470 = is_pacman_package_installed(opts.root_prefix, "nvidia-470xx-dkms");
            const bool nv_open = is_pacman_package_installed(opts.root_prefix, "nvidia-open") ||
                                 is_pacman_package_installed(opts.root_prefix, "nvidia-open-dkms");
            const bool has_nv_utils =
                is_pacman_package_installed(opts.root_prefix, "nvidia-utils") ||
                is_pacman_package_installed(opts.root_prefix, "nvidia-580xx-utils") ||
                is_pacman_package_installed(opts.root_prefix, "nvidia-470xx-utils");

            if (gen == NvidiaGen::TuringPlus) {
                a.rule_id = "gpu-nvidia-open";
                a.family_name = "NVIDIA Turing+ GPU (nvidia-open-dkms)";
                a.repo_packages = {"nvidia-open-dkms", "nvidia-utils", "libva-nvidia-driver", "nvidia-settings", hdr_pkg, "dkms"};
                if (is_hybrid) a.repo_packages.push_back("nvidia-prime");
                a.dkms_blacklist_modules = {"nouveau"};
                a.expected_firmware_dirs = {"nvidia"};
                a.notes = "Uses official Arch nvidia-open-dkms + Wayland DRM KMS parameters.";
                if (!nv_open) {
                    a.missing_repo_packages = a.repo_packages;
                } else if (!has_nv_utils) {
                    a.missing_repo_packages.push_back("nvidia-utils");
                }
            } else if (gen == NvidiaGen::MaxwellPascalVolta) {
                a.rule_id = "gpu-nvidia-580xx";
                a.family_name = "NVIDIA Maxwell/Pascal/Volta GPU (nvidia-580xx-dkms)";
                a.repo_packages = {hdr_pkg, "dkms"};
                if (is_hybrid) a.repo_packages.push_back("nvidia-prime");
                a.aur_dkms_package = "nvidia-580xx-dkms";
                a.aur_dkms_installed = nv_580;
                a.dkms_blacklist_modules = {"nouveau"};
                a.notes = "Maxwell/Pascal/Volta chips use AUR nvidia-580xx-dkms + nvidia-580xx-utils on Arch Linux.";
            } else {
                a.rule_id = "gpu-nvidia-470xx";
                a.family_name = "NVIDIA Kepler Legacy GPU (nvidia-470xx-dkms)";
                a.repo_packages = {hdr_pkg, "dkms"};
                a.aur_dkms_package = "nvidia-470xx-dkms";
                a.aur_dkms_installed = nv_470;
                a.dkms_blacklist_modules = {"nouveau"};
                a.notes = "Legacy Kepler GPU; optional nvidia-470xx-dkms AUR driver or open nouveau.";
            }

            a.quirk = ModprobeQuirk{
                .id = "nvidia-wayland-kms",
                .filename = "90-titan-nvidia.conf",
                .summary = "Enable DRM KMS, fbdev, and VRAM suspend preservation for Wayland/Hyprland",
                .lines = {
                    "options nvidia_drm modeset=1 fbdev=1",
                    "options nvidia NVreg_PreserveVideoMemoryAllocations=1",
                },
                .reload_mods = {},
                .load_after_unload = "",
            };
            if (nv_open || nv_580 || nv_470 || has_nv_utils || dev.active_driver == "nvidia") {
                a.systemd_enable_units = {"nvidia-suspend.service", "nvidia-hibernate.service", "nvidia-resume.service"};
            }
            return true;
        }

        if (dev.vendor_id == "1002") {
            a.matched = true;
            a.rule_id = "gpu-amd-radeon";
            a.family_name = "AMD Radeon Graphics (amdgpu/Mesa)";
            a.repo_packages = {"mesa", "vulkan-radeon", "linux-firmware-amdgpu"};
            if (dev.active_driver == "radeon" ||
                std::find(dev.kernel_candidates.begin(), dev.kernel_candidates.end(), "radeon") != dev.kernel_candidates.end()) {
                add_unique(a.repo_packages, "linux-firmware-radeon");
            }
            a.expected_firmware_dirs = {"amdgpu"};
            a.notes = "Uses open-source amdgpu/Mesa stack with RADV Vulkan and Gallium VA-API.";
            return true;
        }

        if (dev.vendor_id == "8086") {
            a.matched = true;
            a.rule_id = "gpu-intel-graphics";
            a.family_name = "Intel Graphics (i915/xe + Mesa)";
            const unsigned long did = parse_hex_id(dev.device_id);
            const std::string va_pkg = (did >= 0x1600) ? "intel-media-driver" : "libva-intel-driver";
            a.repo_packages = {"mesa", "vulkan-intel", va_pkg, "linux-firmware-intel"};
            a.expected_firmware_dirs = {"i915"};
            a.notes = "Uses open-source Intel Vulkan + VA-API hardware video decode.";
            return true;
        }

        if (dev.vendor_id == "1234" || dev.vendor_id == "1af4" || dev.vendor_id == "15ad" ||
            dev.vendor_id == "80ee" || dev.vendor_id == "1414") {
            a.matched = true;
            a.rule_id = "gpu-vm-virtual";
            a.family_name = "Virtual Machine Display Adapter";
            a.notes = "Virtual GPU managed by guest DRM driver.";
            return true;
        }
    }

    // 2. PCI HD Audio / Laptop SOF Multimedia Audio
    if (dev.bus == BusType::Pci &&
        (dev.pci_class.rfind("0403", 0) == 0 || dev.pci_class.rfind("0401", 0) == 0) &&
        (dev.vendor_id == "8086" || dev.vendor_id == "1022" || dev.vendor_id == "1002" || dev.vendor_id == "10ec")) {
        a.matched = true;
        a.is_realtek = (dev.vendor_id == "10ec");
        a.rule_id = "audio-platform-sof";
        a.family_name = "Audio Controller (SOF & ALSA UCM)";
        a.chipset_name = dev.device_name.empty() ? "High Definition / SOF Audio Controller" : dev.device_name;
        a.category = DeviceCategory::Audio;
        a.repo_packages = {"sof-firmware", "alsa-ucm-conf", "pipewire", "wireplumber"};
        a.notes = "Ensures SOF DSP firmware and PipeWire/ALSA UCM routing for laptop speakers and mic arrays.";
        return true;
    }

    // 3. USB Biometric Fingerprint Scanners
    if (is_fingerprint_usb(dev)) {
        a.matched = true;
        a.rule_id = "biometric-fingerprint";
        a.family_name = "USB Fingerprint Scanner (fprintd)";
        a.chipset_name = dev.device_name.empty() ? ("Fingerprint Reader " + dev.vendor_id + ":" + dev.device_id)
                                                 : dev.device_name;
        a.category = DeviceCategory::Biometric;
        a.repo_packages = {"fprintd"};
        a.notes = "Provides PAM and D-Bus fingerprint enrollment via fprintd / libfprint.";
        return true;
    }

    // 4. Platform Rules (Laptop thermal/power & VM Hypervisor guest tools)
    if (dev.bus == BusType::Platform && dev.slot_id == "platform:laptop") {
        a.matched = true;
        a.rule_id = "platform-laptop-power";
        a.family_name = "Laptop Power & Thermal Management";
        a.chipset_name = dev.device_name;
        a.category = DeviceCategory::Thermal;
        if (dev.device_id == "laptop-intel") {
            a.repo_packages = {"thermald", "power-profiles-daemon"};
            a.systemd_enable_units = {"thermald.service", "power-profiles-daemon.service"};
            a.notes = "Enables Intel thermald dynamic TDP control alongside power-profiles-daemon.";
        } else {
            a.repo_packages = {"power-profiles-daemon"};
            a.systemd_enable_units = {"power-profiles-daemon.service"};
            a.notes = "Enables power-profiles-daemon battery and performance tuning.";
        }
        return true;
    }

    if (dev.bus == BusType::Platform && dev.slot_id == "platform:hypervisor") {
        a.matched = true;
        a.rule_id = "platform-hypervisor";
        a.family_name = "Hypervisor Guest Integration";
        a.chipset_name = dev.device_name;
        a.category = DeviceCategory::Virtualization;

        static const std::vector<std::string> all_vm_units = {
            "qemu-guest-agent.service",
            "vmtoolsd.service",
            "vboxservice.service",
            "hv_fcopy_daemon.service",
            "hv_kvp_daemon.service",
            "hv_vss_daemon.service",
        };
        auto set_vm = [&](const std::vector<std::string>& pkgs,
                          const std::vector<std::string>& en,
                          const std::string& note) {
            a.repo_packages = pkgs;
            a.systemd_enable_units = en;
            for (const auto& u : all_vm_units) {
                if (std::find(en.begin(), en.end(), u) == en.end()) {
                    a.systemd_disable_units.push_back(u);
                }
            }
            a.notes = note;
        };

        if (dev.device_id == "kvm") {
            set_vm({"qemu-guest-agent", "spice-vdagent"}, {"qemu-guest-agent.service"},
                   "Enables QEMU/KVM guest agent and disables unused VMware/VBox/Hyper-V units.");
        } else if (dev.device_id == "vmware") {
            set_vm({"open-vm-tools"}, {"vmtoolsd.service"},
                   "Enables open-vm-tools (vmtoolsd) and disables other VM daemons.");
        } else if (dev.device_id == "vbox") {
            set_vm({"virtualbox-guest-utils"}, {"vboxservice.service"},
                   "Enables VirtualBox Guest Additions and disables other VM daemons.");
        } else if (dev.device_id == "hyperv") {
            set_vm({"hyperv"}, {"hv_fcopy_daemon.service", "hv_kvp_daemon.service", "hv_vss_daemon.service"},
                   "Enables Hyper-V integration daemons and disables other VM daemons.");
        } else {
            set_vm({}, {}, "Bare-metal host detected; ensures unused VM guest services remain disabled.");
        }
        return true;
    }

    return false;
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
    const HardwareContext ctx = build_hardware_context(devices);

    const std::string hdr_pkg = util::kernel_headers_package(util::detect_kernel_release(opts.kernel_release));
    for (const auto& dev : devices) {
        const DriverRule* rule = match_rule(dev, rules);
        const bool is_rtk = (dev.vendor_id == "10ec" || dev.vendor_id == "0bda");

        if (is_ignorable_usb_hub(dev) && !opts.include_all_vendors) {
            continue;
        }
        if (opts.realtek_only && !is_rtk) {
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
            for (const auto& rp : rule->repo_packages) {
                a.repo_packages.push_back(rp == "linux-headers" ? hdr_pkg : rp);
            }
            a.aur_dkms_package = rule->aur_dkms_package;
            a.dkms_blacklist_modules = rule->dkms_blacklist_modules;
            a.expected_firmware_dirs = rule->expected_firmware_dirs;
            a.quirk = rule->quirk;
            a.notes = rule->notes;
        } else if (assess_dynamic_special_rule(dev, ctx, opts, a)) {
            // Dynamic rule populated `a` cleanly.
        } else {
            if (!is_rtk && !opts.include_all_vendors) {
                continue;
            }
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

        // Check installed repo packages (skip override if dynamic GPU check already filled missing_repo_packages)
        if (a.missing_repo_packages.empty()) {
            const bool skip_nvidia_repo_check =
                (a.rule_id == "gpu-nvidia-open" &&
                 (is_pacman_package_installed(opts.root_prefix, "nvidia-open") ||
                  is_pacman_package_installed(opts.root_prefix, "nvidia-open-dkms")));
            if (!skip_nvidia_repo_check) {
                for (const auto& pkg : a.repo_packages) {
                    if (!is_pacman_package_installed(opts.root_prefix, pkg)) {
                        a.missing_repo_packages.push_back(pkg);
                    }
                }
            }
        } else {
            // Filter out already-installed entries from dynamic list
            std::vector<std::string> still_missing;
            for (const auto& pkg : a.missing_repo_packages) {
                if (!is_pacman_package_installed(opts.root_prefix, pkg)) {
                    still_missing.push_back(pkg);
                }
            }
            a.missing_repo_packages = std::move(still_missing);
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

        // Check whether systemd service state needs changes
        bool systemd_pending = false;
        for (const auto& u : a.systemd_enable_units) {
            if (is_systemd_unit_present(opts.root_prefix, u) && !is_systemd_unit_enabled(opts.root_prefix, u)) {
                systemd_pending = true;
                break;
            }
        }
        if (!systemd_pending) {
            for (const auto& u : a.systemd_disable_units) {
                if (is_systemd_unit_enabled(opts.root_prefix, u)) {
                    systemd_pending = true;
                    break;
                }
            }
        }

        // Determine assessment status
        const bool is_legacy_nvidia_unbound =
            (a.rule_id == "gpu-nvidia-580xx" && !a.aur_dkms_installed &&
             (dev.active_driver.empty() || dev.active_driver == "nouveau"));
        const bool quirk_matters =
            a.quirk.has_value() && !a.quirk_applied &&
            (a.rule_id.rfind("gpu-nvidia-", 0) != 0 ||
             dev.active_driver == "nvidia" || a.aur_dkms_installed ||
             is_pacman_package_installed(opts.root_prefix, "nvidia-open") ||
             is_pacman_package_installed(opts.root_prefix, "nvidia-open-dkms"));

        if (a.category == DeviceCategory::UsbModeswitch) {
            a.status = DriverStatus::ModeswitchNeeded;
        } else if (dev.active_driver.empty() || is_legacy_nvidia_unbound) {
            const bool functional_pci =
                (dev.bus == BusType::Pci) &&
                (dev.pci_class.rfind("02", 0) == 0 || dev.pci_class.rfind("03", 0) == 0 ||
                 dev.pci_class.rfind("04", 0) == 0 || dev.pci_class.rfind("0108", 0) == 0 ||
                 dev.pci_class.rfind("0106", 0) == 0 || dev.pci_class.rfind("0c03", 0) == 0);
            const bool is_usb = (dev.bus == BusType::Usb);
            if (rule || is_legacy_nvidia_unbound || functional_pci || is_usb) {
                a.status = DriverStatus::UnboundNeedsDriver;
                const bool prefer_dkms = rule ? rule->prefer_dkms_when_unbound : is_legacy_nvidia_unbound;
                if (prefer_dkms && !a.aur_dkms_package.empty() && !a.aur_dkms_installed) {
                    a.aur_auto_queue = true;
                    for (const auto& dep : {hdr_pkg, std::string("dkms")}) {
                        add_unique(a.repo_packages, dep);
                        if (!is_pacman_package_installed(opts.root_prefix, dep)) {
                            add_unique(a.missing_repo_packages, dep);
                        }
                    }
                }
            }
        } else if (!a.firmware_present || !a.missing_repo_packages.empty()) {
            a.status = DriverStatus::FirmwareMissing;
        } else if (is_dkms_driver_bound(a) && !quirk_matters && !systemd_pending) {
            a.status = DriverStatus::DkmsActive;
        } else if (quirk_matters || systemd_pending) {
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
        if (!a.systemd_enable_units.empty()) {
            os << "  Services+: ";
            for (size_t i = 0; i < a.systemd_enable_units.size(); ++i) {
                if (i > 0) os << ", ";
                os << a.systemd_enable_units[i];
            }
            os << "\n";
        }
        if (!a.systemd_disable_units.empty()) {
            os << "  Services-: ";
            for (size_t i = 0; i < a.systemd_disable_units.size(); ++i) {
                if (i > 0) os << ", ";
                os << a.systemd_disable_units[i];
            }
            os << "\n";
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
        os << "      \"systemd_enable_units\": ";
        emit_json_str_array(os, a.systemd_enable_units);
        os << ",\n";
        os << "      \"systemd_disable_units\": ";
        emit_json_str_array(os, a.systemd_disable_units);
        os << ",\n";
        os << "      \"notes\": \"" << util::json_escape(a.notes) << "\"\n";
        os << "    }" << (i + 1 < assessments.size() ? "," : "") << "\n";
    }
    os << "  ]\n";
    os << "}\n";
    return os.str();
}

}  // namespace titan::drivers
