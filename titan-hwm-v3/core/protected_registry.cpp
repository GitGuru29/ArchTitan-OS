/*
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Titan Hardware Manager (THM) v3
 * Core Kernel Daemon & Resource Enforcement Plane
 *
 * Copyright (C) 2026 ArchTitan OS Project
 */

// =============================================================================
// titan-hwm-v3/core/protected_registry.cpp
// Phase 0 — Protected Domain Registry implementation
// =============================================================================
#include "protected_registry.hpp"

#include <fstream>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <vector>
#include <cerrno>
#include <climits>
#include <unistd.h>

namespace fs = std::filesystem;

namespace thm {

// ─────────────────────────────────────────────────────────────────────────────
// Private: parse the comm field out of /proc/<pid>/stat.
//
// Field 2 is the executable name in parentheses and may itself contain spaces
// and parentheses, so it cannot be parsed by naive whitespace splitting — it is
// delimited by the FIRST '(' and the LAST ')'. Returns an empty string if the
// process is gone.
// ─────────────────────────────────────────────────────────────────────────────
static std::string read_comm(pid_t pid) {
    std::ifstream stat_f("/proc/" + std::to_string(pid) + "/stat");
    std::string line;
    if (!std::getline(stat_f, line)) return {};
    auto lp = line.find('(');
    auto rp = line.rfind(')');
    if (lp == std::string::npos || rp == std::string::npos || rp <= lp) return {};
    return line.substr(lp + 1, rp - lp - 1);
}

// ─────────────────────────────────────────────────────────────────────────────
// Private: shared /proc/<pid>/exe resolver
//
// Strips the " (deleted)" suffix the kernel appends when the backing file has
// been replaced on disk — otherwise a binary upgraded out from under a running
// process would silently stop matching its own protection prefix.
// Returns false if the link cannot be read (process gone, or a kernel thread
// which has no exe at all). `denied` distinguishes an access denial from a
// genuinely missing exe so callers do not treat kernel threads as spoofers.
// ─────────────────────────────────────────────────────────────────────────────
static bool read_exe(pid_t pid, std::string& out, bool* denied = nullptr) {
    if (denied) *denied = false;
    char buf[PATH_MAX];
    std::string link = "/proc/" + std::to_string(pid) + "/exe";
    errno = 0;
    ssize_t len = readlink(link.c_str(), buf, sizeof(buf) - 1);
    if (len <= 0) {
        if (denied && (errno == EACCES || errno == EPERM)) *denied = true;
        return false;
    }
    buf[len] = '\0';
    out = buf;

    static const std::string del_sfx = " (deleted)";
    if (out.size() > del_sfx.size() &&
        out.compare(out.size() - del_sfx.size(), del_sfx.size(), del_sfx) == 0)
        out.erase(out.size() - del_sfx.size());
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Private: resolve /proc/<pid>/exe and check against protected prefixes
// ─────────────────────────────────────────────────────────────────────────────
bool ProtectedRegistry::exe_is_protected(pid_t pid) const {
    std::string exe;
    if (!read_exe(pid, exe)) return false; // process gone or no permission
    return exe_path_is_protected(exe);
}

bool ProtectedRegistry::exe_path_is_protected(const std::string& exe) const {
    for (const auto& prefix : protected_exe_prefixes())
        if (exe.rfind(prefix, 0) == 0) return true;

    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// Private: same, against the browser (collateral-only) prefix set
// ─────────────────────────────────────────────────────────────────────────────
bool ProtectedRegistry::exe_is_browser(pid_t pid) const {
    std::string exe;
    if (!read_exe(pid, exe)) return false;

    for (const auto& prefix : browser_exe_prefixes())
        if (exe.rfind(prefix, 0) == 0) return true;

    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// is_protected — primary query: pid + comm
// Check order:
//   1. Explicit PID registry (THM self, dynamically registered Titan PIDs)
//   2. Protected name set (comm match)
//   3. Protected exe prefix (anti-spoof cross-check)
// ─────────────────────────────────────────────────────────────────────────────
void ProtectedRegistry::begin_tick() {
    std::lock_guard<std::mutex> lk(mtx_);
    tick_cache_.clear();
    cache_enabled_ = true;
}

void ProtectedRegistry::note_comm(pid_t pid, const std::string& comm) {
    std::lock_guard<std::mutex> lk(mtx_);
    if (!cache_enabled_) return;
    auto& e = tick_cache_[pid];
    // A changed comm invalidates this tick's cached verdict; the exe
    // cross-check must be redone before the new comm can be trusted.
    if (e.has_result && e.result_comm != comm) e.has_result = false;
    e.observed_comm = comm;
}

bool ProtectedRegistry::is_protected_uncached(pid_t pid,
                                              const std::string& comm) const {
    // Step 1: explicitly registered PIDs (highest confidence)
    if (explicit_pids_.count(pid)) return true;

    // Step 2: name-based check (fast path)
    if (protected_names().count(comm)) {
        // Cross-verify exe path to prevent comm spoofing.
        std::string exe;
        bool denied = false;
        if (!read_exe(pid, exe, &denied)) {
            // Kernel threads (e.g. dhcpcd's BPF ARP workers), zombies, and
            // vanished PIDs have no /proc/<pid>/exe. They cannot be frozen or
            // signalled as userspace workloads, and there is no exe path to
            // spoof. Deny silently; only surface an access denial, once per
            // PID, so a persistent spoof cannot flood the log every tick.
            if (denied && warned_name_mismatch_.insert(pid).second) {
                std::cerr << "[Protected] WARNING: comm='" << comm
                          << "' pid=" << pid
                          << " exe path is unreadable — DENIED\n";
            }
            return false;
        }
        if (exe_path_is_protected(exe)) return true;
        // Name match but exe mismatch → potential spoof attempt. Warn once per
        // PID, not once per 200 ms tick.
        if (warned_name_mismatch_.insert(pid).second) {
            std::cerr << "[Protected] WARNING: comm='" << comm
                      << "' pid=" << pid << " exe='" << exe
                      << "' is NOT in protected set — DENIED\n";
        }
        return false;
    }

    // Step 3: exe-only match (catches binaries renamed via prctl but still
    // running from a protected path — e.g. titanshare updating its comm string)
    return exe_is_protected(pid);
}

bool ProtectedRegistry::is_protected(pid_t pid, const std::string& comm) const {
    std::lock_guard<std::mutex> lk(mtx_);
    auto& e = tick_cache_[pid];
    e.observed_comm = comm;

    // Same tick, same comm: reuse the exe cross-check result. begin_tick()
    // clears this before every daemon tick, so no verdict survives a tick.
    // Standalone callers never enable the cache and always get a fresh check.
    if (cache_enabled_ && e.has_result && e.result_comm == comm)
        return e.protected_result;

    const bool result = is_protected_uncached(pid, comm);
    if (cache_enabled_) {
        e.result_comm = comm;
        e.protected_result = result;
        e.has_result = true;
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// is_protected_any — returns true if ANY pid in the list is protected
// Used by enforcement paths that operate on whole workloads
// ─────────────────────────────────────────────────────────────────────────────
bool ProtectedRegistry::is_protected_any(const std::vector<pid_t>& pids) const {
    for (pid_t pid : pids) {
        // Prefer the comm captured from this tick's /proc stat snapshot. Only
        // fall back to a fresh read_comm() for callers outside the daemon.
        std::string comm;
        {
            std::lock_guard<std::mutex> lk(mtx_);
            auto it = cache_enabled_ ? tick_cache_.find(pid) : tick_cache_.end();
            if (it != tick_cache_.end() && !it->second.observed_comm.empty())
                comm = it->second.observed_comm;
        }
        if (comm.empty()) comm = read_comm(pid);
        if (is_protected(pid, comm)) return true;
    }
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// is_collateral_protected — secondary tier for browsers.
//
// Applies the SAME name+exe cross-check as is_protected(); the difference is
// purely which callers consult it. A comm match with a mismatched exe is
// treated as a spoof attempt and denied, for consistency with the hard tier.
// ─────────────────────────────────────────────────────────────────────────────
bool ProtectedRegistry::is_collateral_protected(pid_t pid,
                                                const std::string& comm) const {
    if (browser_names().count(comm)) {
        if (exe_is_browser(pid)) return true;
        std::cerr << "[Collateral] comm='" << comm << "' pid=" << pid
                  << " matched browser name but exe is not a browser — DENIED\n";
        return false;
    }
    // exe-only match catches the renderer children, whose comm varies by
    // browser version but whose exe still resolves to the browser binary.
    return exe_is_browser(pid);
}

bool ProtectedRegistry::is_collateral_protected_any(
    const std::vector<pid_t>& pids) const {
    for (pid_t pid : pids) {
        if (is_protected(pid, read_comm(pid))) return true;
        if (is_collateral_protected(pid, read_comm(pid))) return true;
    }
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// register_pid — explicit protection (THM self-registers at startup)
// ─────────────────────────────────────────────────────────────────────────────
void ProtectedRegistry::register_pid(pid_t pid, const std::string& reason) {
    std::lock_guard<std::mutex> lk(mtx_);
    explicit_pids_[pid] = reason;
    std::cout << "[Protected] Registered PID " << pid << " (" << reason << ")\n";
}

void ProtectedRegistry::unregister_pid(pid_t pid) {
    std::lock_guard<std::mutex> lk(mtx_);
    explicit_pids_.erase(pid);
}

// ─────────────────────────────────────────────────────────────────────────────
// bootstrap_from_systemd
// Scans /proc for known Titan service unit executables and pre-populates the
// explicit PID registry so that the first policy tick after startup doesn't
// accidentally touch a Titan service before its comm name is recognised.
// ─────────────────────────────────────────────────────────────────────────────
void ProtectedRegistry::bootstrap_from_systemd() {
    std::cout << "[Protected] Bootstrapping protected PID registry from /proc...\n";
    int count = 0;

    try {
        for (const auto& entry : fs::directory_iterator("/proc")) {
            if (!entry.is_directory()) continue;
            const std::string d = entry.path().filename().string();
            if (!std::all_of(d.begin(), d.end(), ::isdigit)) continue;

            pid_t pid = 0;
            try { pid = static_cast<pid_t>(std::stoi(d)); } catch (...) { continue; }
            if (pid <= 1) continue;

            // Read comm
            std::string comm;
            {
                std::ifstream stat_f("/proc/" + d + "/stat");
                std::string token;
                if (stat_f >> token && stat_f >> token &&
                    token.size() >= 2 && token.front() == '(' && token.back() == ')')
                    comm = token.substr(1, token.size() - 2);
            }

            // If name OR exe matches protected sets, register explicitly
            bool name_match = protected_names().count(comm) > 0;
            bool exe_match  = exe_is_protected(pid);

            if (name_match || exe_match) {
                std::string reason = name_match
                    ? "bootstrap:name=" + comm
                    : "bootstrap:exe";
                // Bypass the mutex since we're called before other threads start
                explicit_pids_[pid] = reason;
                std::cout << "[Protected] Bootstrap: PID " << pid
                          << " (" << comm << ") — " << reason << "\n";
                ++count;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "[Protected] Bootstrap scan error: " << e.what() << "\n";
    }

    std::cout << "[Protected] Bootstrap complete: " << count
              << " protected process(es) registered.\n";
}

} // namespace thm
