#include "titan_drivers/applier.hpp"
#include "titan_drivers/driver_db.hpp"
#include "titan_drivers/scanner.hpp"
#include "titan_drivers/util.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace titan::drivers;

void print_usage() {
    std::cout <<
        "titan-drivers — ArchTitan Hardware Driver & Realtek Quirk Manager\n\n"
        "Usage:\n"
        "  titan-drivers scan [--json] [--all] [--realtek-only] [--sysfs PATH] [--proc PATH] [--root PATH] [--kver VER]\n"
        "  titan-drivers status [--json] [--all]\n"
        "  titan-drivers apply [--quirks-only] [--live-quirks] [--with-aur] [--reload] [--initramfs] [--dry-run] [--json]\n"
        "  titan-drivers install --calamares [--dry-run] [--root PATH]\n"
        "  titan-drivers switch <slot|vendor:device|rule-id> <dkms|kernel> [--dry-run] [--initramfs] [--json]\n"
        "  titan-drivers quirk <enable|disable> <rule-or-quirk-id> [--reload] [--dry-run] [--json]\n"
        "  titan-drivers --help\n";
}

std::string format_report_json(const ApplyReport& rep) {
    auto emit_arr = [](std::ostringstream& os, const std::vector<std::string>& items) {
        os << "[";
        for (size_t i = 0; i < items.size(); ++i) {
            if (i > 0) os << ",";
            os << "\"" << util::json_escape(items[i]) << "\"";
        }
        os << "]";
    };
    std::ostringstream os;
    os << "{\n";
    os << "  \"ok\": " << (rep.ok ? "true" : "false") << ",\n";
    os << "  \"exit_code\": " << rep.exit_code << ",\n";
    os << "  \"reboot_recommended\": " << (rep.reboot_recommended ? "true" : "false") << ",\n";
    os << "  \"actions\": ";
    emit_arr(os, rep.actions);
    os << ",\n";
    os << "  \"warnings\": ";
    emit_arr(os, rep.warnings);
    os << ",\n";
    os << "  \"errors\": ";
    emit_arr(os, rep.errors);
    os << ",\n";
    os << "  \"queued_aur_packages\": ";
    emit_arr(os, rep.queued_aur_packages);
    os << "\n}\n";
    return os.str();
}

void print_report(const ApplyReport& rep, bool json_out) {
    if (json_out) {
        std::cout << format_report_json(rep);
        return;
    }
    for (const auto& a : rep.actions) {
        std::cout << "[OK] " << a << "\n";
    }
    for (const auto& w : rep.warnings) {
        std::cout << "[WARN] " << w << "\n";
    }
    for (const auto& e : rep.errors) {
        std::cerr << "[ERROR] " << e << "\n";
    }
    if (!rep.queued_aur_packages.empty()) {
        std::cout << "[INFO] Queued AUR DKMS packages for first boot/yay:";
        for (const auto& p : rep.queued_aur_packages) std::cout << " " << p;
        std::cout << "\n";
    }
    if (rep.reboot_recommended) {
        std::cout << "[INFO] A reboot or module reload may be needed for all changes to take effect.\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const std::string sub = argv[1];
    if (sub == "--help" || sub == "-h" || sub == "help") {
        print_usage();
        return 0;
    }

    ScanOptions scan_opts;
    ApplyOptions apply_opts;
    bool json_out = false;
    std::vector<std::string> positional;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        auto next_val = [&](const std::string& flag) -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << flag << "\n";
                std::exit(2);
            }
            return argv[++i];
        };

        if (arg == "--json") json_out = true;
        else if (arg == "--all") scan_opts.include_all_vendors = true;
        else if (arg == "--realtek-only") scan_opts.realtek_only = true;
        else if (arg == "--sysfs") scan_opts.sysfs_root = next_val(arg);
        else if (arg == "--proc") scan_opts.proc_root = next_val(arg);
        else if (arg == "--root") scan_opts.root_prefix = next_val(arg);
        else if (arg == "--kver") scan_opts.kernel_release = next_val(arg);
        else if (arg == "--pci-ids") scan_opts.pci_ids_path = next_val(arg);
        else if (arg == "--usb-ids") scan_opts.usb_ids_path = next_val(arg);
        else if (arg == "--dry-run") apply_opts.dry_run = true;
        else if (arg == "--quirks-only") apply_opts.quirks_only = true;
        else if (arg == "--live-quirks") apply_opts.live_quirks = true;
        else if (arg == "--calamares") apply_opts.calamares_mode = true;
        else if (arg == "--with-aur") apply_opts.with_aur = true;
        else if (arg == "--reload") apply_opts.reload_modules = true;
        else if (arg == "--initramfs") apply_opts.rebuild_initramfs = true;
        else if (arg == "--yes" || arg == "-y") apply_opts.yes = true;
        else positional.push_back(std::move(arg));
    }

    auto devices = scan_sysfs_devices(scan_opts);
    auto assessments = assess_devices(devices, scan_opts);

    if (sub == "scan" || sub == "status") {
        if (json_out) {
            std::cout << format_scan_json(assessments);
        } else {
            std::cout << format_scan_human(assessments);
        }
        return 0;
    }

    if (sub == "apply") {
        auto rep = apply_recommendations(assessments, scan_opts, apply_opts);
        print_report(rep, json_out);
        return rep.exit_code;
    }

    if (sub == "install") {
        if (!apply_opts.calamares_mode) {
            std::cerr << "Specify --calamares when running 'titan-drivers install'.\n";
            return 2;
        }
        auto rep = apply_recommendations(assessments, scan_opts, apply_opts);
        print_report(rep, json_out);
        return rep.exit_code;
    }

    if (sub == "switch") {
        if (positional.size() < 2) {
            std::cerr << "Usage: titan-drivers switch <slot|vendor:device|rule-id> <dkms|kernel>\n";
            return 2;
        }
        auto rep = switch_device_driver(assessments, positional[0], positional[1], scan_opts, apply_opts);
        print_report(rep, json_out);
        return rep.exit_code;
    }

    if (sub == "quirk") {
        if (positional.size() < 2 || (positional[0] != "enable" && positional[0] != "disable")) {
            std::cerr << "Usage: titan-drivers quirk <enable|disable> <rule-or-quirk-id>\n";
            return 2;
        }
        bool enable = (positional[0] == "enable");
        auto rep = set_quirk_enabled(assessments, positional[1], enable, scan_opts, apply_opts);
        print_report(rep, json_out);
        return rep.exit_code;
    }

    std::cerr << "Unknown subcommand: " << sub << "\n";
    print_usage();
    return 2;
}

