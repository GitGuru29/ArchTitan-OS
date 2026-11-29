/*
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Titan Hardware Manager (THM) v3
 * Core Kernel Daemon & Resource Enforcement Plane
 *
 * Copyright (C) 2026 ArchTitan OS Project
 */

// =============================================================================
// titan-hwm-v3/ipc/workspace_monitor.hpp
// Phase 8 — Workspace Transition Engine + Hardware Policy
//
// Monitors Hyprland IPC for workspace/window events.
// Feeds WorkspaceState changes into the policy tick loop.
// Also computes the CPU governor policy from aggregate system demand.
// =============================================================================
#pragma once

#include "../core/types.hpp"

#include <functional>
#include <string>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>

namespace thm {

// ─────────────────────────────────────────────────────────────────────────────
// GovernorPolicy — what the CPU governor should be set to
// Derived from aggregate demand across ALL workspaces + latency requirements,
// NOT from the type of the focused workspace (user-approved correction).
// ─────────────────────────────────────────────────────────────────────────────
enum class GovernorHint {
    POWERSAVE,      // all idle, no builds, no active user input
    SCHEDUTIL,      // default — let kernel autoscale
    PERFORMANCE,    // any build executing OR latency-sensitive workload active
};

// Translate a hint into a governor name that the kernel actually offers.
// `available` is the verbatim contents of scaling_available_governors.
// Exposed for tests: intel_pstate exposes "performance powersave" only, so the
// old unconditional "schedutil" write failed EINVAL and governor management was
// a silent no-op on most modern laptops.
std::string choose_scaling_governor(GovernorHint hint,
                                    const std::string& available);

// Translate a hint into an energy_performance_preference (intel_pstate/amd-pstate
// HWP). Returns "" when the desired preference is not available.
std::string choose_energy_preference(GovernorHint hint,
                                     const std::string& available);

// Callback type for workspace events
using WorkspaceCallback = std::function<void(int workspace_id, bool is_focused)>;
using WindowCallback    = std::function<void(int workspace_id,
                                              const std::string& window_class,
                                              const std::string& window_title)>;

// Pure binding evidence for Hyprland's active window. Title is stored only
// after the window CLASS matches the process identity — a headless compiler
// whose source file appears in a focused editor title must not inherit that
// editor's foreground context. No compositor fork or new context source.
bool window_context_matches(const std::string& window_class,
                            const std::string& comm,
                            const std::string& exe,
                            const std::string& cmdline);

// Store the matched class/title on the workload root. An empty or mismatched
// state leaves existing evidence intact (IPC gaps must not strip a binding).
void bind_window_context(Workload& workload,
                         const WorkspaceState* ws,
                         const ProcessNode* root);

// ─────────────────────────────────────────────────────────────────────────────
// WorkspaceMonitor — Hyprland IPC socket listener
// ─────────────────────────────────────────────────────────────────────────────
class WorkspaceMonitor {
public:
    // Set callbacks before calling start()
    void on_workspace_change(WorkspaceCallback cb)  { ws_cb_  = std::move(cb); }
    void on_window_change(WindowCallback cb)        { win_cb_ = std::move(cb); }

    // Start the IPC listener thread. Non-blocking; runs in background.
    //
    // The thread owns Hyprland socket discovery AND reconnection: if the
    // compositor is not up yet (THM is a system service that can start before
    // the SDDM autologin session creates Hyprland's socket), or if it exits or
    // restarts later, the thread keeps retrying until stop(). It therefore
    // returns true whenever the thread was launched, regardless of whether a
    // Hyprland instance exists yet; use connected() to query the live state.
    bool start();

    // True while the listener holds an open connection to a Hyprland socket.
    bool connected() const { return connected_.load(); }

    // Stop the listener thread (call from destructor or shutdown).
    void stop();

    // ── State queries ────────────────────────────────────────────────────────
    int  focused_workspace() const { return focused_ws_.load(); }

