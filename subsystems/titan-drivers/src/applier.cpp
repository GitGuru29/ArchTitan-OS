#include "titan_drivers/applier.hpp"
#include "titan_drivers/driver_db.hpp"
#include "titan_drivers/util.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace titan::drivers {

namespace {

void add_unique(std::vector<std::string>& dst, const std::string& val) {
    if (!val.empty() && std::find(dst.begin(), dst.end(), val) == dst.end()) {
        dst.push_back(val);
    }
}

bool write_text_file(const std::string& path, const std::string& content, bool dry_run, ApplyReport& rep) {
    if (dry_run) {
        rep.actions.push_back("[dry-run] write " + path);
        return true;
    }
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    if (ec) {
        rep.errors.push_back("Failed creating directory for " + path + ": " + ec.message());
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    std::ofstream ofs(path, std::ios::trunc);
    if (!ofs.is_open()) {
        rep.errors.push_back("Failed opening " + path + " for writing (root permissions needed?)");
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    ofs << content;
    ofs.close();
    rep.actions.push_back("Wrote " + path);
    return true;
}

bool remove_file_if_exists(const std::string& path, bool dry_run, ApplyReport& rep) {
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        return true;
    }
    if (dry_run) {
        rep.actions.push_back("[dry-run] remove " + path);
        return true;
    }
    if (!fs::remove(path, ec)) {
        rep.errors.push_back("Failed removing " + path + ": " + ec.message());
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    rep.actions.push_back("Removed " + path);
    return true;
}

std::string build_quirk_file_content(const ModprobeQuirk& q) {
    std::ostringstream os;
    os << "# ArchTitan Auto-Driver Quirk (" << q.id << ")\n";
    os << "# " << q.summary << "\n";
    for (const auto& line : q.lines) {
        os << line << "\n";
    }
    return os.str();
}

void reload_module_spec(
    const std::vector<std::string>& unload_candidates,
    const std::string& load_after_unload,
    bool dry_run,
    ApplyReport& rep) {
    if (unload_candidates.empty() && load_after_unload.empty()) {
        return;
    }
    std::set<std::string> loaded;
    for (const auto& line : util::read_lines("/proc/modules")) {
        size_t sp = line.find(' ');
        if (sp != std::string::npos) {
            loaded.insert(line.substr(0, sp));
        }
    }

    std::vector<std::string> to_unload;
    for (const auto& m : unload_candidates) {
        if (loaded.count(m)) {
            to_unload.push_back(m);
        }
    }
    const std::string load_target =
        !load_after_unload.empty() ? load_after_unload
                                   : (!to_unload.empty() ? to_unload.front() : "");

    if (to_unload.empty() && load_after_unload.empty()) {
        return;
    }
    if (load_after_unload.empty() && to_unload.empty()) {
        return;
    }

    if (dry_run) {
        rep.actions.push_back("[dry-run] reload module: " + load_target);
        return;
    }

    for (const auto& m : to_unload) {
        util::run_argv({"modprobe", "-r", m});
    }
    if (!load_target.empty()) {
        auto res = util::run_argv({"modprobe", load_target});
        if (res.exit_code == 0) {
            rep.actions.push_back("Loaded module " + load_target + " with updated configuration");
        } else {
            rep.warnings.push_back("Could not live-load " + load_target + " (reboot will apply cleanly)");
            rep.reboot_recommended = true;
        }
    }
}

void handle_usb_modeswitch(const std::vector<DeviceAssessment>& assessments, bool dry_run, ApplyReport& rep) {
    bool needs_switch = false;
    for (const auto& a : assessments) {
        if (a.status == DriverStatus::ModeswitchNeeded && a.device.vendor_id == "0bda" && a.device.device_id == "1a2b") {
            needs_switch = true;
            break;
        }
    }
    if (!needs_switch) {
        return;
    }
    if (dry_run) {
        rep.actions.push_back("[dry-run] trigger usb_modeswitch for Realtek CDROM-mode USB Wi-Fi (0bda:1a2b)");
        return;
    }
    if (fs::exists("/usr/bin/usb_modeswitch")) {
        auto res = util::run_argv({"usb_modeswitch", "-v", "0x0bda", "-p", "0x1a2b", "-K"});
        if (res.exit_code == 0) {
            rep.actions.push_back("Switched Realtek USB Wi-Fi 0bda:1a2b from CD-ROM mode to Wi-Fi mode");
        } else {
            util::run_argv({"udevadm", "trigger", "--subsystem-match=usb"});
            rep.warnings.push_back("usb_modeswitch triggered udev re-probe for 0bda:1a2b");
        }
    } else {
        rep.warnings.push_back("Realtek 0bda:1a2b detected in CD-ROM mode; install usb_modeswitch to switch it to Wi-Fi mode");
    }
}

bool unit_file_exists(const std::string& root_prefix, const std::string& unit) {
    std::error_code ec;
    return fs::exists(util::in_root(root_prefix, "/usr/lib/systemd/system/" + unit), ec) ||
           fs::exists(util::in_root(root_prefix, "/etc/systemd/system/" + unit), ec);
}

bool unit_symlink_enabled(const std::string& root_prefix, const std::string& unit) {
    std::error_code ec;
    const fs::path sys_dir = util::in_root(root_prefix, "/etc/systemd/system");
    if (!fs::is_directory(sys_dir, ec)) {
        return false;
    }
    for (const auto& entry : fs::directory_iterator(sys_dir, ec)) {
        if (!entry.is_directory(ec)) continue;
        const std::string name = entry.path().filename().string();
        if (name.size() > 6 && name.rfind(".wants") == name.size() - 6 &&
            fs::exists(entry.path() / unit, ec)) {
            return true;
        }
    }
    return false;
}

void apply_systemd_units(
    const std::string& root_prefix,
    const std::vector<std::string>& enable_units,
    const std::vector<std::string>& disable_units,
    const ApplyOptions& apply_opts,
    ApplyReport& rep) {
    const bool use_offline_root =
        apply_opts.calamares_mode || (!root_prefix.empty() && root_prefix != "/");

    for (const auto& unit : disable_units) {
        if (!unit_symlink_enabled(root_prefix, unit)) {
            continue;
        }
        if (apply_opts.dry_run) {
            rep.actions.push_back("[dry-run] disable systemd unit " + unit);
            continue;
        }
        if (!use_offline_root && !util::is_root()) {
            rep.errors.push_back("Root privileges required to disable systemd unit: " + unit);
            rep.ok = false;
            rep.exit_code = 1;
            continue;
        }
        std::vector<std::string> cmd = {"systemctl"};
        if (use_offline_root) {
            cmd.push_back("--root=" + root_prefix);
            cmd.push_back("disable");
        } else {
            cmd.push_back("disable");
            cmd.push_back("--now");
        }
        cmd.push_back(unit);
        auto res = util::run_argv(cmd);
        if (res.exit_code == 0) {
            rep.actions.push_back("Disabled unused systemd service: " + unit);
        } else {
            rep.warnings.push_back("Could not disable " + unit + ": " + res.output);
        }
    }

    for (const auto& unit : enable_units) {
        if (!unit_file_exists(root_prefix, unit) || unit_symlink_enabled(root_prefix, unit)) {
            continue;
        }
        if (apply_opts.dry_run) {
            rep.actions.push_back("[dry-run] enable systemd unit " + unit);
            continue;
        }
        if (!use_offline_root && !util::is_root()) {
            rep.errors.push_back("Root privileges required to enable systemd unit: " + unit);
            rep.ok = false;
            rep.exit_code = 1;
            continue;
        }
        std::vector<std::string> cmd = {"systemctl"};
        if (use_offline_root) {
            cmd.push_back("--root=" + root_prefix);
            cmd.push_back("enable");
        } else {
            cmd.push_back("enable");
            cmd.push_back("--now");
        }
        cmd.push_back(unit);
        auto res = util::run_argv(cmd);
        if (res.exit_code == 0) {
            rep.actions.push_back("Enabled hardware systemd service: " + unit);
        } else {
            rep.warnings.push_back("Could not enable " + unit + ": " + res.output);
        }
    }
}

void write_postinstall_queue(
    const std::string& root_prefix,
    const std::vector<std::string>& repo_pkgs,
    const std::vector<std::string>& aur_pkgs,
    bool dry_run,
    ApplyReport& rep) {
    if (repo_pkgs.empty() && aur_pkgs.empty()) {
        return;
    }
    const std::string queue_path = util::in_root(root_prefix, "/etc/archtitan-postinstall/drivers.list");
    std::ostringstream os;
    os << "# Generated by titan-drivers during Calamares install\n";
    os << "# Consumed on first boot by archtitan-postinstall.service\n";
    for (const auto& p : repo_pkgs) {
        os << "REPO=" << p << "\n";
    }
    for (const auto& p : aur_pkgs) {
        os << "AUR=" << p << "\n";
    }
    write_text_file(queue_path, os.str(), dry_run, rep);
}

bool install_repo_packages_pacman(const std::vector<std::string>& pkgs, bool dry_run, ApplyReport& rep) {
    if (pkgs.empty()) {
        return true;
    }
    if (dry_run) {
        std::ostringstream os;
        os << "[dry-run] pacman -S --needed --noconfirm";
        for (const auto& p : pkgs) os << " " << p;
        rep.actions.push_back(os.str());
        return true;
    }
    if (!util::is_root()) {
        rep.errors.push_back("Root privileges required to install packages with pacman.");
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    std::vector<std::string> cmd = {"pacman", "-S", "--needed", "--noconfirm"};
    cmd.insert(cmd.end(), pkgs.begin(), pkgs.end());
    auto res = util::run_argv(cmd);
    if (res.exit_code != 0) {
        util::run_argv({"pacman", "-Sy", "--noconfirm"});
        res = util::run_argv(cmd);
    }
    if (res.exit_code == 0) {
        std::ostringstream os;
        os << "Installed repo packages:";
        for (const auto& p : pkgs) os << " " << p;
        rep.actions.push_back(os.str());
        return true;
    }
    rep.warnings.push_back("pacman could not install packages right now (offline or mirror issue): " + res.output);
    return false;
}

bool install_aur_package_yay(const std::string& pkg, const std::string& root_prefix, bool dry_run, ApplyReport& rep) {
    if (pkg.empty()) {
        return true;
    }
    std::string build_user = util::detect_build_user(root_prefix);
    if (dry_run) {
        rep.actions.push_back("[dry-run] yay -S --needed --noconfirm " + pkg +
                              (build_user.empty() ? "" : " (as " + build_user + ")"));
        return true;
    }
    if (!fs::exists("/usr/bin/yay")) {
        rep.errors.push_back("yay is not installed. Run archtitan-postinstall or install yay to build AUR DKMS package: " + pkg);
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    if (build_user.empty() && util::is_root()) {
        rep.errors.push_back("Cannot determine non-root user to run yay for DKMS package: " + pkg);
        rep.ok = false;
        rep.exit_code = 1;
        return false;
    }
    auto res = util::run_argv_as_user(build_user, {"yay", "-S", "--needed", "--noconfirm", pkg});
    if (res.exit_code == 0) {
        rep.actions.push_back("Installed AUR DKMS package: " + pkg);
        rep.reboot_recommended = true;
        return true;
    }
    rep.errors.push_back("Failed installing AUR package " + pkg + ": " + res.output);
    rep.ok = false;
    rep.exit_code = 1;
    return false;
}

bool matches_selector(const DeviceAssessment& a, const std::string& selector) {
    std::string low = util::to_lower(selector);
    if (util::to_lower(a.device.slot_id) == low) return true;
    if (util::to_lower(a.rule_id) == low) return true;
    if ((a.device.vendor_id + ":" + a.device.device_id) == low) return true;
    if (a.quirk.has_value() && util::to_lower(a.quirk->id) == low) return true;
    return false;
}

bool should_write_quirk_on_apply(const DeviceAssessment& a, const ScanOptions& scan_opts, const ApplyOptions& apply_opts) {
    if (!a.quirk.has_value() || a.quirk_applied) {
        return false;
    }
    if (a.rule_id.rfind("gpu-nvidia-", 0) == 0) {
        // Apply NVIDIA KMS parameters only when proprietary NVIDIA is active or being installed.
        const bool nvidia_active_or_pending =
            (a.device.active_driver == "nvidia") ||
            a.aur_dkms_installed ||
            (a.aur_auto_queue && (apply_opts.with_aur || apply_opts.calamares_mode)) ||
            (!apply_opts.quirks_only && !apply_opts.live_quirks && a.rule_id == "gpu-nvidia-open") ||
            is_pacman_package_installed(scan_opts.root_prefix, "nvidia-open") ||
            is_pacman_package_installed(scan_opts.root_prefix, "nvidia-open-dkms");
        return nvidia_active_or_pending;
    }
    return true;
}

}  // namespace

ApplyReport apply_recommendations(
    const std::vector<DeviceAssessment>& assessments,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts) {
    ApplyReport rep;
    const std::string kver = util::detect_kernel_release(scan_opts.kernel_release);
    const std::string headers_pkg = util::kernel_headers_package(kver);

    std::vector<std::string> missing_repo;
    std::vector<std::string> needed_aur;
    std::set<std::string> written_quirk_files;
    std::vector<std::pair<std::vector<std::string>, std::string>> reload_specs;
    std::vector<std::string> enable_units;
    std::vector<std::string> disable_units;

    for (const auto& a : assessments) {
        if (!apply_opts.quirks_only && !apply_opts.live_quirks) {
            for (const auto& pkg : a.missing_repo_packages) {
                if (pkg == "linux-headers") {
                    add_unique(missing_repo, headers_pkg);
                } else {
                    add_unique(missing_repo, pkg);
                }
            }
            if (a.aur_auto_queue && !a.aur_dkms_package.empty() && !a.aur_dkms_installed) {
                add_unique(needed_aur, a.aur_dkms_package);
                add_unique(missing_repo, headers_pkg);
                add_unique(missing_repo, "dkms");
            }
        }

        if (should_write_quirk_on_apply(a, scan_opts, apply_opts)) {
            if (written_quirk_files.insert(a.quirk->filename).second) {
                const std::string target = util::in_root(scan_opts.root_prefix, "/etc/modprobe.d/" + a.quirk->filename);
                if (write_text_file(target, build_quirk_file_content(*a.quirk), apply_opts.dry_run, rep)) {
                    reload_specs.emplace_back(a.quirk->reload_mods, a.quirk->load_after_unload);
                    rep.reboot_recommended = true;
                }
            }
        }

        if (!apply_opts.live_quirks) {
            for (const auto& u : a.systemd_enable_units) add_unique(enable_units, u);
            for (const auto& u : a.systemd_disable_units) add_unique(disable_units, u);
        }
    }

    std::vector<std::string> install_repo;
    for (const auto& pkg : missing_repo) {
        if (!is_pacman_package_installed(scan_opts.root_prefix, pkg)) {
            install_repo.push_back(pkg);
        }
    }

    if (apply_opts.live_quirks) {
        handle_usb_modeswitch(assessments, apply_opts.dry_run, rep);
        if (apply_opts.reload_modules) {
            for (const auto& [unload, load_after] : reload_specs) {
                reload_module_spec(unload, load_after, apply_opts.dry_run, rep);
            }
        }
        return rep;
    }

    if (apply_opts.calamares_mode) {
        std::vector<std::string> deferred_repo;
        if (!install_repo.empty()) {
            if (!install_repo_packages_pacman(install_repo, apply_opts.dry_run, rep)) {
                deferred_repo = install_repo;
            }
        }
        // Enable/disable systemd services right after package install inside target root
        apply_systemd_units(scan_opts.root_prefix, enable_units, disable_units, apply_opts, rep);
        rep.queued_aur_packages = needed_aur;
        write_postinstall_queue(scan_opts.root_prefix, deferred_repo, needed_aur, apply_opts.dry_run, rep);
        return rep;
    }

    if (!apply_opts.quirks_only && !install_repo.empty()) {
        install_repo_packages_pacman(install_repo, apply_opts.dry_run, rep);
    }

    if (apply_opts.with_aur && !needed_aur.empty()) {
        for (const auto& pkg : needed_aur) {
            install_aur_package_yay(pkg, scan_opts.root_prefix, apply_opts.dry_run, rep);
        }
    } else if (!needed_aur.empty()) {
        rep.queued_aur_packages = needed_aur;
        write_postinstall_queue(scan_opts.root_prefix, {}, needed_aur, apply_opts.dry_run, rep);
    }

    apply_systemd_units(scan_opts.root_prefix, enable_units, disable_units, apply_opts, rep);
    handle_usb_modeswitch(assessments, apply_opts.dry_run, rep);

    if (apply_opts.reload_modules) {
        for (const auto& [unload, load_after] : reload_specs) {
            reload_module_spec(unload, load_after, apply_opts.dry_run, rep);
        }
    }

    if (apply_opts.rebuild_initramfs && !apply_opts.dry_run && !util::is_live_iso()) {
        auto mk = util::run_argv({"mkinitcpio", "-P"});
        if (mk.exit_code == 0) {
            rep.actions.push_back("Rebuilt initramfs images via mkinitcpio -P");
        } else {
            rep.warnings.push_back("mkinitcpio -P exited with status " + std::to_string(mk.exit_code));
        }
    }

    return rep;
}

ApplyReport switch_device_driver(
    const std::vector<DeviceAssessment>& assessments,
    const std::string& selector,
    const std::string& target_mode,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts) {
    ApplyReport rep;
    std::string mode = util::to_lower(target_mode);
    if (mode != "dkms" && mode != "kernel") {
        rep.ok = false;
        rep.exit_code = 2;
        rep.errors.push_back("Invalid target mode '" + target_mode + "'. Expected 'dkms' or 'kernel'.");
        return rep;
    }

    const DeviceAssessment* target = nullptr;
    for (const auto& a : assessments) {
        if (matches_selector(a, selector)) {
            target = &a;
            break;
        }
    }
    if (!target) {
        rep.ok = false;
        rep.exit_code = 1;
        rep.errors.push_back("No detected device matching selector: " + selector);
        return rep;
    }
    if (target->aur_dkms_package.empty()) {
        rep.ok = false;
        rep.exit_code = 1;
        rep.errors.push_back("Device " + target->chipset_name + " uses in-kernel or official repo drivers (no AUR DKMS switch target).");
        return rep;
    }

    const std::string kver = util::detect_kernel_release(scan_opts.kernel_release);
    const std::string headers_pkg = util::kernel_headers_package(kver);
    const std::string bl_path = util::in_root(
        scan_opts.root_prefix, "/etc/modprobe.d/95-titan-blacklist-" + target->rule_id + ".conf");

    if (mode == "dkms") {
        std::vector<std::string> repo_deps;
        for (const auto& p : target->repo_packages) {
            if (!is_pacman_package_installed(scan_opts.root_prefix, p)) {
                add_unique(repo_deps, p);
            }
        }
        if (!is_pacman_package_installed(scan_opts.root_prefix, headers_pkg)) {
            add_unique(repo_deps, headers_pkg);
        }
        if (!is_pacman_package_installed(scan_opts.root_prefix, "dkms")) {
            add_unique(repo_deps, "dkms");
        }
        if (!repo_deps.empty() && !install_repo_packages_pacman(repo_deps, apply_opts.dry_run, rep)) {
            rep.ok = false;
            rep.exit_code = 1;
            return rep;
        }
        if (!install_aur_package_yay(target->aur_dkms_package, scan_opts.root_prefix, apply_opts.dry_run, rep)) {
            return rep;
        }
        if (!target->dkms_blacklist_modules.empty()) {
            std::ostringstream os;
            os << "# ArchTitan DKMS Driver Switch (" << target->aur_dkms_package << ")\n";
            for (const auto& m : target->dkms_blacklist_modules) {
                os << "blacklist " << m << "\n";
            }
            write_text_file(bl_path, os.str(), apply_opts.dry_run, rep);
        }
        rep.reboot_recommended = true;
    } else {
        remove_file_if_exists(bl_path, apply_opts.dry_run, rep);
        if (target->aur_dkms_installed) {
            if (apply_opts.dry_run) {
                rep.actions.push_back("[dry-run] pacman -Rns --noconfirm " + target->aur_dkms_package);
            } else if (!util::is_root()) {
                rep.errors.push_back("Root privileges required to remove DKMS package " + target->aur_dkms_package);
                rep.ok = false;
                rep.exit_code = 1;
                return rep;
            } else {
                auto res = util::run_argv({"pacman", "-Rns", "--noconfirm", target->aur_dkms_package});
                if (res.exit_code == 0) {
                    rep.actions.push_back("Removed DKMS package " + target->aur_dkms_package + "; restored in-kernel driver");
                } else {
                    rep.errors.push_back("Failed removing " + target->aur_dkms_package + ": " + res.output);
                    rep.ok = false;
                    rep.exit_code = 1;
                    return rep;
                }
            }
        }
        rep.reboot_recommended = true;
    }

    if (apply_opts.rebuild_initramfs && !apply_opts.dry_run && !util::is_live_iso()) {
        util::run_argv({"mkinitcpio", "-P"});
    }
    return rep;
}

ApplyReport set_quirk_enabled(
    const std::vector<DeviceAssessment>& assessments,
    const std::string& rule_or_quirk_id,
    bool enabled,
    const ScanOptions& scan_opts,
    const ApplyOptions& apply_opts) {
    ApplyReport rep;
    const ModprobeQuirk* found = nullptr;

    for (const auto& r : builtin_driver_rules()) {
        if (r.quirk.has_value() &&
            (r.rule_id == rule_or_quirk_id || r.quirk->id == rule_or_quirk_id)) {
            found = &(*r.quirk);
            break;
        }
    }
    if (!found) {
        for (const auto& a : assessments) {
            if (a.quirk.has_value() &&
                (a.device.slot_id == rule_or_quirk_id || a.rule_id == rule_or_quirk_id || a.quirk->id == rule_or_quirk_id)) {
                found = &(*a.quirk);
                break;
            }
        }
    }
    if (!found) {
        rep.ok = false;
        rep.exit_code = 1;
        rep.errors.push_back("Unknown quirk identifier: " + rule_or_quirk_id);
        return rep;
    }

    const std::string path = util::in_root(scan_opts.root_prefix, "/etc/modprobe.d/" + found->filename);
    if (enabled) {
        write_text_file(path, build_quirk_file_content(*found), apply_opts.dry_run, rep);
        if (apply_opts.reload_modules && rep.ok) {
            reload_module_spec(found->reload_mods, found->load_after_unload, apply_opts.dry_run, rep);
        }
    } else {
        remove_file_if_exists(path, apply_opts.dry_run, rep);
    }

    rep.reboot_recommended = true;
    return rep;
}

}  // namespace titan::drivers