    // ── User presence ────────────────────────────────────────────────────────
    // Best-effort "is anyone at the machine" signal for the unattended-build
    // auto-lift. Hyprland exposes no keystroke events, so this tracks the user-
    // driven compositor events (workspace / focus / window open-close-move /
    // fullscreen). Conservative on IPC loss: if Hyprland was ever connected and
    // the socket drops, assume the user is PRESENT. Headless hosts that never had
    // a compositor are different: with no active graphical session there is no
    // one to protect, so an unattended build is allowed to use every core.
    void      mark_activity();
    long long seconds_since_last_activity() const;
    bool      user_unattended(long idle_threshold_s) const;

    // Get current WorkspaceState map (thread-safe snapshot)
    std::unordered_map<int, WorkspaceState> snapshot_workspaces() const;

    // Update visibility info from hyprctl workspaces (called during tick)
    void refresh_visibility();

    // ── Governor hint ────────────────────────────────────────────────────────
    // Compute from aggregate system demand. Called each tick.
    // `current` is the hint currently applied; it selects the hysteresis band so
    // the governor cannot flap when demand and pressure sit on a boundary.
    //
    // `pressure` is the MEMORY channel (HC-CPU-1). `cpu_pressure` is the CPU
    // channel: when the CPU is contended (>= MODERATE) and a foreground workload
    // is actively executing, the governor is boosted to PERFORMANCE so the
    // foreground gets full clocks, unless the machine is thermally constrained
    // or memory is HIGH/CRITICAL (a cooler, lower-clocked machine wins there).
    static GovernorHint compute_governor(
        const std::unordered_map<uint32_t, Workload>& workloads,
        PressureLevel pressure,
        GovernorHint current = GovernorHint::SCHEDUTIL,
        PressureLevel cpu_pressure = PressureLevel::NORMAL,
        bool thermally_constrained = false);

    // Apply governor hint to every online CPU's cpufreq policy.
    //
    // The kernel does not necessarily expose the governor THM would like to
    // name: intel_pstate/amd-pstate systems, for example, offer only
    // "performance" and "powersave" (no schedutil). The target is therefore
    // chosen from each CPU's `scaling_available_governors`, and the matching
    // `energy_performance_preference` is programmed where the platform supports
    // it. Returns the governor actually applied ("" if no cpufreq driver), which
    // the telemetry snapshot publishes instead of the abstract hint.
    static std::string apply_governor(GovernorHint hint);

    ~WorkspaceMonitor() { stop(); }

private:
    WorkspaceCallback ws_cb_;
    WindowCallback    win_cb_;

    std::atomic<int>  focused_ws_{1};
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
    // Distinguish "Hyprland IPC never existed" (headless QEMU/CI/server) from
    // "IPC was up and dropped" (compositor glitch: assume the user is present).
    std::atomic<bool> ever_connected_{false};
    std::thread       listener_thread_;

    // steady_clock milliseconds of the last user-driven compositor event.
    std::atomic<long long> last_activity_ms_{0};

    mutable std::mutex ws_mtx_;
    std::unordered_map<int, WorkspaceState> workspaces_;

    // Resolved Hyprland IPC endpoint (re-discovered on every connect attempt).
    // The daemon runs as a root system service, so the session's
    // XDG_RUNTIME_DIR / HYPRLAND_INSTANCE_SIGNATURE are usually absent; we
    // discover the active instance under /run/user/<uid>/hypr/<instance>/.
    //
    // Written by the listener thread, read by refresh_visibility() on the tick
    // thread — always access under conn_mtx_.
    mutable std::mutex conn_mtx_;
    std::string hypr_runtime_dir_;
    std::string hypr_instance_sig_;

    // IPC socket path discovery. Returns "" if no live instance is found and,
    // on success, publishes the runtime dir / signature under conn_mtx_.
    std::string discover_socket_path();

    // Thread entry: discover → connect → stream, retrying until stop().
    void listen_loop();

    // Connect to `path` and stream events until the peer closes or stop().
    // Returns true if a connection was established (even if later lost).
    bool listen_once(const std::string& path);

    // Sleep up to `ms`, waking early (<=100ms latency) once stop() is called.
    void sleep_while_running(int ms);

    // Parse Hyprland IPC event lines
    void handle_event(const std::string& line);
};

} // namespace thm
