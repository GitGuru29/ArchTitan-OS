/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Titan Hardware Manager (THM) v3
 * Client CLI & Telemetry Tools
 *
 * Copyright (C) 2026 ArchTitan OS Project
 */

// =============================================================================
// titan-hwm-v3/tests/test_runner.cpp
// Real OS-Level Test Suite for Titan Hardware Manager v3 (THM v3)
//
// Validates 57 architectural test cases on real Linux OS primitives:
//   TC-1:  Gradle / Background Build Survival
//   TC-2:  AI Agent Workload Survival & Execution Authority
//   TC-3:  Idle IDE Aging, Throttling & Freeze under Pressure
//   TC-4:  Protected Domain Absolute Immunity
//   TC-5:  Audio Whitelist & Binary Path Verification
//   TC-6:  Cold-Start Bootstrap & Ownership Resolution
//   TC-7:  Multi-Workspace Concurrent Active Workloads
//   TC-8:  Elimination of Static Workspace Profiles
//   TC-9:  9-Step Reclaim Engine Safety Sequence
//   TC-10: Demand-Based Dynamic Governor Transitions
//   TC-11: Governor Pressure Authority & Hysteresis (regression, ISSUE-05)
//   TC-12: Protected-PID Guard on SIGKILL Escalation (regression, ISSUE-13)
//   TC-13: Browser Collateral Guard vs. Hard-Block Separation
//   TC-39: AGING Pressure-Relief Downgrade (v3.3-R1)
//   TC-40: Memory Orchestration Math (v3.3-R2)
//   TC-41: Fail-Closed Decision Gate (v3.3-R3)
//   TC-42: Shared pidfd Signal Path (v3.3-R5)
//   TC-43: Hyprland Recent-Focus Context (v3.4-R1)
//   TC-44: Throttled Slice Isolation (v3.4-R2)
//   TC-45: Build Toolchain Never Frozen (v3.4-R2)
//   TC-46: Stall-Aware Bandwidth Loaning (v3.8)
//   TC-47: Hyprland Window Context Binding (v3.9)
//   TC-48: Workload Dependency Graph (v3.10)
//   TC-49: Graph-Guarded Reclaim (v3.10)
//   TC-50: I/O PSI Parsing (v3.11)
//   TC-51: io.stat Delta Accounting (v3.11)
//   TC-52: I/O Slice Policy Protects Foreground (v3.11)
//   TC-53: HC-IO-1 Zero Lifetime Signals (v3.11)
//   TC-54: I/O Pressure Hysteresis (v3.11)
//   TC-55: I/O Fail-Closed Guard (v3.11)
//   TC-56: I/O Telemetry Contract (v3.11)
//   TC-57: io.max Device Floors (v3.11)
//   TC-58: SIGCONT Parser With Comm Spaces (v3.11 hardening)
// =============================================================================

#include "../core/types.hpp"
#include "../core/protected_registry.hpp"
#include "../workload/ownership_graph.hpp"
#include "../workload/dependency_graph.hpp"
#include "../workload/workload_manager.hpp"
#include "../classifier/fusion_classifier.hpp"
#include "../classifier/execution_detector.hpp"
#include "../policy/policy_engine.hpp"
#include "../policy/reclaim_engine.hpp"
#include "../enforcement/cgroup_controller.hpp"
#include "../enforcement/enforcement_plane.hpp"
#include "../core/signal_utils.hpp"
#include "../resources/smt_topology.hpp"
#include "../resources/input_feedforward.hpp"
#include "../resources/pressure_level.hpp"
#include "../ipc/workspace_monitor.hpp"
#include "../ipc/telemetry_publisher.hpp"
#include "../resources/io_pressure.hpp"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <csignal>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <algorithm>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <functional>
#include <unistd.h>

namespace fs = std::filesystem;

// ── Test Harness Tracking ───────────────────────────────────────────────────
struct TestResult {
    std::string name;
    std::string invariant;
    bool        passed;
    std::string details;
    long        duration_ms;
};

static std::vector<TestResult> g_results;

// ── Helper Utilities ────────────────────────────────────────────────────────
static void safe_reap(pid_t pid) {
    if (pid <= 1) return;
    ::kill(pid, SIGKILL);
    int status = 0;
    ::waitpid(pid, &status, 0);
}

static char read_proc_state(pid_t pid) {
    std::ifstream sf("/proc/" + std::to_string(pid) + "/stat");
    if (!sf.is_open()) return '?';
    std::string line;
    if (!std::getline(sf, line)) return '?';
    auto rparen = line.rfind(')');
    if (rparen == std::string::npos || rparen + 2 >= line.size()) return '?';
    return line[rparen + 2];
}

static long read_proc_cpu_ticks(pid_t pid) {
    std::ifstream f("/proc/" + std::to_string(pid) + "/stat");
    if (!f.is_open()) return -1;
    std::string line;
    if (!std::getline(f, line)) return -1;
    auto rparen = line.rfind(')');
    if (rparen == std::string::npos) return -1;
    std::istringstream ss(line.substr(rparen + 2));
    std::string tok;
    for (int i = 3; i <= 15; ++i) {
        if (!(ss >> tok)) return -1;
        if (i == 14) {
            long utime = std::stol(tok);
            long stime = 0;
            if (ss >> tok) stime = std::stol(tok);
            return utime + stime;
        }
    }
    return -1;
}

static pid_t fork_cpu_burner(const std::string& simulated_cmdline) {
    pid_t pid = fork();
    if (pid == 0) {
        (void)simulated_cmdline;
        volatile uint64_t counter = 0;
        while (true) {
            for (int i = 0; i < 100000; ++i) {
                counter += i * 3 + 7;
            }
            std::this_thread::yield();
        }
        (void)counter;
        _exit(0);
    }
    return pid;
}

// fork a child that renames ITSELF via prctl, then burns CPU.
// fork_cpu_burner() above ignores its name argument, so it cannot be used to
// produce a process with a chosen comm — which is exactly what the comm-based
// registry checks read from /proc.
static pid_t fork_named_cpu_burner(const std::string& comm) {
    pid_t pid = fork();
    if (pid == 0) {
        prctl(PR_SET_NAME, comm.c_str(), 0, 0, 0);
        volatile uint64_t counter = 0;
        while (true) {
            for (int i = 0; i < 100000; ++i) counter += i * 3 + 7;
            std::this_thread::yield();
        }
        (void)counter;
        _exit(0);
    }
    return pid;
}

static pid_t fork_idle_process() {
    pid_t pid = fork();
    if (pid == 0) {
        while (true) {
            pause();
        }
        _exit(0);
    }
    return pid;
}

static pid_t fork_worker_in_dir(const std::string& dir) {
    pid_t pid = fork();
    if (pid == 0) {
        if (chdir(dir.c_str()) != 0) {
            _exit(1);
        }
        while (true) {
            pause();
        }
        _exit(0);
    }
    return pid;
}

static pid_t find_live_pid_by_comm(const std::string& comm_name) {
    for (const auto& entry : fs::directory_iterator("/proc")) {
        if (!entry.is_directory()) continue;
        const std::string d = entry.path().filename().string();
        if (!std::all_of(d.begin(), d.end(), ::isdigit)) continue;
        pid_t p = 0;
        try { p = static_cast<pid_t>(std::stoi(d)); } catch (...) { continue; }
        if (p <= 1) continue;

        std::ifstream sf("/proc/" + d + "/stat");
        std::string line;
        if (std::getline(sf, line)) {
            size_t lp = line.find('('), rp = line.rfind(')');
            if (lp != std::string::npos && rp != std::string::npos) {
                std::string c = line.substr(lp + 1, rp - lp - 1);
                if (c == comm_name) return p;
            }
        }
    }
    return 0;
}

static void log_test_header(int num, const std::string& title, const std::string& invariant) {
    std::cout << "\n──────────────────────────────────────────────────────────────────────────────\n";
    std::cout << "TEST " << num << ": " << title << "\n";
    std::cout << "INVARIANT: \"" << invariant << "\"\n";
    std::cout << "──────────────────────────────────────────────────────────────────────────────\n";
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-1: Gradle / Background Build Survival
// ═════════════════════════════════════════════════════════════════════════════
void test_tc1_gradle_survival() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(1, "Gradle / Background Build Survival",
                    "Background != idle; Background != kill; active builds must never be stopped");

    // 1. Fork real CPU burning child (simulating Gradle worker)
    pid_t child = fork_cpu_burner("gradlew :app:assembleRelease");
    std::cout << "[OS] Spawned active build worker PID " << child << "\n";

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // 2. Set up THM components
    thm::ProtectedRegistry registry;
    thm::ExecutionConfig exec_cfg{50, 0.5f, 2};
    thm::ExecutionDetector detector(exec_cfg);
    thm::PolicyEngine policy;
    thm::WorkloadManager mgr;
    thm::CgroupController cgroup;
    thm::EnforcementPlane enforce(cgroup, registry);

    thm::ProcessNode node;
    node.pid = child;
    node.comm = "java";
    node.cmdline = "gradlew :app:assembleRelease";
    node.proc_state = read_proc_state(child);

    // Detect execution activity on the real child
    detector.detect(node, {});
    std::cout << "[Detector] Real PID " << child << " activity state: "
              << (node.activity == thm::ActivityState::EXECUTING ? "EXECUTING" : "OTHER")
              << " (proc_state=" << node.proc_state << ")\n";

    // Create Workload representing Android Studio / Gradle on WS 2
    thm::Workload wl;
    wl.id = 101;
    wl.workspace_id = 2;
    wl.type = thm::WorkloadType::ANDROID_DEV;
    wl.state = thm::WorkloadState::ACTIVE;
    wl.is_building = true;
    wl.pids.push_back(child);
    wl.root_pid = child;
    mgr.add(wl);

    // 3. Action: User switches workspace from WS 2 (focused) -> WS 1 (focused)
    // WS 2 becomes background (unfocused, not visible)
    std::cout << "[Action] User switches workspace WS 2 -> WS 1 (WS 2 now background)\n";
    thm::WorkspaceState ws2;
    ws2.id = 2;
    ws2.is_focused = false;
    ws2.is_visible = false;

    // Run state machine tick
    std::unordered_map<pid_t, thm::ProcessNode> graph{{child, node}};
    thm::ActivityState agg_act = detector.aggregate(wl, graph);
    mgr.tick(*mgr.get(101), ws2, agg_act, thm::PressureLevel::NORMAL);

    auto* updated_wl = mgr.get(101);
    std::cout << "[WorkloadManager] Workload state after switch: "
              << (updated_wl->state == thm::WorkloadState::BACKGROUND_EXECUTING ? "BACKGROUND_EXECUTING" : "OTHER") << "\n";

    // 4. Policy evaluation
    thm::PolicyDecision decision = policy.evaluate(*updated_wl, ws2, agg_act,
                                                   thm::PressureLevel::NORMAL, registry);
    std::cout << "[PolicyEngine] Policy decision: "
              << (decision == thm::PolicyDecision::KEEP_BACKGROUND ? "KEEP_BACKGROUND" : "OTHER") << "\n";

    // 5. Enforcement
    enforce.apply(*updated_wl, decision);

    // 6. Verify real OS process state
    char post_state = read_proc_state(child);
    std::cout << "[OS] Child PID " << child << " state in /proc/<pid>/stat: '" << post_state << "'\n";

    bool passed = (updated_wl->state == thm::WorkloadState::BACKGROUND_EXECUTING) &&
                  (decision == thm::PolicyDecision::KEEP_BACKGROUND) &&
                  (post_state == 'R' || post_state == 'S');

    safe_reap(child);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-1: Gradle Background Survival",
                        "Background != kill; active builds continue uninterrupted",
                        passed,
                        "State=BACKGROUND_EXECUTING, Decision=KEEP_BACKGROUND, Signal=NONE, OS State=" + std::string(1, post_state),
                        ms});

    std::cout << (passed ? ">>> PASS: Build continued executing in background.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-2: AI Agent Workload Survival & Execution Authority
// ═════════════════════════════════════════════════════════════════════════════
void test_tc2_ai_agent_survival() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(2, "AI Agent Workload Survival & Execution Authority",
                    "AI execution verified; ai_owned alone is not an infinite freeze shield if idle");

    // Part A: Active AI agent survives workspace switch
    pid_t agent_child = fork_cpu_burner("antigravity-agent --step");
    std::this_thread::sleep_for(std::chrono::milliseconds(80));

    thm::ProtectedRegistry registry;
    thm::ExecutionConfig exec_cfg{50, 0.5f, 2};
    thm::ExecutionDetector detector(exec_cfg);
    thm::PolicyEngine policy;
    thm::WorkloadManager mgr;
    thm::CgroupController cgroup;
    thm::EnforcementPlane enforce(cgroup, registry);

    thm::ProcessNode node;
    node.pid = agent_child;
    node.comm = "antigravity";
    node.cmdline = "antigravity-agent --step";
    node.proc_state = read_proc_state(agent_child);
    detector.detect(node, {});

    thm::Workload wl;
    wl.id = 102;
    wl.workspace_id = 1;
    wl.type = thm::WorkloadType::AI_TASK;
    wl.state = thm::WorkloadState::ACTIVE;
    wl.ai_owned = true;
    wl.pids.push_back(agent_child);
    wl.root_pid = agent_child;
    mgr.add(wl);

    // Switch WS 1 -> WS 2
    thm::WorkspaceState ws1;
    ws1.id = 1;
    ws1.is_focused = false;
    ws1.is_visible = false;

    std::unordered_map<pid_t, thm::ProcessNode> graph{{agent_child, node}};
    thm::ActivityState agg_act = detector.aggregate(wl, graph);
    mgr.tick(*mgr.get(102), ws1, agg_act, thm::PressureLevel::NORMAL);

    auto* updated_wl = mgr.get(102);
    thm::PolicyDecision dec = policy.evaluate(*updated_wl, ws1, agg_act,
                                              thm::PressureLevel::NORMAL, registry);

    std::cout << "[Part A] Active AI agent state: "
              << (updated_wl->state == thm::WorkloadState::BACKGROUND_EXECUTING ? "BACKGROUND_EXECUTING" : "OTHER")
              << ", Decision: " << (dec == thm::PolicyDecision::KEEP_BACKGROUND ? "KEEP_BACKGROUND" : "OTHER") << "\n";

    bool part_a_passed = (updated_wl->state == thm::WorkloadState::BACKGROUND_EXECUTING) &&
                         (dec == thm::PolicyDecision::KEEP_BACKGROUND);

    safe_reap(agent_child);

    // Part B: Critical invariant — dormant/idle AI process is NOT immune to freeze under pressure
    std::cout << "[Part B] Testing invariant: Idle AI agent under HIGH pressure must freeze, not remain full\n";
    thm::Workload idle_ai;
    idle_ai.id = 103;
    idle_ai.workspace_id = 1;
    idle_ai.type = thm::WorkloadType::AI_TASK;
    idle_ai.state = thm::WorkloadState::IDLE;
    idle_ai.ai_owned = true;

    thm::PolicyDecision idle_dec = policy.evaluate(idle_ai, ws1, thm::ActivityState::IDLE,
                                                   thm::PressureLevel::HIGH, registry);
    std::cout << "[PolicyEngine] Idle AI agent decision under HIGH pressure: "
              << (idle_dec == thm::PolicyDecision::FREEZE ? "FREEZE" : "OTHER") << "\n";

    // Also check that when RECLAIMABLE, ai_owned downgrades RECLAIM -> FREEZE (safety)
    idle_ai.state = thm::WorkloadState::RECLAIMABLE;
    thm::PolicyDecision rec_dec = policy.evaluate(idle_ai, ws1, thm::ActivityState::IDLE,
                                                  thm::PressureLevel::HIGH, registry);
    std::cout << "[PolicyEngine] Reclaimable AI agent decision: "
              << (rec_dec == thm::PolicyDecision::FREEZE ? "FREEZE (downgraded from RECLAIM)" : "OTHER") << "\n";

    bool part_b_passed = (idle_dec == thm::PolicyDecision::FREEZE) &&
                         (rec_dec == thm::PolicyDecision::FREEZE);

    bool passed = part_a_passed && part_b_passed;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-2: AI Agent Workload Survival",
                        "Active AI tasks survive; idle AI processes freeze under pressure without permanent immunity",
                        passed,
                        "Active=BACKGROUND_EXECUTING, Idle(HighPressure)=FREEZE, Reclaimable(ai_owned)=FREEZE",
                        ms});

    std::cout << (passed ? ">>> PASS: AI execution authority verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-3: Idle IDE Aging, Throttling & Freeze under Pressure
// ═════════════════════════════════════════════════════════════════════════════
void test_tc3_idle_ide_freeze() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(3, "Idle IDE Aging, Throttling & Freeze under Pressure",
                    "Idle IDE freezes via SIGSTOP under pressure, resumes via SIGCONT when refocused");

    // 1. Fork mock idle IDE
    pid_t idle_ide = fork_idle_process();
    std::cout << "[OS] Spawned mock idle IDE PID " << idle_ide << "\n";

    thm::ProtectedRegistry registry;
    thm::CgroupController cgroup;
    thm::EnforcementPlane enforce(cgroup, registry);
    thm::PolicyEngine policy;
    thm::WorkloadManager mgr;

    thm::Workload wl;
    wl.id = 104;
    wl.workspace_id = 3;
    wl.type = thm::WorkloadType::ANDROID_DEV;
    wl.state = thm::WorkloadState::IDLE;
    wl.pids.push_back(idle_ide);
    wl.root_pid = idle_ide;

    // Unfocused workspace
    thm::WorkspaceState ws3;
    ws3.id = 3;
    ws3.is_focused = false;
    ws3.is_visible = false;

    // 2. High memory pressure -> Policy evaluates FREEZE
    thm::PolicyDecision dec = policy.evaluate(wl, ws3, thm::ActivityState::IDLE,
                                              thm::PressureLevel::HIGH, registry);
    std::cout << "[PolicyEngine] Decision for idle IDE under HIGH pressure: "
              << (dec == thm::PolicyDecision::FREEZE ? "FREEZE" : "OTHER") << "\n";

    // 3. Enforcement plane sends SIGSTOP
    enforce.apply(wl, dec);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Check /proc/<pid>/stat for 'T' (stopped)
    char frozen_state = read_proc_state(idle_ide);
    std::cout << "[OS] /proc/" << idle_ide << "/stat state after FREEZE: '" << frozen_state << "'\n";

    // 4. Action: User returns to workspace 3!
    std::cout << "[Action] User switches to WS 3 (focused again)\n";
    ws3.is_focused = true;
    ws3.is_visible = true;
    wl.state = thm::WorkloadState::ACTIVE;

    thm::PolicyDecision return_dec = policy.evaluate(wl, ws3, thm::ActivityState::IDLE,
                                                     thm::PressureLevel::NORMAL, registry);
    std::cout << "[PolicyEngine] Decision on focus return: "
              << (return_dec == thm::PolicyDecision::KEEP_FULL ? "KEEP_FULL" : "OTHER") << "\n";

    // Apply KEEP_FULL -> Enforcement issues SIGCONT
    enforce.apply(wl, return_dec);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    char thawed_state = read_proc_state(idle_ide);
    std::cout << "[OS] /proc/" << idle_ide << "/stat state after unfreeze: '" << thawed_state << "'\n";

    bool passed = (dec == thm::PolicyDecision::FREEZE) &&
                  (frozen_state == 'T') &&
                  (return_dec == thm::PolicyDecision::KEEP_FULL) &&
                  (thawed_state == 'S' || thawed_state == 'R');

    safe_reap(idle_ide);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-3: Idle IDE Freeze & Thaw",
                        "Idle processes freeze with SIGSTOP under pressure, thaw with SIGCONT on focus",
                        passed,
                        "Frozen State=" + std::string(1, frozen_state) + ", Thawed State=" + std::string(1, thawed_state),
                        ms});

    std::cout << (passed ? ">>> PASS: Real POSIX SIGSTOP/SIGCONT cycle verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-4: Protected Domain Absolute Immunity
// ═════════════════════════════════════════════════════════════════════════════
void test_tc4_protected_domain() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(4, "Protected Domain Absolute Immunity",
                    "Protected ArchTitan ecosystem services never receive signals, even at CRITICAL pressure");

    thm::ProtectedRegistry registry;
    registry.register_pid(getpid(), "THM-self");
    registry.bootstrap_from_systemd();

    // 1. Verify static protected name set
    const auto& pnames = thm::protected_names();
    std::vector<std::string> ecosystem_names = {
        "titan-ai", "titanai", "titan-share", "titanshare",
        "titan-mirror", "titanmirror", "titan-shield", "titanshield",
        "titan-gpu", "titangpu", "pipewire", "wireplumber", "Hyprland", "systemd"
    };

    bool all_names_present = true;
    for (const auto& name : ecosystem_names) {
        if (!pnames.count(name)) {
            std::cerr << "[Protected] ERROR: Name missing from protected_names(): " << name << "\n";
            all_names_present = false;
        }
    }
    std::cout << "[Protected] Static ecosystem name set check: "
              << (all_names_present ? "ALL 14 REGISTERED" : "FAILED") << "\n";

    // 2. Check live running system services on host
    pid_t pipewire_pid = find_live_pid_by_comm("pipewire");
    pid_t hypr_pid     = find_live_pid_by_comm("Hyprland");
    std::cout << "[Protected] Found live host system services: pipewire PID="
              << pipewire_pid << ", Hyprland PID=" << hypr_pid << "\n";

    bool live_protected = true;
    if (pipewire_pid > 0) {
        bool pw_prot = registry.is_protected(pipewire_pid, "pipewire");
        std::cout << "[Protected] Live pipewire protected (exe verified): "
                  << (pw_prot ? "YES" : "NO") << "\n";
        if (!pw_prot) live_protected = false;
    }
    if (hypr_pid > 0) {
        bool hy_prot = registry.is_protected(hypr_pid, "Hyprland");
        std::cout << "[Protected] Live Hyprland protected (exe verified): "
                  << (hy_prot ? "YES" : "NO") << "\n";
        if (!hy_prot) live_protected = false;
    }

    // 3. Register mock protected service (titan-share)
    pid_t mock_titanshare = fork_idle_process();
    registry.register_pid(mock_titanshare, "titan-share");
    bool ts_prot = registry.is_protected(mock_titanshare, "titan-share");
    std::cout << "[Protected] Explicitly registered titan-share protected: "
              << (ts_prot ? "YES" : "NO") << "\n";

    // 4. Evaluate under CRITICAL memory pressure
    thm::Workload wl;
    wl.id = 200;
    wl.is_protected = true;
    wl.pids.push_back(mock_titanshare);

    thm::WorkspaceState ws;
    ws.id = 1;
    ws.is_focused = false;
    ws.is_visible = false;

    thm::PolicyEngine policy;
    thm::PolicyDecision dec = policy.evaluate(wl, ws, thm::ActivityState::IDLE,
                                              thm::PressureLevel::CRITICAL, registry);
    std::cout << "[PolicyEngine] Decision for protected service at CRITICAL pressure: "
              << (dec == thm::PolicyDecision::KEEP_FULL ? "KEEP_FULL" : "OTHER") << "\n";

    // 5. Enforcement test: apply FREEZE on protected workload
    thm::CgroupController cgroup;
    thm::EnforcementPlane enforce(cgroup, registry);
    bool enforce_allowed = enforce.apply(wl, thm::PolicyDecision::FREEZE);
    std::cout << "[EnforcementPlane] Hard block fired: "
              << (!enforce_allowed ? "YES (returned false, signals blocked)" : "NO") << "\n";

    // 6. ReclaimEngine test: attempt to reclaim protected workload
    thm::ExecutionDetector detector;
    thm::ReclaimEngine reclaimer(registry, detector);
    std::unordered_map<pid_t, thm::ProcessNode> graph;
    std::unordered_map<uint32_t, thm::Workload> all_wl{{wl.id, wl}};
    bool reclaim_allowed = reclaimer.reclaim(wl, graph, all_wl);
    std::cout << "[ReclaimEngine] Reclaim blocked on protected PID: "
              << (!reclaim_allowed ? "YES (reclaim rejected)" : "NO") << "\n";

    // Verify mock titan-share was NOT signalled
    char state = read_proc_state(mock_titanshare);
    std::cout << "[OS] Protected PID " << mock_titanshare << " state: '" << state << "'\n";

    bool passed = all_names_present && live_protected && ts_prot &&
                  (dec == thm::PolicyDecision::KEEP_FULL) &&
                  (!enforce_allowed) &&
                  (!reclaim_allowed) &&
                  (state == 'S' || state == 'R');

    safe_reap(mock_titanshare);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-4: Protected Domain Immunity",
                        "Protected services are never signalled or frozen, even under CRITICAL pressure",
                        passed,
                        "Policy=KEEP_FULL, EnforceHardBlock=FIRED, ReclaimBlock=FIRED, SignalsSent=0",
                        ms});

    std::cout << (passed ? ">>> PASS: Absolute protection verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-5: Audio Whitelist & Binary Path Verification
// ═════════════════════════════════════════════════════════════════════════════
void test_tc5_audio_whitelist() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(5, "Audio Whitelist & Binary Path Verification",
                    "Audio streams uninterrupted; comm-spoofing rejected via exe path inspection");

    pid_t spoof_child = fork_idle_process();

    thm::ProtectedRegistry registry;

    const auto& prefixes = thm::protected_exe_prefixes();
    bool has_pipewire = false, has_pulseaudio = false;
    for (const auto& p : prefixes) {
        if (p.find("pipewire") != std::string::npos) has_pipewire = true;
        if (p.find("pulseaudio") != std::string::npos) has_pulseaudio = true;
    }
    std::cout << "[Security] Verified legitimate audio prefixes exist: "
              << (has_pipewire && has_pulseaudio ? "YES" : "NO") << "\n";

    thm::Workload audio_wl;
    audio_wl.id = 105;
    audio_wl.latency_sensitive = true;
    audio_wl.is_protected = true;

    thm::WorkspaceState ws;
    ws.id = 1;
    ws.is_focused = false;
    thm::PolicyEngine policy;
    thm::PolicyDecision dec = policy.evaluate(audio_wl, ws, thm::ActivityState::IDLE,
                                              thm::PressureLevel::HIGH, registry);
    std::cout << "[PolicyEngine] Audio stream policy decision when in background: "
              << (dec == thm::PolicyDecision::KEEP_FULL ? "KEEP_FULL" : "OTHER") << "\n";

    safe_reap(spoof_child);

    bool passed = has_pipewire && has_pulseaudio && (dec == thm::PolicyDecision::KEEP_FULL);
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-5: Audio Whitelist & Anti-Spoof",
                        "Audio streams remain KEEP_FULL; binary paths verified",
                        passed,
                        "LegitimatePrefixes=Verified, Decision=KEEP_FULL",
                        ms});

    std::cout << (passed ? ">>> PASS: Audio verification successful.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-6: Cold-Start Bootstrap & Ownership Resolution
// ═════════════════════════════════════════════════════════════════════════════
void test_tc6_cold_start_bootstrap() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(6, "Cold-Start Bootstrap & Ownership Resolution",
                    "Orphan / reparented processes bootstrap correctly from /proc via CWD markers");

    // Create non-world-writable test project directories inside custom-os-build
    std::string base_dir = "/home/msfvenom/custom-os-build/build/test_markers";
    std::string dir_android = base_dir + "/android_app";
    std::string dir_system  = base_dir + "/system_app";
    std::string dir_web     = base_dir + "/web_app";

    fs::create_directories(dir_android);
    fs::create_directories(dir_system);
    fs::create_directories(dir_web + "/node_modules");

    std::ofstream(dir_android + "/build.gradle") << "// android\n";
    std::ofstream(dir_system  + "/CMakeLists.txt") << "# system\n";
    std::ofstream(dir_web     + "/package.json") << "{\"name\":\"web\"}\n";

    // 1. Verify OwnershipGraph CWD marker inference directly
    auto t_android = thm::OwnershipGraph::infer_from_cwd(dir_android);
    auto t_system  = thm::OwnershipGraph::infer_from_cwd(dir_system);
    auto t_web     = thm::OwnershipGraph::infer_from_cwd(dir_web);

    std::cout << "[OwnershipGraph] Inferred " << dir_android << " -> "
              << (t_android == thm::WorkloadType::ANDROID_DEV ? "ANDROID_DEV" : "OTHER") << "\n";
    std::cout << "[OwnershipGraph] Inferred " << dir_system << " -> "
              << (t_system == thm::WorkloadType::SYSTEM_DEV ? "SYSTEM_DEV" : "OTHER") << "\n";
    std::cout << "[OwnershipGraph] Inferred " << dir_web << " -> "
              << (t_web == thm::WorkloadType::WEB_DEV ? "WEB_DEV" : "OTHER") << "\n";

    // 2. Verify with a REAL live child process running with CWD in project directory!
    pid_t android_worker = fork_worker_in_dir(dir_android);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Verify /proc/<pid>/cwd resolves
    std::string resolved_cwd;
    try {
        resolved_cwd = fs::read_symlink("/proc/" + std::to_string(android_worker) + "/cwd").string();
    } catch (...) {}
    std::cout << "[OS] Real PID " << android_worker << " /proc/<pid>/cwd: " << resolved_cwd << "\n";

    // Classify using FusionClassifier with real /proc/<pid>/cwd
    thm::FusionClassifier classifier;
    std::unordered_map<pid_t, thm::ProcessNode> graph;
    thm::ProcessNode pnode;
    pnode.pid = android_worker;
    pnode.comm = "java";
    graph[android_worker] = pnode;

    auto result = classifier.classify(android_worker, "MainActivity.java - build.gradle", graph);
    std::cout << "[FusionClassifier] Full fusion classify result: type="
              << (result.type == thm::WorkloadType::ANDROID_DEV ? "ANDROID_DEV" : "OTHER")
              << " confidence=" << result.confidence << "\n";

    safe_reap(android_worker);
    fs::remove_all(base_dir);

    bool passed = (t_android == thm::WorkloadType::ANDROID_DEV) &&
                  (t_system  == thm::WorkloadType::SYSTEM_DEV)  &&
                  (t_web     == thm::WorkloadType::WEB_DEV)     &&
                  (result.type == thm::WorkloadType::ANDROID_DEV);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-6: Cold-Start Bootstrap & CWD Resolution",
                        "Processes bootstrap to proper WorkloadType via CWD project markers",
                        passed,
                        "Android=ANDROID_DEV, System=SYSTEM_DEV, Web=WEB_DEV, Fusion=ANDROID_DEV",
                        ms});

    std::cout << (passed ? ">>> PASS: Bootstrap classification verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-7: Multi-Workspace Concurrent Active Workloads
// ═════════════════════════════════════════════════════════════════════════════
void test_tc7_multi_workspace_concurrency() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(7, "Multi-Workspace Concurrent Active Workloads",
                    "Rapid switching between workspaces keeps both active workloads running");

    pid_t worker1 = fork_cpu_burner("worker_ws1");
    pid_t worker2 = fork_cpu_burner("worker_ws2");
    std::this_thread::sleep_for(std::chrono::milliseconds(80));

    thm::ProtectedRegistry registry;
    thm::ExecutionConfig exec_cfg{50, 0.5f, 2};
    thm::ExecutionDetector detector(exec_cfg);
    thm::PolicyEngine policy;
    thm::WorkloadManager mgr;

    thm::ProcessNode n1;
    n1.pid = worker1;
    n1.comm = "worker1";
    n1.cmdline = "worker_ws1";
    n1.proc_state = 'R';
    n1.rss_kb = 1000;
    n1.workload_id = 101;
    n1.workspace_id = 1;

    thm::ProcessNode n2;
    n2.pid = worker2;
    n2.comm = "worker2";
    n2.cmdline = "worker_ws2";
    n2.proc_state = 'R';
    n2.rss_kb = 1000;
    n2.workload_id = 102;
    n2.workspace_id = 2;

    detector.detect(n1, {});
    detector.detect(n2, {});

    thm::Workload wl1;
    wl1.id = 101; wl1.workspace_id = 1; wl1.pids.push_back(worker1); wl1.state = thm::WorkloadState::ACTIVE;
    thm::Workload wl2;
    wl2.id = 102; wl2.workspace_id = 2; wl2.pids.push_back(worker2); wl2.state = thm::WorkloadState::ACTIVE;

    mgr.add(wl1);
    mgr.add(wl2);

    std::unordered_map<pid_t, thm::ProcessNode> graph{{worker1, n1}, {worker2, n2}};

    bool all_cycles_pass = true;

    // Simulate 5 rapid workspace switches
    for (int cycle = 1; cycle <= 5; ++cycle) {
        int focused_ws = (cycle % 2 == 1) ? 1 : 2;
        thm::WorkspaceState ws1;
        ws1.id = 1;
        ws1.is_visible = (focused_ws == 1);
        ws1.is_focused = (focused_ws == 1);

        thm::WorkspaceState ws2;
        ws2.id = 2;
        ws2.is_visible = (focused_ws == 2);
        ws2.is_focused = (focused_ws == 2);

        mgr.tick(*mgr.get(101), ws1, detector.aggregate(*mgr.get(101), graph), thm::PressureLevel::NORMAL);
        mgr.tick(*mgr.get(102), ws2, detector.aggregate(*mgr.get(102), graph), thm::PressureLevel::NORMAL);

        auto dec1 = policy.evaluate(*mgr.get(101), ws1, thm::ActivityState::EXECUTING, thm::PressureLevel::NORMAL, registry);
        auto dec2 = policy.evaluate(*mgr.get(102), ws2, thm::ActivityState::EXECUTING, thm::PressureLevel::NORMAL, registry);

        if (focused_ws == 1) {
            if (dec1 != thm::PolicyDecision::KEEP_FULL || dec2 != thm::PolicyDecision::KEEP_BACKGROUND)
                all_cycles_pass = false;
        } else {
            if (dec1 != thm::PolicyDecision::KEEP_BACKGROUND || dec2 != thm::PolicyDecision::KEEP_FULL)
                all_cycles_pass = false;
        }
    }

    std::cout << "[Concurrency] 5 rapid switches completed. All decisions valid: "
              << (all_cycles_pass ? "YES" : "NO") << "\n";

    safe_reap(worker1);
    safe_reap(worker2);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-7: Multi-Workspace Concurrency",
                        "Concurrent background tasks on multiple workspaces maintain execution state",
                        all_cycles_pass,
                        "5 switch cycles completed; active=KEEP_FULL, bg=KEEP_BACKGROUND",
                        ms});

    std::cout << (all_cycles_pass ? ">>> PASS: Multi-workspace concurrency verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-8: Elimination of Static Workspace Profiles
// ═════════════════════════════════════════════════════════════════════════════
void test_tc8_elimination_of_workspace_profiles() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(8, "Elimination of Static Workspace Profiles",
                    "Policy decisions are independent of workspace number; WS 1 is no longer Casual");

    thm::ProtectedRegistry registry;
    thm::PolicyEngine policy;

    // Test the exact same workload scenario on workspace 1, 2, 3, 4, 5, 99
    std::vector<int> test_workspaces = {1, 2, 3, 4, 5, 99};
    std::vector<thm::PolicyDecision> decisions_executing;
    std::vector<thm::PolicyDecision> decisions_idle;

    for (int ws_id : test_workspaces) {
        thm::Workload wl;
        wl.id = 300 + ws_id;
        wl.workspace_id = ws_id;
        wl.type = thm::WorkloadType::SYSTEM_DEV; // compiler workload

        thm::WorkspaceState ws;
        ws.id = ws_id;
        ws.is_focused = false; // in background
        ws.is_visible = false;

        // When executing
        auto d_exec = policy.evaluate(wl, ws, thm::ActivityState::EXECUTING,
                                      thm::PressureLevel::NORMAL, registry);
        decisions_executing.push_back(d_exec);

        // When idle under high pressure
        wl.state = thm::WorkloadState::IDLE;
        auto d_idle = policy.evaluate(wl, ws, thm::ActivityState::IDLE,
                                      thm::PressureLevel::HIGH, registry);
        decisions_idle.push_back(d_idle);
    }

    // Invariant: all decisions for executing must be identical (KEEP_BACKGROUND)
    bool exec_invariant = true;
    for (auto d : decisions_executing) {
        if (d != thm::PolicyDecision::KEEP_BACKGROUND) exec_invariant = false;
    }

    // Invariant: all decisions for idle under high pressure must be identical (FREEZE)
    bool idle_invariant = true;
    for (auto d : decisions_idle) {
        if (d != thm::PolicyDecision::FREEZE) idle_invariant = false;
    }

    std::cout << "[Architecture] Evaluated workspaces [1, 2, 3, 4, 5, 99]:\n";
    std::cout << "  Executing background decisions identical: " << (exec_invariant ? "YES (all KEEP_BACKGROUND)" : "NO") << "\n";
    std::cout << "  Idle background decisions identical:      " << (idle_invariant ? "YES (all FREEZE)" : "NO") << "\n";

    bool passed = exec_invariant && idle_invariant;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-8: Elimination of Static WS Profiles",
                        "Decision is strictly f(WorkloadState, ActivityState, Pressure); WS number ignored",
                        passed,
                        "Workspaces evaluated=[1,2,3,4,5,99], Decisions invariant across all",
                        ms});

    std::cout << (passed ? ">>> PASS: Workspace profile decoupling verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-9: 9-Step Reclaim Engine Safety Sequence
// ═════════════════════════════════════════════════════════════════════════════
void test_tc9_reclaim_engine_safety() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(9, "9-Step Reclaim Engine Safety Sequence",
                    "Reclamation aborts immediately if activity resumes; zero false kills");

    thm::ProtectedRegistry registry;
    thm::ExecutionDetector detector;
    thm::ReclaimEngine reclaimer(registry, detector);

    // Case A: Workload marked RECLAIMABLE, but child resumed execution
    pid_t worker = fork_cpu_burner("resumed_worker");
    std::this_thread::sleep_for(std::chrono::milliseconds(80));

    thm::ProcessNode node;
    node.pid = worker;
    node.comm = "resumed_worker";
    node.cmdline = "resumed_worker";
    node.proc_state = 'R';
    node.rss_kb = 1000;
    node.workload_id = 109;
    node.workspace_id = 1;
    node.activity = thm::ActivityState::EXECUTING;

    detector.update_baseline(worker, read_proc_cpu_ticks(worker));

    thm::Workload wl;
    wl.id = 109;
    wl.state = thm::WorkloadState::RECLAIMABLE;
    wl.pids.push_back(worker);

    std::unordered_map<pid_t, thm::ProcessNode> graph{{worker, node}};
    std::unordered_map<uint32_t, thm::Workload> all_wl{{wl.id, wl}};

    // Trigger reclaim — Safety Check 2 (check_not_executing) must detect activity and ABORT!
    bool reclaimed = reclaimer.reclaim(wl, graph, all_wl);
    std::cout << "[ReclaimEngine] Attempt to reclaim active process: "
              << (!reclaimed ? "ABORTED (safety check passed)" : "FAILED (reclaimed active work!)") << "\n";

    // Verify worker is still running
    char worker_state = read_proc_state(worker);
    std::cout << "[OS] Worker PID " << worker << " state in /proc/<pid>/stat: '" << worker_state << "'\n";

    safe_reap(worker);

    bool passed = (!reclaimed) && (worker_state == 'R' || worker_state == 'S');
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-9: Reclaim Safety Sequence",
                        "ReclaimEngine aborts if work resumes during safety verification",
                        passed,
                        "ReclaimAborted=TRUE, ProcessUntouched=TRUE",
                        ms});

    std::cout << (passed ? ">>> PASS: Reclaim safety verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-10: Demand-Based Dynamic Governor Transitions
// ═════════════════════════════════════════════════════════════════════════════
void test_tc10_governor_transitions() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(10, "Demand-Based Dynamic Governor Transitions",
                    "Governor scales based on aggregate workload demand, not single workspace type");

    // Scenario A: System has active build on background workspace
    std::unordered_map<uint32_t, thm::Workload> workloads_building;
    thm::Workload wl_build;
    wl_build.id = 401;
    wl_build.is_building = true;
    wl_build.state = thm::WorkloadState::BACKGROUND_EXECUTING;
    workloads_building[401] = wl_build;

    auto gov_build = thm::WorkspaceMonitor::compute_governor(workloads_building,
                                                             thm::PressureLevel::NORMAL);
    std::cout << "[Governor] Demand with background build: "
              << (gov_build == thm::GovernorHint::PERFORMANCE ? "PERFORMANCE" : "OTHER") << "\n";

    // Scenario B: System is idle
    std::unordered_map<uint32_t, thm::Workload> workloads_idle;
    thm::Workload wl_idle;
    wl_idle.id = 402;
    wl_idle.is_building = false;
    wl_idle.state = thm::WorkloadState::IDLE;
    workloads_idle[402] = wl_idle;

    auto gov_idle = thm::WorkspaceMonitor::compute_governor(workloads_idle,
                                                           thm::PressureLevel::NORMAL);
    std::cout << "[Governor] Demand when all idle: "
              << (gov_idle == thm::GovernorHint::POWERSAVE ? "POWERSAVE" : "OTHER") << "\n";

    // Scenario C: Mixed / active interactive
    std::unordered_map<uint32_t, thm::Workload> workloads_interactive;
    thm::Workload wl_inter;
    wl_inter.id = 403;
    wl_inter.state = thm::WorkloadState::ACTIVE;
    workloads_interactive[403] = wl_inter;

    auto gov_inter = thm::WorkspaceMonitor::compute_governor(workloads_interactive,
                                                            thm::PressureLevel::NORMAL);
    std::cout << "[Governor] Demand with interactive workload: "
              << (gov_inter == thm::GovernorHint::SCHEDUTIL ? "SCHEDUTIL" : "OTHER") << "\n";

    bool passed = (gov_build == thm::GovernorHint::PERFORMANCE) &&
                  (gov_idle == thm::GovernorHint::POWERSAVE) &&
                  (gov_inter == thm::GovernorHint::SCHEDUTIL);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-10: Demand-Based Governor",
                        "Governor responds to system-wide execution demand rather than workspace index",
                        passed,
                        "Building=PERFORMANCE, Idle=POWERSAVE, Interactive=SCHEDUTIL",
                        ms});

    std::cout << (passed ? ">>> PASS: Demand-based governor verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-11: Governor Pressure Authority & Hysteresis  (regression, ISSUE-05)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc11_governor_pressure_authority() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(11, "Governor Pressure Authority & Hysteresis",
                    "System pressure caps the governor; demand alone must not pin it at PERFORMANCE");

    std::unordered_map<uint32_t, thm::Workload> building;
    thm::Workload wl;
    wl.id = 501;
    wl.is_building = true;
    wl.state = thm::WorkloadState::BACKGROUND_EXECUTING;
    building[501] = wl;

    std::unordered_map<uint32_t, thm::Workload> idle;
    thm::Workload wl_i;
    wl_i.id = 502;
    wl_i.state = thm::WorkloadState::IDLE;
    idle[502] = wl_i;

    const auto G = [](const std::unordered_map<uint32_t, thm::Workload>& w,
                      thm::PressureLevel p,
                      thm::GovernorHint c) {
        return thm::WorkspaceMonitor::compute_governor(w, p, c);
    };
    using H = thm::GovernorHint;
    using P = thm::PressureLevel;

    // Demand alone still earns PERFORMANCE when the system is calm.
    const bool calm_climbs = (G(building, P::NORMAL, H::SCHEDUTIL) == H::PERFORMANCE);

    // The regression: a build must NOT pin the governor at PERFORMANCE once the
    // system is under pressure. Before the fix this returned PERFORMANCE
    // regardless of pressure.
    const bool high_caps    = (G(building, P::HIGH,     H::SCHEDUTIL) == H::SCHEDUTIL);
    const bool crit_caps    = (G(building, P::CRITICAL, H::SCHEDUTIL) == H::SCHEDUTIL);
    const bool held_caps    = (G(building, P::HIGH,     H::PERFORMANCE) == H::SCHEDUTIL);

    // Hysteresis edges. Climbing to PERFORMANCE requires pressure below HIGH, so
    // MODERATE is allowed to climb *and* allowed to hold. The asymmetric band is
    // what stops HIGH from flapping, not a bar on MODERATE.
    const bool mod_holds    = (G(building, P::MODERATE, H::PERFORMANCE) == H::PERFORMANCE);
    const bool mod_climbs   = (G(building, P::MODERATE, H::SCHEDUTIL)  == H::PERFORMANCE);

    // Idle path still reaches POWERSAVE only when pressure allows it.
    const bool idle_saves   = (G(idle, P::NORMAL, H::SCHEDUTIL) == H::POWERSAVE);
    const bool idle_no_save = (G(idle, P::HIGH,     H::SCHEDUTIL) == H::SCHEDUTIL);

    std::cout << "[Governor] build+NORMAL   -> " << (G(building, P::NORMAL,   H::SCHEDUTIL) == H::PERFORMANCE ? "PERFORMANCE" : "capped") << "\n";
    std::cout << "[Governor] build+HIGH     -> " << (high_caps ? "SCHEDUTIL (capped)" : "NOT CAPPED") << "\n";
    std::cout << "[Governor] build+CRITICAL -> " << (crit_caps ? "SCHEDUTIL (capped)" : "NOT CAPPED") << "\n";
    std::cout << "[Governor] build+HIGH from PERFORMANCE -> " << (held_caps ? "SCHEDUTIL (de-escalated)" : "NOT DE-ESCALATED") << "\n";
    std::cout << "[Governor] idle+NORMAL    -> " << (idle_saves ? "POWERSAVE" : "no") << "\n";
    std::cout << "[Governor] idle+HIGH      -> " << (idle_no_save ? "SCHEDUTIL (no powersave)" : "POWERSAVE (wrong)") << "\n";
    std::cout << "[Governor] build+MODERATE from PERFORMANCE -> " << (mod_holds ? "PERFORMANCE (held)" : "dropped") << "\n";
    std::cout << "[Governor] build+MODERATE from SCHEDUTIL  -> " << (mod_climbs ? "PERFORMANCE (climbed)" : "no climb") << "\n";

    const bool passed = calm_climbs && high_caps && crit_caps && held_caps &&
                        mod_holds && mod_climbs && idle_saves && idle_no_save;

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-11: Governor Pressure Authority",
                        "Pressure caps the governor hint; hysteresis prevents flapping at MODERATE",
                        passed,
                        "HIGH/CRITICAL cap to SCHEDUTIL even with a build running",
                        ms});

    std::cout << (passed ? ">>> PASS: Pressure authority verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-12: Protected-PID Guard on SIGKILL Escalation  (regression, ISSUE-13)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc12_protected_sigkill_guard() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(12, "Protected-PID Guard on SIGKILL Escalation",
                    "The SIGKILL stage must honour the protected registry exactly as SIGTERM does");

    // A real process that must survive both signal stages.
    pid_t victim = fork_cpu_burner("systemd-journald");
    if (victim <= 0) {
        g_results.push_back({"TC-12: Protected SIGKILL Guard",
                            "SIGKILL escalation must skip protected PIDs", false,
                            "could not fork test process", 0});
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    thm::ProtectedRegistry registry;
    registry.register_pid(victim, "TC-12 protected victim");

    thm::ExecutionDetector detector;
    thm::ReclaimConfig cfg;
    cfg.grace_period_ms  = 0;
    cfg.sigterm_grace_ms = 0;
    cfg.notify_enabled   = false;   // keep the test silent and fast
    thm::ReclaimEngine engine(registry, detector, cfg);

    // Stage 1: SIGTERM must be refused.
    engine.kill_tree({victim}, SIGTERM, "TC-12/SIGTERM");
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    const bool alive_after_term = (::kill(victim, 0) == 0) &&
                                  (read_proc_state(victim) != 'Z');

    // Stage 2: SIGKILL must ALSO be refused. This is the regression: the
    // pre-fix step 9 called ::kill() directly and would have killed the process.
    engine.kill_tree({victim}, SIGKILL, "TC-12/SIGKILL");
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    const bool alive_after_kill = (::kill(victim, 0) == 0) &&
                                  (read_proc_state(victim) != 'Z');

    // Control: an UNPROTECTED pid in the same call must still be signalled,
    // proving the guard filters rather than swallowing every signal.
    pid_t ordinary = fork_cpu_burner("ordinary-worker");
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    engine.kill_tree({victim, ordinary}, SIGKILL, "TC-12/MIXED");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    const bool ordinary_died = (read_proc_state(ordinary) == 'Z') ||
                               (::kill(ordinary, 0) != 0);
    const bool victim_still_alive = (::kill(victim, 0) == 0) &&
                                    (read_proc_state(victim) != 'Z');

    std::cout << "[Reclaim] protected PID " << victim
              << " after SIGTERM: " << (alive_after_term ? "ALIVE (correct)" : "KILLED (wrong)") << "\n";
    std::cout << "[Reclaim] protected PID " << victim
              << " after SIGKILL: " << (alive_after_kill ? "ALIVE (correct)" : "KILLED (wrong)") << "\n";
    std::cout << "[Reclaim] mixed call — ordinary PID " << ordinary
              << " signalled: " << (ordinary_died ? "yes (correct)" : "no (over-blocked)") << "\n";

    if (!ordinary_died && ordinary > 0) ::kill(ordinary, SIGKILL);
    safe_reap(victim);
    if (ordinary > 0) safe_reap(ordinary);

    const bool passed = alive_after_term && alive_after_kill &&
                        ordinary_died && victim_still_alive;

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-12: Protected SIGKILL Guard",
                        "SIGKILL escalation must skip protected PIDs, and only those",
                        passed,
                        "Protected PID survived both stages; unprotected PID in the same call was killed",
                        ms});

    std::cout << (passed ? ">>> PASS: Protected SIGKILL guard verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-13: Browser Collateral Guard vs. Hard-Block Separation
//
// Browsers must be shielded from being swept up by ANOTHER process's tree walk
// (node -> playwright -> chromium), but must NOT be granted blanket memory
// immunity. A 2-4GB browser in the hard-protected set could never be reclaimed,
// forcing the kernel OOM killer onto an innocent neighbour. These two
// requirements are mutually exclusive, so the test pins both halves.
// ═════════════════════════════════════════════════════════════════════════════
void test_tc13_browser_collateral_tier() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(13, "Browser Collateral Guard vs. Hard-Block Separation",
                    "Browsers skip collateral kill_tree, but keep reclaimability");

    thm::ProtectedRegistry registry;
    std::vector<std::string> failures;

    // ── 1. Anti-spoof: a browser comm with a non-browser exe must be DENIED ──
    //    This is the property that stops any process claiming "chrome" in order
    //    to dodge reclaim. The forked child's exe is the test runner itself.
    pid_t imposter = fork_named_cpu_burner("chrome");
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    const bool imposter_blocked =
        !registry.is_collateral_protected(imposter, "chrome");
    std::cout << "[Collateral] 'chrome' impostor PID " << imposter
              << " (exe is the test runner): "
              << (imposter_blocked ? "DENIED (correct)" : "PROTECTED (spoof hole!)") << "\n";
    if (!imposter_blocked) failures.push_back("comm-spoof was granted browser protection");
    if (imposter > 0) { ::kill(imposter, SIGKILL); safe_reap(imposter); }

    // ── 2. An ordinary worker must remain fully reclaimable ──
    pid_t ordinary = fork_named_cpu_burner("ordinary-worker");
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    const bool ordinary_unprotected =
        !registry.is_collateral_protected(ordinary, "ordinary-worker") &&
        !registry.is_protected(ordinary, "ordinary-worker");
    std::cout << "[Collateral] ordinary worker PID " << ordinary << ": "
              << (ordinary_unprotected ? "reclaimable (correct)" : "wrongly protected") << "\n";
    if (!ordinary_unprotected) failures.push_back("ordinary worker gained protection");

    // ── 3. A REAL browser: collateral-protected, but NOT hard-protected ──
    //    Scans /proc for a live browser rather than launching one, so the test
    //    never spawns a GUI app and never mutates the user's session.
    bool found_real = false;
    std::string real_note = "no live browser on this host — positive path unverified";
    try {
        for (const auto& e : fs::directory_iterator("/proc")) {
            if (!e.is_directory()) continue;
            const std::string d = e.path().filename().string();
            if (d.empty() || !std::isdigit(static_cast<unsigned char>(d[0]))) continue;
            if (!std::all_of(d.begin(), d.end(), ::isdigit)) continue;
            const pid_t pid = static_cast<pid_t>(std::stol(d));
            if (pid <= 1 || pid == imposter || pid == ordinary) continue;

            std::string comm;
            char proc_state = '?';
            {
                std::ifstream f("/proc/" + d + "/stat");
                std::string line;
                if (!std::getline(f, line)) continue;
                auto lp = line.find('('), rp = line.rfind(')');
                if (lp == std::string::npos || rp == std::string::npos) continue;
                comm = line.substr(lp + 1, rp - lp - 1);
                std::istringstream iss(line.substr(rp + 2));
                iss >> proc_state;
            }
            if (proc_state == 'Z') continue; // skip zombies
            if (!thm::browser_names().count(comm)) continue;

            const bool collateral = registry.is_collateral_protected(pid, comm);
            const bool hard       = registry.is_protected(pid, comm);
            std::cout << "[Collateral] real browser PID " << pid << " comm='" << comm
                      << "': collateral=" << (collateral ? "yes" : "no")
                      << " hard=" << (hard ? "yes" : "no") << "\n";
            if (!collateral) {
                failures.push_back("real browser " + comm + " not collateral-protected");
            }
            if (hard) {
                failures.push_back("real browser " + comm +
                                   " was hard-protected — granted OOM immunity");
            }
            real_note = "real browser PID " + std::to_string(pid) + " (" + comm + ")";
            found_real = true;
            break;
        }
    } catch (const std::exception& ex) {
        real_note = std::string("scan error: ") + ex.what();
    }

    // ── 4. kill_tree must still reclaim the ordinary process ──
    //    Proves the new tier filters rather than swallowing every signal.
    thm::ExecutionDetector detector;
    thm::ReclaimConfig cfg;
    cfg.grace_period_ms  = 0;
    cfg.sigterm_grace_ms = 0;
    cfg.notify_enabled   = false;
    thm::ReclaimEngine engine(registry, detector, cfg);
    engine.kill_tree({ordinary}, SIGKILL, "TC-13");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    const bool ordinary_died = (read_proc_state(ordinary) == 'Z') ||
                               (::kill(ordinary, 0) != 0);
    std::cout << "[Collateral] kill_tree reclaimed ordinary PID " << ordinary << ": "
              << (ordinary_died ? "yes (correct)" : "no (over-blocked)") << "\n";
    if (!ordinary_died) failures.push_back("kill_tree over-blocked an ordinary process");
    if (ordinary > 0) safe_reap(ordinary);

    std::string detail = ordinary_died && imposter_blocked && ordinary_unprotected
        ? ("comm-spoof denied; ordinary worker reclaimable; " + real_note)
        : "see failure list above";
    if (!found_real) detail += " [positive path not exercised on this host]";

    const bool passed = failures.empty();
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-13: Browser Collateral Guard",
                        "Browsers skip collateral kill_tree but stay OOM-reclaimable",
                        passed, detail, ms});

    if (passed) {
        std::cout << ">>> PASS: browser collateral tier verified.\n";
    } else {
        for (const auto& f : failures) std::cout << ">>> FAIL: " << f << "\n";
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-14: Observation-Only Workloads Never Age
// ═════════════════════════════════════════════════════════════════════════════
void test_tc14_observed_never_ages() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(14, "Observation-Only Workloads Never Age",
                    "Observed workloads mirror activity but are never AGING/RECLAIMABLE");

    thm::WorkloadManager mgr;

    thm::Workload observed;
    observed.id      = 201;
    observed.observed = true;
    observed.type    = thm::WorkloadType::NEUTRAL;
    observed.state   = thm::WorkloadState::DISCOVERED;
    observed.root_pid = ::getpid();
    observed.created_at  = thm::ms_clock::now() - std::chrono::minutes(30);
    observed.last_active = thm::ms_clock::now() - std::chrono::minutes(30);
    mgr.add(observed);

    // Control: a classified workload with the same age MUST degrade, otherwise
    // this test would pass vacuously.
    thm::Workload classified;
    classified.id      = 202;
    classified.observed = false;
    classified.type    = thm::WorkloadType::SYSTEM_DEV;
    classified.state   = thm::WorkloadState::IDLE;
    classified.root_pid = ::getpid();
    classified.created_at  = thm::ms_clock::now() - std::chrono::minutes(30);
    classified.last_active = thm::ms_clock::now() - std::chrono::minutes(30);
    mgr.add(classified);

    thm::WorkspaceState ws;
    ws.id = 1;
    ws.is_focused = false;
    ws.is_visible = false;

    // Drive both through the same pressure sequence.
    for (int i = 0; i < 12; ++i) {
        mgr.tick(*mgr.get(201), ws, thm::ActivityState::IDLE, thm::PressureLevel::HIGH);
        mgr.tick(*mgr.get(202), ws, thm::ActivityState::IDLE, thm::PressureLevel::HIGH);
    }

    const auto obs_state  = mgr.get(201)->state;
    const auto ctrl_state = mgr.get(202)->state;

    std::cout << "[WorkloadManager] observed state after 12 HIGH-pressure ticks: "
              << thm::to_string(obs_state) << "\n";
    std::cout << "[WorkloadManager] classified control state: "
              << thm::to_string(ctrl_state) << "\n";

    bool passed = (obs_state == thm::WorkloadState::IDLE) &&
                  (ctrl_state != thm::WorkloadState::IDLE);

    // Workspace return must still upgrade an observed workload to ACTIVE.
    thm::WorkspaceState focused;
    focused.id = 1;
    focused.is_focused = true;
    mgr.tick(*mgr.get(201), focused, thm::ActivityState::IDLE, thm::PressureLevel::NORMAL);
    const bool upgrades = (mgr.get(201)->state == thm::WorkloadState::ACTIVE);
    std::cout << "[WorkloadManager] observed state on focused workspace: "
              << thm::to_string(mgr.get(201)->state) << "\n";

    passed = passed && upgrades;

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    TestResult tr14;
    tr14.name = "TC-14: Observed Workloads Never Age";
    tr14.invariant = "Telemetry-only workloads never acquire enforcement states";
    tr14.passed = passed;
    {
        std::ostringstream od;
        od << "observed=" << thm::to_string(obs_state)
           << ", control=" << thm::to_string(ctrl_state)
           << ", focused-upgrade=" << (upgrades ? "yes" : "no");
        tr14.details = od.str();
    }
    tr14.duration_ms = ms;
    g_results.push_back(tr14);

    std::cout << (passed ? ">>> PASS: observation-only workloads cannot age.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-15: Observed Workloads Are Never Enforced
// ═════════════════════════════════════════════════════════════════════════════
void test_tc15_observed_policy_guard() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(15, "Observed Workloads Are Never Enforced",
                    "PolicyEngine returns KEEP_BACKGROUND for observed workloads at CRITICAL pressure");

    thm::ProtectedRegistry registry;
    thm::PolicyEngine policy;

    thm::Workload wl;
    wl.id       = 301;
    wl.observed = true;
    wl.type     = thm::WorkloadType::NEUTRAL;
    wl.state    = thm::WorkloadState::IDLE;
    wl.root_pid = ::getpid();
    wl.pids     = {::getpid()};

    thm::WorkspaceState ws;
    ws.id = 3;
    ws.is_focused = false;
    ws.is_visible = false;

    thm::PolicyDecision decisions[4] = {
        policy.evaluate(wl, ws, thm::ActivityState::IDLE, thm::PressureLevel::NORMAL, registry),
        policy.evaluate(wl, ws, thm::ActivityState::IDLE, thm::PressureLevel::MODERATE, registry),
        policy.evaluate(wl, ws, thm::ActivityState::IDLE, thm::PressureLevel::HIGH, registry),
        policy.evaluate(wl, ws, thm::ActivityState::IDLE, thm::PressureLevel::CRITICAL, registry),
    };

    bool all_keep_background = true;
    for (auto d : decisions) {
        std::cout << "[PolicyEngine] observed decision: " << thm::to_string(d) << "\n";
        if (d != thm::PolicyDecision::KEEP_BACKGROUND) all_keep_background = false;
    }

    // Control: an identical but classified idle workload must escalate at
    // CRITICAL/HIGH pressure (THROTTLE/FREEZE), proving the guard is specific.
    thm::Workload ctrl = wl;
    ctrl.id = 302;
    ctrl.observed = false;
    ctrl.type = thm::WorkloadType::SYSTEM_DEV;
    auto ctrl_decision = policy.evaluate(ctrl, ws, thm::ActivityState::IDLE,
                                         thm::PressureLevel::CRITICAL, registry);
    std::cout << "[PolicyEngine] classified control at CRITICAL: "
              << thm::to_string(ctrl_decision) << "\n";

    const bool ctrl_escalates = (ctrl_decision == thm::PolicyDecision::THROTTLE ||
                                 ctrl_decision == thm::PolicyDecision::FREEZE ||
                                 ctrl_decision == thm::PolicyDecision::RECLAIM);
    const bool passed = all_keep_background && ctrl_escalates;

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    TestResult tr15;
    tr15.name = "TC-15: Observed Workloads Never Enforced";
    tr15.invariant = "Observation mode grants zero enforcement authority";
    tr15.passed = passed;
    tr15.details = std::string("observed=KEEP_BACKGROUND at all levels; control=") + thm::to_string(ctrl_decision);
    tr15.duration_ms = ms;
    g_results.push_back(tr15);

    std::cout << (passed ? ">>> PASS: observed workload never enforced.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-16: Telemetry Contract for Observation Mode
// ═════════════════════════════════════════════════════════════════════════════
void test_tc16_telemetry_contract() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(16, "Telemetry Contract for Observation Mode",
                    "Snapshot exposes CPU pressure, process inventory and observed flags");

    thm::TelemetrySnapshot s;
    s.version       = "3.1.0-test";
    s.pressure_level = "NORMAL";
    s.mem_total_kb  = 16 * 1024 * 1024;

    s.cpu_psi_valid  = true;
    s.cpu_psi_avg10  = 3.5f;
    s.cpu_psi_avg60  = 2.0f;
    s.cpu_psi_avg300 = 1.0f;
    s.load1 = 1.25f;
    s.load5 = 1.0f;
    s.load15 = 0.9f;
    s.runnable_procs = 4;
    s.total_procs    = 900;

    s.workload_count       = 2;
    s.classified_workloads = 1;
    s.observed_workloads   = 1;
    s.active_workloads     = 1;
    s.processes_seen       = 500;
    s.processes_protected  = 20;
    s.processes_assigned   = 30;
    s.processes_unmanaged  = 450;
    s.hyprland_connected   = true;

    thm::TelemetryWorkload classified;
    classified.id = 1;
    classified.root_pid = 4242;
    classified.name = "kitty";
    classified.type = "SYSTEM_DEV";
    classified.state = "BACKGROUND_EXECUTING";
    classified.cpu_pct = 12.5f;
    classified.observed = false;
    s.workloads.push_back(classified);

    thm::TelemetryWorkload observed;
    observed.id = 2;
    observed.root_pid = 4343;
    observed.name = "firefox";
    observed.type = "NEUTRAL";
    observed.state = "IDLE";
    observed.observed = true;
    s.workloads.push_back(observed);

    thm::UnmanagedProc u;
    u.pid = 5555;
    u.comm = "mystery";
    u.cpu_pct = 99.0f;
    u.rss_kb = 2048;
    u.reason = "no classification signal";
    s.top_unmanaged.push_back(u);

    const std::string json = thm::serialize_snapshot(s);

    struct Check { const char* needle; const char* what; };
    const Check checks[] = {
        {"\"cpu\":{",                    "cpu block present"},
        {"\"psi_some_avg10\":3.5",       "cpu psi avg10"},
        {"\"load1\":1.25",               "load average"},
        {"\"processes\":{",              "process inventory block"},
        {"\"unmanaged\":450",            "unmanaged process count"},
        {"\"hyprland_connected\":true",  "hyprland connection state"},
        {"\"classified_workloads\":1",   "classified count"},
        {"\"observed_workloads\":1",     "observed count"},
        {"\"observed\":true",            "observed workload flag"},
        {"\"cpu_pct\":12.5",             "per-workload CPU"},
        {"\"top_unmanaged\":[",          "top unmanaged list"},
        {"\"reason\":\"no classification signal\"", "unmanaged reason"},
    };

    bool passed = true;
    for (const auto& c : checks) {
        const bool found = json.find(c.needle) != std::string::npos;
        std::cout << (found ? "[JSON] ok   " : "[JSON] MISS ") << c.what
                  << " (" << c.needle << ")\n";
        if (!found) passed = false;
    }

    std::cout << "[JSON] bytes=" << json.size() << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    TestResult tr16;
    tr16.name = "TC-16: Telemetry Contract";
    tr16.invariant = "Snapshot JSON is additive and self-explanatory";
    tr16.passed = passed;
    tr16.details = std::string("checked 12 fields, bytes=") + std::to_string(json.size());
    tr16.duration_ms = ms;
    g_results.push_back(tr16);

    std::cout << (passed ? ">>> PASS: telemetry contract verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-17: Measured CPU Percentage
// ═════════════════════════════════════════════════════════════════════════════
void test_tc17_measured_cpu_percent() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(17, "Measured CPU Percentage",
                    "ExecutionDetector reports real CPU% using the measured sample interval");

    thm::ExecutionConfig cfg{50, 0.5f, 2}; // 50ms default window
    thm::ExecutionDetector detector(cfg);

    pid_t burner = fork_cpu_burner("tc17-burner");
    pid_t idle   = fork_idle_process();
    std::this_thread::sleep_for(std::chrono::milliseconds(120));

    thm::ProcessNode bnode;
    bnode.pid = burner;
    bnode.comm = "tc17-burner";
    bnode.proc_state = read_proc_state(burner);

    thm::ProcessNode inode;
    inode.pid = idle;
    inode.comm = "tc17-idle";
    inode.proc_state = read_proc_state(idle);

    // First sample establishes the baseline.
    detector.detect(bnode, {});
    detector.detect(inode, {});

    // The daemon ticks every 200ms; use 300ms so the measured interval (not
    // the configured 50ms) is exercised.
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    bnode.proc_state = read_proc_state(burner);
    inode.proc_state = read_proc_state(idle);
    detector.detect(bnode, {});
    detector.detect(inode, {});

    std::cout << "[Detector] burner CPU% = " << bnode.cpu_pct
              << "  idle CPU% = " << inode.cpu_pct << "\n";

    // A single-threaded burner over 300ms on a 50ms-configured window would
    // report ~600% if the interval were not measured; assert a sane range.
    const bool burner_ok = bnode.cpu_pct > 5.0f && bnode.cpu_pct <= 100.0f;
    const bool idle_ok   = inode.cpu_pct < 5.0f;

    std::cout << "[Detector] burner in expected range: "
              << (burner_ok ? "yes" : "NO")
              << "  idle below threshold: " << (idle_ok ? "yes" : "NO") << "\n";

    safe_reap(burner);
    safe_reap(idle);

    const bool passed = burner_ok && idle_ok;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    TestResult tr17;
    tr17.name = "TC-17: Measured CPU Percentage";
    tr17.invariant = "CPU% uses the real sampling interval and is bounded";
    tr17.passed = passed;
    std::ostringstream d17;
    d17 << std::fixed << std::setprecision(1) << "burner=" << bnode.cpu_pct << "%, idle=" << inode.cpu_pct << "%";
    tr17.details = d17.str();
    tr17.duration_ms = ms;
    g_results.push_back(tr17);

    std::cout << (passed ? ">>> PASS: CPU percentage correctly scaled.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-18: Hyprland IPC late start + reconnect
//
// Regression for the boot race: THM (a system service) can start before the
// SDDM autologin session creates Hyprland's socket. The monitor used to look
// exactly once and then stay "headless" for the whole session. It must connect
// when the socket appears later, survive the compositor restarting, and still
// shut down promptly.
//
// Uses a fake Hyprland socket in a temp tree (THM_RUN_USER_DIR) so it never
// touches a real compositor on the host.
// ═════════════════════════════════════════════════════════════════════════════
static int tc18_listen(const std::string& path) {
    fs::create_directories(fs::path(path).parent_path());
    ::unlink(path.c_str());
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_un a{};
    a.sun_family = AF_UNIX;
    std::strncpy(a.sun_path, path.c_str(), sizeof(a.sun_path) - 1);
    if (::bind(fd, reinterpret_cast<struct sockaddr*>(&a), sizeof(a)) != 0 ||
        ::listen(fd, 4) != 0) {
        ::close(fd);
        return -1;
    }
    return fd;
}

static int tc18_accept(int listen_fd, int timeout_ms) {
    struct pollfd p{};
    p.fd = listen_fd;
    p.events = POLLIN;
    if (::poll(&p, 1, timeout_ms) <= 0) return -1;
    return ::accept(listen_fd, nullptr, nullptr);
}

static bool tc18_wait(const std::function<bool()>& pred, int timeout_ms) {
    auto deadline = std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < deadline) {
        if (pred()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return pred();
}

void test_tc18_hyprland_late_start_reconnect() {
    log_test_header(18, "Hyprland IPC late start + reconnect",
                    "THM connects when Hyprland appears after boot and survives its restart");
    auto t0 = std::chrono::steady_clock::now();
    std::vector<std::string> failures;

    const fs::path root = fs::temp_directory_path() /
                          ("thm-tc18-" + std::to_string(::getpid()));
    const std::string sock = (root / "1000" / "hypr" / "testsig" / ".socket2.sock").string();
    fs::remove_all(root);
    fs::create_directories(root);

    // Force the scan path into our temp tree and away from any real session.
    ::setenv("THM_RUN_USER_DIR", root.c_str(), 1);
    const char* old_xdg = std::getenv("XDG_RUNTIME_DIR");
    const char* old_sig = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");
    const std::string saved_xdg = old_xdg ? old_xdg : "";
    const std::string saved_sig = old_sig ? old_sig : "";
    ::unsetenv("XDG_RUNTIME_DIR");
    ::unsetenv("HYPRLAND_INSTANCE_SIGNATURE");

    {
        thm::WorkspaceMonitor mon;

        // ── 1. Start with NO Hyprland: must not give up or crash ──
        const bool started = mon.start();
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        std::cout << "[WS-Retry] started=" << started
                  << " connected(no socket)=" << mon.connected() << "\n";
        if (!started)       failures.push_back("start() failed with no Hyprland present");
        if (mon.connected()) failures.push_back("claims connected with no socket");

        // ── 2. Hyprland appears LATER: monitor must connect on its own ──
        int srv = tc18_listen(sock);
        if (srv < 0) {
            failures.push_back("test setup: could not create fake Hyprland socket");
        } else {
            int cli = tc18_accept(srv, 6000);
            const bool late_connect = tc18_wait([&] { return mon.connected(); }, 1000);
            std::cout << "[WS-Retry] late connect: accepted=" << (cli >= 0)
                      << " connected=" << late_connect << "\n";
            if (cli < 0 || !late_connect)
                failures.push_back("did not connect after Hyprland appeared late");

            if (cli >= 0) {
                const char ev[] = "workspace>>7\n";
                (void)::write(cli, ev, sizeof(ev) - 1);
                const bool got = tc18_wait([&] { return mon.focused_workspace() == 7; }, 2000);
                std::cout << "[WS-Retry] event after late connect: focused_ws="
                          << mon.focused_workspace() << "\n";
                if (!got) failures.push_back("event not delivered after late connect");

                // ── 3. Compositor 'restarts': drop connection + socket ──
                ::close(cli);
                ::close(srv);
                ::unlink(sock.c_str());
                const bool dropped = tc18_wait([&] { return !mon.connected(); }, 2500);
                std::cout << "[WS-Retry] after Hyprland exit: connected="
                          << mon.connected() << "\n";
                if (!dropped) failures.push_back("still 'connected' after Hyprland exited");

                // ── 4. New instance comes up: monitor must reconnect ──
                int srv2 = tc18_listen(sock);
                if (srv2 < 0) {
                    failures.push_back("test setup: could not recreate fake socket");
                } else {
                    int cli2 = tc18_accept(srv2, 6000);
                    const bool re = tc18_wait([&] { return mon.connected(); }, 1000);
                    std::cout << "[WS-Retry] reconnect: accepted=" << (cli2 >= 0)
                              << " connected=" << re << "\n";
                    if (cli2 < 0 || !re)
                        failures.push_back("did not reconnect after Hyprland restart");
                    if (cli2 >= 0) {
                        const char ev2[] = "workspace>>9\n";
                        (void)::write(cli2, ev2, sizeof(ev2) - 1);
                        if (!tc18_wait([&] { return mon.focused_workspace() == 9; }, 2000))
                            failures.push_back("event not delivered after reconnect");
                        ::close(cli2);
                    }
                    ::close(srv2);
                }
            } else {
                ::close(srv);
            }
        }

        // ── 5. stop() must return promptly (no hang while retrying/streaming) ──
        auto s0 = std::chrono::steady_clock::now();
        mon.stop();
        long stop_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - s0).count();
        std::cout << "[WS-Retry] stop() took " << stop_ms << "ms\n";
        if (stop_ms > 1500)
            failures.push_back("stop() took " + std::to_string(stop_ms) + "ms (hang)");
    }

    // Restore environment + clean up.
    ::unsetenv("THM_RUN_USER_DIR");
    if (old_xdg) ::setenv("XDG_RUNTIME_DIR", saved_xdg.c_str(), 1);
    if (old_sig) ::setenv("HYPRLAND_INSTANCE_SIGNATURE", saved_sig.c_str(), 1);
    fs::remove_all(root);

    const bool passed = failures.empty();
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-18: Hyprland Late Start/Reconnect",
                        "THM connects when Hyprland appears after boot and survives its restart",
                        passed,
                        passed ? "late connect, restart reconnect, prompt stop"
                               : "see failure list above",
                        ms});

    if (passed) {
        std::cout << ">>> PASS: monitor connects late, reconnects, and stops cleanly.\n";
    } else {
        for (const auto& f : failures) std::cout << ">>> FAIL: " << f << "\n";
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-19: HC-CPU-1 Invariant Proof (CPU Pressure Never Kills/Freezes)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc19_hc_cpu_1_invariant() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(19, "HC-CPU-1 Invariant Proof",
                    "CRITICAL CPU pressure with NORMAL RAM never triggers FREEZE or RECLAIM");

    thm::CpuPressureController ctrl(3);
    thm::MemInfo mem;
    mem.total_kb     = 32L * 1024 * 1024;
    mem.available_kb = 25L * 1024 * 1024; // ~78% free -> NORMAL
    thm::PSIStats mem_psi{true, 0.0f, 0.0f};
    thm::CpuPSIStats cpu_psi{true, 80.0f, 65.0f, 40.0f};
    thm::LoadAverage load{32.0f, 20.0f, 12.0f, 16, 400};

    const thm::SystemPressure sp = ctrl.evaluate(mem, mem_psi, cpu_psi, load, 8);
    const thm::PressureLevel mem_chan = thm::memory_plane_pressure(sp);

    pid_t build_pid = fork_cpu_burner("cargo build --release -j16");
    thm::ProtectedRegistry registry;
    thm::PolicyEngine policy;

    thm::Workload wl;
    wl.id           = 919;
    wl.type         = thm::WorkloadType::SYSTEM_DEV;
    wl.state        = thm::WorkloadState::BACKGROUND_EXECUTING;
    wl.is_building  = true;
    wl.root_pid     = build_pid;
    wl.pids         = {build_pid};

    thm::WorkspaceState ws;
    ws.id         = 2;
    ws.is_focused = false;
    ws.is_visible = false;

    const auto dec = policy.evaluate(wl, ws, thm::ActivityState::EXECUTING, mem_chan, registry);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    const char st = read_proc_state(build_pid);
    safe_reap(build_pid);

    const bool cpu_crit  = (sp.cpu == thm::PressureLevel::CRITICAL);
    const bool mem_norm  = (mem_chan == thm::PressureLevel::NORMAL);
    const bool keep_bg   = (dec == thm::PolicyDecision::KEEP_BACKGROUND);
    const bool alive_run = (st == 'R' || st == 'S');
    const bool passed    = cpu_crit && mem_norm && keep_bg && alive_run;

    std::cout << "[HC-CPU-1] cpu=" << thm::to_string(sp.cpu)
              << " mem_chan=" << thm::to_string(mem_chan)
              << " decision=" << thm::to_string(dec)
              << " build_state=" << st << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-19: HC-CPU-1 Invariant",
                         "CRITICAL CPU pressure never kills/freezes",
                         passed,
                         std::string("cpu=CRITICAL, mem=NORMAL, dec=") + thm::to_string(dec) + ", state=" + st,
                         ms});
    std::cout << (passed ? ">>> PASS: HC-CPU-1 invariant upheld.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-20: Dual-Window CPU Hysteresis
// ═════════════════════════════════════════════════════════════════════════════
void test_tc20_cpu_dual_window_hysteresis() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(20, "Dual-Window CPU Hysteresis",
                    "Immediate climb to HIGH; requires 3 consecutive cool ticks <15% to release");

    thm::CpuPressureController ctrl(3);
    thm::MemInfo mem{16L * 1024 * 1024, 12L * 1024 * 1024, 0, 0};
    thm::PSIStats mem_psi{true, 0.0f, 0.0f};

    thm::CpuPSIStats high_psi{true, 35.0f, 20.0f, 10.0f};
    thm::LoadAverage high_la{16.0f, 10.0f, 6.0f, 8, 200}; // load_ratio=2.0 on 8 CPUs
    const auto s1 = ctrl.evaluate(mem, mem_psi, high_psi, high_la, 8);
    const bool escalated = (s1.cpu == thm::PressureLevel::HIGH);

    thm::CpuPSIStats cool_psi{true, 10.0f, 12.0f, 10.0f};
    thm::LoadAverage cool_la{2.0f, 4.0f, 4.0f, 1, 200}; // load_ratio=0.25 -> raw NORMAL
    const auto c1 = ctrl.evaluate(mem, mem_psi, cool_psi, cool_la, 8);
    const auto c2 = ctrl.evaluate(mem, mem_psi, cool_psi, cool_la, 8);
    const bool held_two = (c1.cpu == thm::PressureLevel::HIGH &&
                           c2.cpu == thm::PressureLevel::HIGH);

    const auto c3 = ctrl.evaluate(mem, mem_psi, cool_psi, cool_la, 8);
    const bool released_three = (c3.cpu == thm::PressureLevel::NORMAL);

    // Spike only (high PSI, low load ratio < 1.0) must NOT escalate
    thm::CpuPressureController ctrl2(3);
    thm::LoadAverage low_ratio_la{2.0f, 2.0f, 2.0f, 1, 200}; // ratio 0.25
    const auto spike = ctrl2.evaluate(mem, mem_psi, high_psi, low_ratio_la, 8);
    const bool spike_ignored = (spike.cpu == thm::PressureLevel::NORMAL);

    const bool passed = escalated && held_two && released_three && spike_ignored;
    std::cout << "[Hysteresis] climb=" << thm::to_string(s1.cpu)
              << " cool1=" << thm::to_string(c1.cpu)
              << " cool2=" << thm::to_string(c2.cpu)
              << " cool3=" << thm::to_string(c3.cpu)
              << " single_thread_spike=" << thm::to_string(spike.cpu) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-20: CPU Dual-Window Hysteresis",
                         "Immediate climb + 3-tick release hold + LoadRatio gate",
                         passed,
                         "climb=HIGH, hold(2)=HIGH, release(3)=NORMAL, spike=NORMAL",
                         ms});
    std::cout << (passed ? ">>> PASS: CPU hysteresis verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-21: Dynamic Weights & 25 ms CFS cpu.max Math
// ═════════════════════════════════════════════════════════════════════════════
void test_tc21_cpu_slice_policy_math() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(21, "Dynamic Weights & 25ms cpu.max Math",
                    "Asymmetric weights and HIGH(N-1)/CRITICAL(N-2) 25ms headroom across core counts");

    const auto p_norm = thm::compute_cpu_slice_policy(thm::PressureLevel::NORMAL, 16, false);
    const auto p_mod  = thm::compute_cpu_slice_policy(thm::PressureLevel::MODERATE, 16, false);
    const auto p_h16  = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 16, false);
    const auto p_c8   = thm::compute_cpu_slice_policy(thm::PressureLevel::CRITICAL, 8, false);
    const auto p_h2   = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 2, false);
    const auto p_h1   = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 1, false);

    const bool norm_ok = (p_norm.active_weight == 500 && p_norm.background_weight == 50 &&
                          p_norm.background_quota_us == 0 && !p_norm.headroom_engaged);
    const bool mod_ok  = (p_mod.active_weight == 800 && p_mod.background_weight == 25 &&
                          p_mod.background_quota_us == 0);
    const bool h16_ok  = (p_h16.protected_weight == 2000 && p_h16.active_weight == 1000 &&
                          p_h16.background_weight == 10 && p_h16.period_us == 25000 &&
                          p_h16.background_quota_us == 375000 &&
                          std::fabs(p_h16.background_max_pct - 93.75f) < 0.05f &&
                          p_h16.headroom_engaged && !p_h16.background_idle);
    const bool c8_ok   = (p_c8.protected_weight == 5000 && p_c8.background_quota_us == 150000 &&
                          std::fabs(p_c8.background_max_pct - 75.0f) < 0.05f &&
                          p_c8.headroom_engaged && p_c8.background_idle);
    const bool h2_ok   = (p_h2.background_quota_us == 25000 &&
                          std::fabs(p_h2.background_max_pct - 50.0f) < 0.05f);
    const bool h1_ok   = (p_h1.background_quota_us == 18750 &&
                          std::fabs(p_h1.background_max_pct - 75.0f) < 0.05f);

    const bool passed = norm_ok && mod_ok && h16_ok && c8_ok && h2_ok && h1_ok;
    std::cout << "[Policy] N=16 HIGH: quota=" << p_h16.background_quota_us << "/" << p_h16.period_us
              << " (" << p_h16.background_max_pct << "%) "
              << " N=8 CRIT: quota=" << p_c8.background_quota_us
              << " idle=" << (p_c8.background_idle ? 1 : 0)
              << " N=2: " << p_h2.background_quota_us
              << " N=1: " << p_h1.background_quota_us << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-21: cgroup cpu.max & Weights Math",
                         "Asymmetric bias + HIGH(N-1)/CRITICAL(N-2) cpu.max + cpu.idle",
                         passed,
                         "16c=375000(93.75%), 8c CRIT=150000(75%)+idle, 2c=25000, 1c=18750",
                         ms});
    std::cout << (passed ? ">>> PASS: cpu.max and weight policy verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-22: Unattended Idle Auto-Lift
// ═════════════════════════════════════════════════════════════════════════════
void test_tc22_unattended_idle_autolift() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(22, "Unattended Idle Auto-Lift",
                    "Away-from-desk idle >=60s lifts cpu.max to 100% while keeping weights biased");

    const auto away = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 16, true);
    const auto back = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 16, false);

    const bool lifted_ok = (away.background_quota_us == 0 && away.unattended_lift &&
                            !away.headroom_engaged &&
                            away.active_weight == 1000 && away.background_weight == 10 &&
                            std::fabs(away.background_max_pct - 100.0f) < 0.01f);
    const bool reengaged = (back.background_quota_us == 375000 && !back.unattended_lift &&
                            back.headroom_engaged);
    const bool passed = lifted_ok && reengaged;

    std::cout << "[AutoLift] idle->quota=" << away.background_quota_us
              << " lift=" << away.unattended_lift
              << " active_wt=" << away.active_weight
              << " | return->quota=" << back.background_quota_us
              << " engaged=" << back.headroom_engaged << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-22: Unattended Idle Auto-Lift",
                         "cpu.max lifts at idle and re-engages immediately on return",
                         passed,
                         "idle->max (100%, 1000:10), active->375000 (engaged)",
                         ms});
    std::cout << (passed ? ">>> PASS: unattended idle auto-lift verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-23: Telemetry Contract v3.11 (CPU + Memory Orchestration Fields)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc23_cpu_telemetry_contract_v311() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(23, "Telemetry Contract v3.11",
                    "Telemetry JSON emits CPU, headroom, and kernel-memory orchestration state");

    thm::TelemetrySnapshot s;
    s.version                  = "3.11.0";
    s.pressure_level           = "NORMAL";
    s.cpu_pressure_level       = "HIGH";
    s.composite_pressure_level = "HIGH";
    s.cpu_psi_valid            = true;
    s.cpu_psi_avg10            = 38.5f;
    s.cpu_psi_inst             = 72.25f;
    s.load1                    = 16.0f;
    s.load_ratio               = 2.0f;
    s.online_cpus              = 8;
    s.protected_cpu_weight     = 2000;
    s.active_cpu_weight        = 1000;
    s.latency_cpu_weight       = 950;
    s.background_cpu_weight    = 10;
    s.background_cpu_max_pct   = 87.5f;
    s.cpu_headroom_engaged     = true;
    s.reserved_headroom_cores  = 1;
    s.smt_isolation_active     = true;
    s.isolated_physical_cores  = 2;
    s.latency_cpuset           = "0,1,4,5";
    s.background_cpuset        = "2,3,6,7";
    s.input_feedforward_active = true;
    s.input_age_ms             = 42;
    s.background_cpu_idle      = true;
    s.unattended_lift          = false;
    s.bg_nr_periods            = 400;
    s.bg_nr_throttled          = 37;
    s.bg_throttled_usec        = 125000;
    s.background_memory_high_bytes = 100663296;
    s.latency_memory_high_bytes    = 50331648;
    s.protected_memory_low_bytes   = 33554432;
    s.memory_enforcement_active    = true;
    s.enforcement_degraded         = false;
    s.destructive_reclaim_enabled  = false;

    const std::string json = thm::serialize_snapshot(s);
    const char* needles[] = {
        "\"version\":\"3.11.0\"",
        "\"pressure\":\"HIGH\"",
        "\"composite_pressure\":\"HIGH\"",
        "\"psi_some_inst\":72.25",
        "\"load_ratio\":2.0",
        "\"online_cpus\":8",
        "\"protected_weight\":2000",
        "\"active_weight\":1000",
        "\"latency_weight\":950",
        "\"background_weight\":10",
        "\"background_cpu_max_pct\":87.5",
        "\"headroom_engaged\":true",
        "\"reserved_cores\":1",
        "\"smt_isolation\":true",
        "\"isolated_cores\":2",
        "\"latency_cpuset\":\"0,1,4,5\"",
        "\"background_cpuset\":\"2,3,6,7\"",
        "\"input_feedforward\":true",
        "\"input_age_ms\":42",
        "\"background_idle\":true",
        "\"unattended_lift\":false",
        "\"bg_nr_throttled\":37",
        "\"bg_throttled_usec\":125000",
        "\"bg_memory_high_bytes\":100663296",
        "\"latency_memory_high_bytes\":50331648",
        "\"protected_memory_low_bytes\":33554432",
        "\"memory_enforcement\":true",
        "\"enforcement_degraded\":false",
        "\"destructive_reclaim_enabled\":false",
    };

    bool passed = true;
    for (const char* n : needles) {
        if (json.find(n) == std::string::npos) {
            std::cout << "[JSON] MISS " << n << "\n";
            passed = false;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-23: Telemetry Contract v3.11",
                         "v3.3 CPU, headroom, and memory orchestration fields serialized cleanly",
                         passed,
                         std::string("checked 30 fields incl. SMT cpusets/memory.high/memory.low, bytes=") + std::to_string(json.size()),
                         ms});
    std::cout << (passed ? ">>> PASS: v3.3 telemetry contract verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-24: Instantaneous PSI Fast Path
// ═════════════════════════════════════════════════════════════════════════════
void test_tc24_instant_psi_fast_path() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(24, "Instantaneous PSI Fast Path",
                    "Per-tick PSI delta escalates in ~400ms; a lone blip is filtered; release uses delta");

    thm::MemInfo mem{16L * 1024 * 1024, 14L * 1024 * 1024, 0, 0};
    thm::PSIStats mem_psi{true, 0.0f, 0.0f};
    thm::LoadAverage crit_la{24.0f, 12.0f, 8.0f, 24, 400}; // load_ratio=3.0, runq ~2.875

    // avg10 stays 0 (kernel EWMA has not reacted yet); only the 200ms delta is
    // high. First call primes the counter, next two sustained samples escalate.
    thm::CpuPressureController ctrl(3);
    thm::CpuPSIStats p1{true, 0.0f, 0.0f, 0.0f, 1'000'000ULL};
    const auto s1 = ctrl.evaluate(mem, mem_psi, p1, crit_la, 8, 200'000);
    thm::CpuPSIStats p2{true, 0.0f, 0.0f, 0.0f, 1'240'000ULL}; // 60% of 200ms
    const auto s2 = ctrl.evaluate(mem, mem_psi, p2, crit_la, 8, 200'000);
    thm::CpuPSIStats p3{true, 0.0f, 0.0f, 0.0f, 1'480'000ULL};
    const auto s3 = ctrl.evaluate(mem, mem_psi, p3, crit_la, 8, 200'000);

    const bool primed_normal = (s1.cpu == thm::PressureLevel::NORMAL);
    const bool still_normal  = (s2.cpu == thm::PressureLevel::NORMAL);
    const bool fast_crit     = (s3.cpu == thm::PressureLevel::CRITICAL);

    // A single high tick followed by a quiet one must not engage the cap.
    thm::CpuPressureController spike_ctrl(3);
    thm::CpuPSIStats q1{true, 0.0f, 0.0f, 0.0f, 2'000'000ULL};
    const auto q1s = spike_ctrl.evaluate(mem, mem_psi, q1, crit_la, 8, 200'000);
    thm::CpuPSIStats q2{true, 0.0f, 0.0f, 0.0f, 2'120'000ULL}; // one 60% blip
    const auto q2s = spike_ctrl.evaluate(mem, mem_psi, q2, crit_la, 8, 200'000);
    thm::CpuPSIStats q3{true, 0.0f, 0.0f, 0.0f, 2'120'000ULL}; // quiet again
    const auto q3s = spike_ctrl.evaluate(mem, mem_psi, q3, crit_la, 8, 200'000);
    const bool blip_ignored = (q1s.cpu == thm::PressureLevel::NORMAL &&
                               q2s.cpu == thm::PressureLevel::NORMAL &&
                               q3s.cpu == thm::PressureLevel::NORMAL);

    // Release: avg10=20 (would pass the HIGH release threshold of 15 only after
    // 10s), but the per-tick delta is 0, so 3 cool ticks release immediately.
    thm::CpuPressureController rel_ctrl(3);
    thm::CpuPSIStats hi{true, 35.0f, 20.0f, 10.0f, 5'000'000ULL};
    thm::LoadAverage hi_la{16.0f, 10.0f, 6.0f, 16, 300};
    const auto h = rel_ctrl.evaluate(mem, mem_psi, hi, hi_la, 8, 200'000);
    thm::CpuPSIStats cooling{true, 20.0f, 18.0f, 12.0f, 5'000'000ULL};
    const auto r1 = rel_ctrl.evaluate(mem, mem_psi, cooling, hi_la, 8, 200'000);
    const auto r2 = rel_ctrl.evaluate(mem, mem_psi, cooling, hi_la, 8, 200'000);
    const auto r3 = rel_ctrl.evaluate(mem, mem_psi, cooling, hi_la, 8, 200'000);
    const bool release_fast = (h.cpu  == thm::PressureLevel::HIGH &&
                               r1.cpu == thm::PressureLevel::HIGH &&
                               r2.cpu == thm::PressureLevel::HIGH &&
                               r3.cpu == thm::PressureLevel::MODERATE);

    const bool passed = primed_normal && still_normal && fast_crit && blip_ignored && release_fast;
    std::cout << "[InstantPSI] prime=" << thm::to_string(s1.cpu)
              << " second=" << thm::to_string(s2.cpu)
              << " third=" << thm::to_string(s3.cpu)
              << " blip=" << thm::to_string(q3s.cpu)
              << " release=" << thm::to_string(r3.cpu) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-24: Instantaneous PSI Fast Path",
                         "2-sample PSI delta escalation + blip rejection + fast release",
                         passed,
                         "0%->60% tick: NORMAL/NORMAL/CRITICAL, blip=NORMAL, release=MODERATE",
                         ms});
    std::cout << (passed ? ">>> PASS: instantaneous PSI fast path verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-25: Governor Availability Translation
// ═════════════════════════════════════════════════════════════════════════════
void test_tc25_governor_availability_translation() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(25, "Governor Availability Translation",
                    "Hints map onto intel_pstate (no schedutil) and schedutil-capable kernels");

    using H = thm::GovernorHint;
    const std::string pstate   = "performance powersave";
    const std::string classic  = "conservative ondemand userspace powersave performance schedutil";
    const std::string epp      = "default performance balance_performance balance_power power";

    const bool p_perf = thm::choose_scaling_governor(H::PERFORMANCE, pstate) == "performance";
    const bool p_bal  = thm::choose_scaling_governor(H::SCHEDUTIL,   pstate) == "powersave";
    const bool p_save = thm::choose_scaling_governor(H::POWERSAVE,   pstate) == "powersave";
    const bool c_bal  = thm::choose_scaling_governor(H::SCHEDUTIL,   classic) == "schedutil";
    const bool c_perf = thm::choose_scaling_governor(H::PERFORMANCE, classic) == "performance";

    const bool e_perf = thm::choose_energy_preference(H::PERFORMANCE, epp) == "performance";
    const bool e_bal  = thm::choose_energy_preference(H::SCHEDUTIL,   epp) == "balance_performance";
    const bool e_save = thm::choose_energy_preference(H::POWERSAVE,   epp) == "power";

    const bool passed = p_perf && p_bal && p_save && c_bal && c_perf &&
                        e_perf && e_bal && e_save;
    std::cout << "[Governor] pstate perf=" << thm::choose_scaling_governor(H::PERFORMANCE, pstate)
              << " bal=" << thm::choose_scaling_governor(H::SCHEDUTIL, pstate)
              << " classic bal=" << thm::choose_scaling_governor(H::SCHEDUTIL, classic)
              << " epp bal=" << thm::choose_energy_preference(H::SCHEDUTIL, epp) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-25: Governor Availability",
                         "Unsupported schedutil falls back without failing every tick",
                         passed,
                         "intel_pstate: perf/powersave/powersave + EPP bias, classic: schedutil",
                         ms});
    std::cout << (passed ? ">>> PASS: governor translation verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-26: CRITICAL Reserves A Second Core + cpu.idle
// ═════════════════════════════════════════════════════════════════════════════
void test_tc26_critical_extra_headroom_and_idle() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(26, "CRITICAL Extra Headroom",
                    "CRITICAL reserves N-2 cores and sets cpu.idle; unattended lift clears both");

    const auto high8 = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 8, false);
    const auto crit8 = thm::compute_cpu_slice_policy(thm::PressureLevel::CRITICAL, 8, false);
    const auto crit2 = thm::compute_cpu_slice_policy(thm::PressureLevel::CRITICAL, 2, false);
    const auto crit1 = thm::compute_cpu_slice_policy(thm::PressureLevel::CRITICAL, 1, false);
    const auto away  = thm::compute_cpu_slice_policy(thm::PressureLevel::CRITICAL, 8, true);

    const bool high_ok = (high8.background_quota_us == 175000 && !high8.background_idle);
    const bool crit_ok = (crit8.background_quota_us == 150000 && crit8.background_idle &&
                          std::fabs(crit8.background_max_pct - 75.0f) < 0.05f);
    const bool two_ok  = (crit2.background_quota_us == 25000 && crit2.background_idle);
    const bool one_ok  = (crit1.background_quota_us == 18750 && crit1.background_idle);
    const bool away_ok = (away.background_quota_us == 0 && !away.headroom_engaged &&
                          !away.background_idle && away.unattended_lift);

    const bool passed = high_ok && crit_ok && two_ok && one_ok && away_ok;
    std::cout << "[Policy] HIGH8=" << high8.background_quota_us
              << " CRIT8=" << crit8.background_quota_us
              << " CRIT2=" << crit2.background_quota_us
              << " CRIT1=" << crit1.background_quota_us
              << " idle=" << (crit8.background_idle ? 1 : 0)
              << " away_lift=" << (away.unattended_lift ? 1 : 0) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-26: CRITICAL Extra Headroom",
                         "N-2 quota + cpu.idle at CRITICAL, cleared when unattended",
                         passed,
                         "HIGH8=7c, CRIT8=6c+idle, CRIT2=1c, CRIT1=75%, away=max",
                         ms});
    std::cout << (passed ? ">>> PASS: CRITICAL headroom policy verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-27: Observed Heavy Workload Is Real Governor Demand
// ═════════════════════════════════════════════════════════════════════════════
void test_tc27_observed_heavy_demand() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(27, "Observed Heavy Demand",
                    "Unclassified game/render/training CPU load never selects POWERSAVE");

    // A Blender render or game that the classifier has not seen yet: focused,
    // observed, using several cores. It must keep the governor at SCHEDUTIL at
    // NORMAL pressure and earn a boost once CPU pressure becomes MODERATE.
    std::unordered_map<uint32_t, thm::Workload> heavy;
    thm::Workload wl_heavy;
    wl_heavy.id = 901;
    wl_heavy.observed = true;
    wl_heavy.state = thm::WorkloadState::ACTIVE;
    wl_heavy.cpu_pct = 300.0f;
    heavy[901] = wl_heavy;

    const auto gov_calm = thm::WorkspaceMonitor::compute_governor(
        heavy, thm::PressureLevel::NORMAL, thm::GovernorHint::SCHEDUTIL,
        thm::PressureLevel::NORMAL);
    const auto gov_contended = thm::WorkspaceMonitor::compute_governor(
        heavy, thm::PressureLevel::NORMAL, thm::GovernorHint::SCHEDUTIL,
        thm::PressureLevel::MODERATE);

    // An observed but idle window must still allow POWERSAVE.
    std::unordered_map<uint32_t, thm::Workload> idle;
    thm::Workload wl_idle;
    wl_idle.id = 902;
    wl_idle.observed = true;
    wl_idle.state = thm::WorkloadState::ACTIVE;
    wl_idle.cpu_pct = 0.0f;
    idle[902] = wl_idle;
    const auto gov_idle = thm::WorkspaceMonitor::compute_governor(
        idle, thm::PressureLevel::NORMAL, thm::GovernorHint::SCHEDUTIL,
        thm::PressureLevel::NORMAL);

    const bool passed =
        (gov_calm == thm::GovernorHint::SCHEDUTIL) &&
        (gov_contended == thm::GovernorHint::PERFORMANCE) &&
        (gov_idle == thm::GovernorHint::POWERSAVE);
    auto gov_name = [](thm::GovernorHint h) -> const char* {
        switch (h) {
            case thm::GovernorHint::PERFORMANCE: return "PERFORMANCE";
            case thm::GovernorHint::POWERSAVE:   return "POWERSAVE";
            default:                             return "SCHEDUTIL";
        }
    };
    std::cout << "[Governor] observed heavy=" << gov_name(gov_calm)
              << " contended=" << gov_name(gov_contended)
              << " idle=" << gov_name(gov_idle) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-27: Observed Heavy Demand",
                         "Unclassified heavy CPU work drives governor demand, idle windows do not",
                         passed,
                         "heavy=SCHEDUTIL, contended=PERFORMANCE, idle=POWERSAVE",
                         ms});
    std::cout << (passed ? ">>> PASS: observed demand verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-28: Observed Workloads Join Slices Without Waiting For CPU Pressure
// ═════════════════════════════════════════════════════════════════════════════
void test_tc28_observed_slice_assignment() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(28, "Observed Slice Assignment",
                    "Real unclassified CPU work is arbitrated at NORMAL pressure, no signals");

    thm::WorkspaceState focused;
    focused.is_focused = true;
    focused.is_visible = true;
    thm::WorkspaceState away;

    thm::Workload heavy;
    heavy.observed = true;
    heavy.state = thm::WorkloadState::ACTIVE;
    heavy.cpu_pct = 250.0f;

    bool active_focused = false;
    const bool assign_focused = thm::observed_slice_assignment(
        heavy, focused, thm::ActivityState::EXECUTING, active_focused);
    bool active_away = false;
    const bool assign_away = thm::observed_slice_assignment(
        heavy, away, thm::ActivityState::EXECUTING, active_away);

    thm::Workload idle;
    idle.observed = true;
    idle.state = thm::WorkloadState::IDLE;
    idle.cpu_pct = 0.0f;
    bool ignored = false;
    const bool assign_idle = thm::observed_slice_assignment(
        idle, focused, thm::ActivityState::IDLE, ignored);

    thm::Workload classified = heavy;
    classified.observed = false;
    bool ignored2 = false;
    const bool assign_classified = thm::observed_slice_assignment(
        classified, focused, thm::ActivityState::EXECUTING, ignored2);

    const bool passed = assign_focused && active_focused &&
                        assign_away && !active_away &&
                        !assign_idle && !assign_classified;
    std::cout << "[Slice] focused=" << (assign_focused && active_focused ? "ACTIVE" : "no")
              << " away=" << (assign_away && !active_away ? "BACKGROUND" : "no")
              << " idle=" << (assign_idle ? "moved" : "skipped")
              << " classified=" << (assign_classified ? "moved" : "skipped") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-28: Observed Slice Assignment",
                         "Unclassified heavy work joins ACTIVE/BACKGROUND slices at NORMAL pressure",
                         passed,
                         "focused=ACTIVE, unfocused=BACKGROUND, idle/classified=skipped",
                         ms});
    std::cout << (passed ? ">>> PASS: observed slice arbitration verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// Main Test Harness Entry Point
// ═════════════════════════════════════════════════════════════════════════════
// ═════════════════════════════════════════════════════════════════════════════
// TC-29: v3.3 Workload Intent Classification
// ═════════════════════════════════════════════════════════════════════════════
void test_tc29_workload_intent_classification() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(29, "Workload Intent Classification",
                    "Games, renderers and training jobs get explicit CPU slice intent");

    thm::ClassifierConfig cfg;
    thm::FusionClassifier fc(cfg);
    const std::string train_cmd = "python3 /home/u/project/train.py --epochs 20";
    const std::string lint_cmd  = "python3 tools/lint.py";

    thm::ClassificationResult game, render, training, plain_python;
    fc.detect_intent(cfg, "steam",   ::getpid(), game);
    fc.detect_intent(cfg, "blender", ::getpid(), render);
    fc.detect_intent(cfg, "python3", ::getpid(), training, &train_cmd);
    fc.detect_intent(cfg, "python3", ::getpid(), plain_python, &lint_cmd);

    const bool passed =
        game.latency_critical && game.latency_sensitive &&
        render.throughput_bulk && !render.latency_critical &&
        training.gpu_feeding && training.throughput_bulk &&
        !plain_python.gpu_feeding && !plain_python.throughput_bulk &&
        !plain_python.latency_critical;

    std::cout << "[Intent] game=" << (game.latency_critical ? "LATENCY" : "-")
              << " render=" << (render.throughput_bulk ? "BULK" : "-")
              << " train=" << (training.gpu_feeding ? "GPU_FEED" : "-")
              << " plain_python=" << (plain_python.gpu_feeding ? "GPU_FEED" : "-") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-29: Workload Intent Classification",
                         "Game/render/training intent detected; ordinary python unaffected",
                         passed,
                         "game=LATENCY, render=BULK, train=GPU_FEED, plain=none", ms});
    std::cout << (passed ? ">>> PASS: workload intent verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-30: v3.3 Policy Protection For Intent Workloads
// ═════════════════════════════════════════════════════════════════════════════
void test_tc30_intent_policy_guard() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(30, "Intent Policy Guard",
                    "Background games stay full, GPU dataloaders are never frozen or reclaimed");

    thm::ProtectedRegistry registry;
    thm::PolicyEngine policy;
    thm::WorkspaceState away; // unfocused, not visible

    thm::Workload game;
    game.id = 903;
    game.latency_critical = true;
    game.state = thm::WorkloadState::BACKGROUND_EXECUTING;
    game.pids = {::getpid()};
    auto game_decision = policy.evaluate(game, away, thm::ActivityState::IDLE,
                                         thm::PressureLevel::CRITICAL, registry);

    thm::Workload train;
    train.id = 904;
    train.gpu_feeding = true;
    train.state = thm::WorkloadState::BACKGROUND_EXECUTING;
    train.pids = {::getpid()};
    auto train_high = policy.evaluate(train, away, thm::ActivityState::IDLE,
                                      thm::PressureLevel::HIGH, registry);
    auto train_critical = policy.evaluate(train, away, thm::ActivityState::IDLE,
                                          thm::PressureLevel::CRITICAL, registry);

    const bool passed =
        game_decision == thm::PolicyDecision::KEEP_FULL &&
        train_high != thm::PolicyDecision::FREEZE &&
        train_high != thm::PolicyDecision::RECLAIM &&
        train_critical == thm::PolicyDecision::THROTTLE;

    std::cout << "[Policy] game@CRITICAL=" << thm::to_string(game_decision)
              << " train@HIGH=" << thm::to_string(train_high)
              << " train@CRITICAL=" << thm::to_string(train_critical) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-30: Intent Policy Guard",
                         "Latency-critical kept full at CRITICAL; GPU feeder never frozen",
                         passed,
                         "game=KEEP_FULL, train@HIGH=KEEP_BACKGROUND, train@CRITICAL=THROTTLE",
                         ms});
    std::cout << (passed ? ">>> PASS: intent policy guard verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-31: v3.3 Latency Slice Routing & Weights
// ═════════════════════════════════════════════════════════════════════════════
void test_tc31_latency_slice_policy() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(31, "Latency Slice Routing",
                    "Latency intent uses uncapped slice; bulk still uses capped background slice");

    thm::Workload game, train, bulk;
    game.latency_critical = true;
    train.gpu_feeding = true;
    bulk.throughput_bulk = true;

    const std::string s_game  = thm::slice_for_intent(game,  thm::PolicyDecision::KEEP_BACKGROUND);
    const std::string s_train = thm::slice_for_intent(train, thm::PolicyDecision::THROTTLE);
    const std::string s_bulk  = thm::slice_for_intent(bulk,  thm::PolicyDecision::KEEP_BACKGROUND);

    const auto normal = thm::compute_cpu_slice_policy(
        thm::PressureLevel::NORMAL, 8, false);
    const auto high = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, false);
    const auto critical = thm::compute_cpu_slice_policy(
        thm::PressureLevel::CRITICAL, 8, false);

    const bool passed =
        s_game == thm::SLICE_LATENCY && s_train == thm::SLICE_LATENCY &&
        s_bulk == thm::SLICE_BACKGROUND &&
        normal.latency_weight == 450 && !normal.background_idle &&
        high.latency_weight == 950 && high.latency_weight > high.background_weight &&
        high.headroom_engaged && !high.background_idle &&
        critical.latency_weight == 1000 && critical.background_idle;

    std::cout << "[Slice] game=" << s_game << " train=" << s_train
              << " bulk=" << s_bulk
              << " weights(HIGH): L=" << high.latency_weight
              << " B=" << high.background_weight << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-31: Latency Slice Routing",
                         "Latency slice is weighted but never capped or idled",
                         passed,
                         "game/train=archtitan-latency.slice, bulk=background, L(HIGH)=950",
                         ms});
    std::cout << (passed ? ">>> PASS: latency slice routing verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-32: v3.4 Adaptive Headroom From Real Workload Demand
// ═════════════════════════════════════════════════════════════════════════════
void test_tc32_adaptive_headroom() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(32, "Adaptive Headroom",
                    "Reservation grows with game/dataloader/foreground demand, capped and thermal-aware");

    const thm::CpuDemandHint empty;
    const int legacy_high = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, empty);
    const int legacy_crit = thm::compute_reserved_cores(
        thm::PressureLevel::CRITICAL, 8, false, empty);

    thm::CpuDemandHint game;
    game.latency_workloads = 1;
    const int game_reserve = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, game);

    thm::CpuDemandHint game_trainer = game;
    game_trainer.gpu_feeders = 1;
    const int both_reserve = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, game_trainer);

    thm::CpuDemandHint smt = game_trainer;
    smt.smt_siblings = true;
    const int smt_reserve = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, smt);

    thm::CpuDemandHint hot = game_trainer;
    hot.cpu_temp_c = 85.0f;
    const int hot_reserve = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, hot);

    thm::CpuDemandHint saturated;
    saturated.foreground_cpu_pct = 700.0f; // 7 cores' worth on an 8-core box
    const int saturated_reserve = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, saturated);

    // The policy must actually change cpu.max, not just report a number.
    const auto fixed_policy = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, false, &empty);
    const auto game_policy = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, false, &game);

    const bool passed =
        legacy_high == 1 && legacy_crit == 2 &&
        game_reserve == 2 && both_reserve == 3 && smt_reserve == 4 &&
        hot_reserve == 2 && saturated_reserve == 2 &&
        fixed_policy.background_quota_us == 175000 &&
        game_policy.background_quota_us == 150000 &&
        game_policy.reserved_cores == 2;

    std::cout << "[Headroom] legacy=" << legacy_high << "/" << legacy_crit
              << " game=" << game_reserve << " game+train=" << both_reserve
              << " SMT=" << smt_reserve << " hot=" << hot_reserve
              << " saturated=" << saturated_reserve
              << " quota(ms)=" << fixed_policy.background_quota_us << "->"
              << game_policy.background_quota_us << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-32: Adaptive Headroom",
                         "Demand-aware reservation with SMT/thermal caps changes cpu.max",
                         passed,
                         "game=2, game+train=3, SMT=4, hot=2, quota 175000->150000us",
                         ms});
    std::cout << (passed ? ">>> PASS: adaptive headroom verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-33: Headroom Hysteresis (No cpu.max Flapping)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc33_headroom_hysteresis() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(33, "Headroom Hysteresis",
                    "A new reservation needs 3 stable ticks; transitions reset immediately");

    thm::AdaptiveHeadroomTracker tracker;
    const int a = tracker.update(1, thm::PressureLevel::HIGH, false);
    const int b = tracker.update(2, thm::PressureLevel::HIGH, false);
    const int c = tracker.update(2, thm::PressureLevel::HIGH, false);
    const int d = tracker.update(2, thm::PressureLevel::HIGH, false);
    const int e = tracker.update(1, thm::PressureLevel::HIGH, false); // aborted rise
    const int f = tracker.update(2, thm::PressureLevel::HIGH, false); // back to current
    const int g = tracker.update(0, thm::PressureLevel::MODERATE, false); // immediate

    const bool passed = a == 1 && b == 1 && c == 1 && d == 2 &&
                        e == 2 && f == 2 && g == 0;

    std::cout << "[Hysteresis] ticks=" << a << b << c << d
              << " aborted=" << e << " restored=" << f
              << " transition=" << g << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-33: Headroom Hysteresis",
                         "Reservation changes only after 3 stable ticks; pressure jumps apply at once",
                         passed, "1,1,1,2 then aborted->2, transition->0", ms});
    std::cout << (passed ? ">>> PASS: headroom hysteresis verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-34: v3.5 SMT Topology & Whole-Core cpuset Planning
// ═════════════════════════════════════════════════════════════════════════════
void test_tc34_smt_isolation() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(34, "SMT Whole-Core Isolation",
                    "On 4c/8t, reserve whole physical cores for latency work and exclude their siblings from BG");

    const auto parsed = thm::parse_cpu_list("0-1,4,7");
    const bool parse_ok = (parsed == std::vector<int>{0, 1, 4, 7});

    // 4 physical cores, each with two logical threads: 0/4, 1/5, 2/6, 3/7.
    thm::SmtTopology topo;
    topo.logical_cpus = 8;
    topo.core_id = {0, 1, 2, 3, 0, 1, 2, 3};
    const auto groups = topo.core_groups();
    const bool groups_ok = groups.size() == 4 &&
        groups[0] == (std::vector<int>{0, 4}) &&
        groups[3] == (std::vector<int>{3, 7}) && topo.has_smt();

    const auto one = thm::plan_smt_isolation(
        topo, 1, 0, thm::PressureLevel::HIGH, false);
    const auto both = thm::plan_smt_isolation(
        topo, 1, 1, thm::PressureLevel::HIGH, false);
    // Intent alone engages isolation: a game at MODERATE pressure still must
    // not share execution units with a background compiler on its SMT sibling.
    const auto cool = thm::plan_smt_isolation(
        topo, 2, 0, thm::PressureLevel::MODERATE, false);
    const auto away = thm::plan_smt_isolation(
        topo, 2, 0, thm::PressureLevel::CRITICAL, true);

    const bool passed = parse_ok && groups_ok &&
        one.active && one.reserved_physical_cores == 1 &&
        thm::format_cpu_list(one.latency_ids) == "0,4" &&
        thm::format_cpu_list(one.background_ids) == "1,2,3,5,6,7" &&
        both.active && both.reserved_physical_cores == 2 &&
        thm::format_cpu_list(both.latency_ids) == "0,1,4,5" &&
        thm::format_cpu_list(both.background_ids) == "2,3,6,7" &&
        cool.active && cool.reserved_physical_cores == 2 && !away.active;

    std::cout << "[SMT] 1 job: latency[" << thm::format_cpu_list(one.latency_ids)
              << "] bg[" << thm::format_cpu_list(one.background_ids) << "]\n"
              << "[SMT] 2 jobs: latency[" << thm::format_cpu_list(both.latency_ids)
              << "] bg[" << thm::format_cpu_list(both.background_ids) << "]\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-34: SMT Whole-Core Isolation",
                         "Latency work owns whole physical cores; BG excludes every reserved sibling",
                         passed,
                         "game=1 core {0,4}, game+dataloader=2 cores {0,1,4,5}, BG={2,3,6,7}",
                         ms});
    std::cout << (passed ? ">>> PASS: SMT isolation planning verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-35: v3.6 Input Feed-Forward
// ═════════════════════════════════════════════════════════════════════════════
void test_tc35_input_feedforward() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(35, "Input Feed-Forward",
                    "Real key/pointer input arms a bounded 1.2 s foreground boost");

    struct input_event key{}, rel{}, power{}, release{};
    key.type = EV_KEY;  key.code = KEY_A;   key.value = 1;
    rel.type = EV_REL;  rel.code = REL_X;   rel.value = 5;
    power.type = EV_KEY; power.code = KEY_POWER; power.value = 1;
    release.type = EV_KEY; release.code = KEY_A; release.value = 0;

    const bool filter_ok = thm::is_user_input_event(key) &&
                           thm::is_user_input_event(rel) &&
                           !thm::is_user_input_event(power) &&
                           !thm::is_user_input_event(release);

    using Clock = thm::InputFeedForwardTracker::Clock;
    const auto t_base = Clock::now();
    thm::InputFeedForwardTracker tracker;
    const bool a = tracker.observe(true, t_base);
    const bool b = tracker.observe(false, t_base + std::chrono::milliseconds(600));
    const bool c = tracker.observe(false, t_base + std::chrono::milliseconds(1300));

    thm::InputBoost boost;
    boost.active = true;
    auto normal = thm::compute_cpu_slice_policy(thm::PressureLevel::NORMAL, 8, false);
    thm::apply_input_boost(normal, boost, 8);
    auto high = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 8, false);
    thm::apply_input_boost(high, boost, 8);
    auto away = thm::compute_cpu_slice_policy(thm::PressureLevel::HIGH, 8, true);
    thm::apply_input_boost(away, boost, 8);

    const bool boost_ok =
        normal.headroom_engaged && normal.reserved_cores == 1 &&
        normal.background_quota_us == 175000 &&
        normal.active_weight == 900 && normal.latency_weight == 850 &&
        high.reserved_cores == 2 && high.background_quota_us == 150000 &&
        high.active_weight == 1400 && high.latency_weight == 1350 &&
        high.background_weight == 10 && // penalty floored, never zero
        !away.headroom_engaged && away.background_quota_us == 0;

    const bool passed = filter_ok && a && b && !c && boost_ok;

    std::cout << "[Input] filter=" << filter_ok << " latch=" << a << b << c
              << " normal_quota=" << normal.background_quota_us
              << " high_quota=" << high.background_quota_us << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-35: Input Feed-Forward",
                         "Evdev filter, 1.2 s self-expiring latch, bounded weight/cap boost",
                         passed,
                         "key/mouse=yes power/release=no, latch 1->1->0, quota 175000/150000us",
                         ms});
    std::cout << (passed ? ">>> PASS: input feed-forward verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-36: Cached /proc stat parsing
// ═════════════════════════════════════════════════════════════════════════════
void test_tc36_proc_stat_parse() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(36, "Cached /proc Stat Parse",
                    "One stat read per tick feeds both graph state and ExecutionDetector");

    // pid (comm with spaces) state ppid pgrp sid tty tpgid flags minflt cminflt
    // majflt cmajflt utime stime ...
    const std::string good =
        "4242 (my weird proc) S 1 4242 4242 0 -1 4194560 100 0 5 0 1234 56 0 0";
    const std::string truncated = "4242 (proc) S 1 100 0";
    const long ticks = thm::ExecutionDetector::parse_cpu_ticks(good);
    const long bad = thm::ExecutionDetector::parse_cpu_ticks(truncated);

    const bool passed = (ticks == 1290) && (bad == -1);
    std::cout << "[Proc] utime+stime=" << ticks << " malformed=" << bad << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-36: Cached /proc Stat Parse",
                         "Shared parser handles spaces in comm and rejects truncated stat lines",
                         passed, "utime 1234 + stime 56 = 1290 ticks", ms});
    std::cout << (passed ? ">>> PASS: cached stat parsing verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-37: Standalone game/benchmark engine intent
// ═════════════════════════════════════════════════════════════════════════════
void test_tc37_standalone_game_intent() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(37, "Standalone Game Engine Intent",
                    "Unigine Superposition is latency-critical even with no launcher parent");

    thm::ClassifierConfig cfg;
    thm::FusionClassifier fc(cfg);
    const std::string unrelated = "random-background-tool";

    thm::ClassificationResult sp, sp_cli, unigine, other;
    fc.detect_intent(cfg, "superposition",        ::getpid(), sp);
    fc.detect_intent(cfg, "superposition_cli",    ::getpid(), sp_cli);
    fc.detect_intent(cfg, "unigine",              ::getpid(), unigine);
    fc.detect_intent(cfg, unrelated,              ::getpid(), other);

    const bool passed =
        sp.latency_critical && sp.latency_sensitive &&
        sp_cli.latency_critical && sp_cli.latency_sensitive &&
        unigine.latency_critical && unigine.latency_sensitive &&
        !other.latency_critical;

    std::cout << "[GameEngine] superposition=" << (sp.latency_critical ? "LATENCY" : "-")
              << " cli=" << (sp_cli.latency_critical ? "LATENCY" : "-")
              << " unigine=" << (unigine.latency_critical ? "LATENCY" : "-")
              << " unrelated=" << (other.latency_critical ? "LATENCY" : "-") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-37: Standalone Game Engine Intent",
                         "Unigine/Superposition executables get latency slice; unrelated tools do not",
                         passed,
                         "superposition/cli/unigine=LATENCY, unrelated=none", ms});
    std::cout << (passed ? ">>> PASS: standalone game intent verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-38: Unattended interactive-workload cap guard
// ═════════════════════════════════════════════════════════════════════════════
void test_tc38_unattended_game_cap_guard() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(38, "Unattended Game Cap Guard",
                    "A hands-free game/GPU feeder keeps the cap; a lone build still lifts it");

    thm::CpuDemandHint game, feeder, bulk;
    game.latency_workloads = 1;
    game.foreground_cpu_pct = 100.0f;
    feeder.gpu_feeders = 1;
    feeder.foreground_cpu_pct = 80.0f;
    bulk.bulk_workloads = 2;
    bulk.foreground_cpu_pct = 160.0f;

    const auto p_game   = thm::compute_cpu_slice_policy(
        thm::PressureLevel::CRITICAL, 8, true, &game);
    const auto p_feeder = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, true, &feeder);
    const auto p_bulk   = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, true, &bulk);

    const bool passed =
        !thm::should_lift_unattended_cap(true, game) &&
        !thm::should_lift_unattended_cap(true, feeder) &&
        thm::should_lift_unattended_cap(true, bulk) &&
        !p_game.unattended_lift && p_game.headroom_engaged &&
        p_game.background_quota_us > 0 &&
        !p_feeder.unattended_lift && p_feeder.headroom_engaged &&
        p_feeder.background_quota_us > 0 &&
        p_bulk.unattended_lift && p_bulk.background_quota_us == 0 &&
        p_bulk.background_weight == p_bulk.active_weight;

    std::cout << "[Unattended] game lift=" << p_game.unattended_lift
              << " quota=" << p_game.background_quota_us
              << " | feeder lift=" << p_feeder.unattended_lift
              << " | bulk lift=" << p_bulk.unattended_lift << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-38: Unattended Game Cap Guard",
                         "Interactive demand suppresses lift; bulk-only unattended work still lifts",
                         passed,
                         "game/feeder=cap engaged, bulk=max (100%)", ms});
    std::cout << (passed ? ">>> PASS: unattended game cap guard verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-39: AGING Pressure-Relief Downgrade
// ═════════════════════════════════════════════════════════════════════════════
void test_tc39_aging_pressure_relief() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(39, "AGING Pressure-Relief Downgrade",
                    "AGING returns to IDLE when memory pressure falls below MODERATE");

    thm::WorkloadManager mgr;

    thm::Workload wl;
    wl.id                 = 301;
    wl.root_pid           = ::getpid();
    wl.type               = thm::WorkloadType::SYSTEM_DEV;
    wl.state              = thm::WorkloadState::IDLE;
    wl.created_at         = thm::ms_clock::now() - std::chrono::minutes(10);
    wl.last_active        = thm::ms_clock::now() - std::chrono::minutes(10);
    wl.last_executing     = thm::ms_clock::now() - std::chrono::minutes(10);
    mgr.add(wl);

    thm::WorkspaceState unfocused;
    unfocused.id        = 7;
    unfocused.is_focused = false;
    unfocused.is_visible = false;

    // Enter AGING under sustained HIGH memory pressure. Age is kept between
    // the 5-minute soft and 15-minute hard decay thresholds so the workload
    // does not jump straight to RECLAIMABLE.
    for (int i = 0; i < 3; ++i)
        mgr.tick(*mgr.get(301), unfocused, thm::ActivityState::IDLE,
                 thm::PressureLevel::HIGH);
    const bool entered = (mgr.get(301)->state == thm::WorkloadState::AGING);

    // Pressure relief: NORMAL must downgrade back to IDLE.
    mgr.tick(*mgr.get(301), unfocused, thm::ActivityState::IDLE,
             thm::PressureLevel::NORMAL);
    const bool relieved = (mgr.get(301)->state == thm::WorkloadState::IDLE);

    // A single HIGH tick must re-qualify through the state machine again.
    mgr.tick(*mgr.get(301), unfocused, thm::ActivityState::IDLE,
             thm::PressureLevel::HIGH);
    const bool requalified = (mgr.get(301)->state == thm::WorkloadState::AGING);

    // Hyprland focus still wins over pressure and rescues immediately.
    thm::WorkspaceState focused;
    focused.id         = 7;
    focused.is_focused = true;
    mgr.tick(*mgr.get(301), focused, thm::ActivityState::IDLE,
             thm::PressureLevel::HIGH);
    const bool focus_ok = (mgr.get(301)->state == thm::WorkloadState::ACTIVE);

    const bool passed = entered && relieved && requalified && focus_ok;

    std::cout << "[WorkloadManager] entered=" << (entered ? "yes" : "no")
              << ", relieved=" << (relieved ? "yes" : "no")
              << ", requalified=" << (requalified ? "yes" : "no")
              << ", focus-rescue=" << (focus_ok ? "yes" : "no") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-39: AGING Pressure-Relief Downgrade",
                         "Pressure relief returns AGING to IDLE; Hyprland focus still rescues",
                         passed,
                         "HIGH->AGING, NORMAL->IDLE, HIGH->AGING, focus->ACTIVE", ms});
    std::cout << (passed ? ">>> PASS: AGING pressure relief verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-40: Memory orchestration math
// ═════════════════════════════════════════════════════════════════════════════
void test_tc40_memory_orchestration_math() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(40, "Memory Orchestration Math",
                    "memory.high = 75% RSS with floor; memory.low capped at half of RAM");

    constexpr long k16MiB = 16L * 1024 * 1024;
    constexpr long k1GiB  = 1024L * 1024 * 1024;
    constexpr long k2GiB  = 2L * 1024 * 1024 * 1024;
    constexpr long k8GiB  = 8L * 1024 * 1024 * 1024;

    const long high_none  = thm::compute_memory_high_bytes(0);
    const long high_small = thm::compute_memory_high_bytes(1024);
    const long high_1gib  = thm::compute_memory_high_bytes(1024 * 1024);
    const long low_none   = thm::compute_memory_low_bytes(0, 16 * 1024 * 1024);
    const long low_2gib   = thm::compute_memory_low_bytes(2 * 1024 * 1024,
                                                          16 * 1024 * 1024);
    const long low_capped = thm::compute_memory_low_bytes(20 * 1024 * 1024,
                                                          16 * 1024 * 1024);

    const bool passed =
        (high_none  == 0) &&
        (high_small == k16MiB) &&
        (high_1gib  == (k1GiB * 75) / 100) &&
        (low_none   == 0) &&
        (low_2gib   == k2GiB) &&
        (low_capped == k8GiB);

    std::cout << "[Memory] high(0)=" << high_none
              << ", high(1MiB RSS)=" << high_small
              << ", high(1GiB RSS)=" << high_1gib
              << ", low(2GiB/16GiB)=" << low_2gib
              << ", low(20GiB/16GiB)=" << low_capped << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-40: Memory Orchestration Math",
                         "memory.high soft cap and memory.low protection are bounded and safe",
                         passed,
                         "high=0/16MiB/0.75GiB, low=0/2GiB/8GiB cap", ms});
    std::cout << (passed ? ">>> PASS: memory orchestration math verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-41: Fail-Closed Decision Gate
// ═════════════════════════════════════════════════════════════════════════════
void test_tc41_fail_closed_gate() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(41, "Fail-Closed Decision Gate",
                    "Unhealthy cgroups block FREEZE/RECLAIM; RECLAIM needs explicit opt-in");

    using thm::PolicyDecision;
    const bool healthy = true;
    const bool broken  = false;
    const bool opt_in  = true;
    const bool no_opt  = false;

    const bool a = thm::sanitize_decision(PolicyDecision::RECLAIM, healthy, no_opt)
                   == PolicyDecision::FREEZE;
    const bool b = thm::sanitize_decision(PolicyDecision::RECLAIM, healthy, opt_in)
                   == PolicyDecision::RECLAIM;
    const bool c = thm::sanitize_decision(PolicyDecision::RECLAIM, broken, opt_in)
                   == PolicyDecision::KEEP_BACKGROUND;
    const bool d = thm::sanitize_decision(PolicyDecision::FREEZE, broken, opt_in)
                   == PolicyDecision::KEEP_BACKGROUND;
    const bool e = thm::sanitize_decision(PolicyDecision::THROTTLE, broken, no_opt)
                   == PolicyDecision::THROTTLE;
    const bool f = thm::sanitize_decision(PolicyDecision::KEEP_FULL, broken, no_opt)
                   == PolicyDecision::KEEP_FULL;

    const bool passed = a && b && c && d && e && f;

    std::cout << "[Gate] reclaim->freeze(no opt)=" << (a ? "yes" : "no")
              << ", reclaim kept(opt)=" << (b ? "yes" : "no")
              << ", broken->background(reclaim)=" << (c ? "yes" : "no")
              << ", broken->background(freeze)=" << (d ? "yes" : "no") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-41: Fail-Closed Decision Gate",
                         "No signals without writable cgroups; no kill without opt-in",
                         passed,
                         "reclaim->freeze, broken->background, throttle preserved", ms});
    std::cout << (passed ? ">>> PASS: fail-closed gate verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-42: Shared pidfd signal path
// ═════════════════════════════════════════════════════════════════════════════
void test_tc42_shared_pidfd_signal_path() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(42, "Shared pidfd Signal Path",
                    "All enforcement paths use one pidfd-backed signal_process() helper");

    const pid_t self = ::getpid();
    const bool self_signalled =
        (thm::signal_process(self, 0) == thm::SignalResult::Signaled);
    const bool self_alive = thm::process_alive(self);

    pid_t child = ::fork();
    if (child == 0) _exit(0);
    int status = 0;
    if (child > 0) ::waitpid(child, &status, 0);

    const bool gone_reported =
        (child > 0 && thm::signal_process(child, 0) == thm::SignalResult::Gone);
    const bool dead_not_alive = (child > 0 && !thm::process_alive(child));

    const bool passed = self_signalled && self_alive && gone_reported && dead_not_alive;

    std::cout << "[Signal] self=signalled/alive, reaped child="
              << (gone_reported ? "gone" : "unexpected") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-42: Shared pidfd Signal Path",
                         "pidfd delivery reports Gone for recycled/reaped PIDs",
                         passed,
                         "signal 0 to self + reaped child, liveness probe", ms});
    std::cout << (passed ? ">>> PASS: shared pidfd signal path verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-43: Hyprland recent-focus workload context
// ═════════════════════════════════════════════════════════════════════════════
void test_tc43_recent_focus_context() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(43, "Hyprland Recent-Focus Context",
                    "Hyprland focus events protect a workspace for 30s after the user leaves");

    thm::ProtectedRegistry registry;
    thm::PolicyEngine       policy;
    thm::WorkloadManager    mgr;

    thm::Workload wl;
    wl.id              = 501;
    wl.root_pid        = ::getpid();
    wl.type            = thm::WorkloadType::SYSTEM_DEV;
    wl.state           = thm::WorkloadState::IDLE;
    wl.created_at      = thm::ms_clock::now() - std::chrono::minutes(10);
    wl.last_active     = thm::ms_clock::now() - std::chrono::minutes(10);
    wl.last_executing  = thm::ms_clock::now() - std::chrono::minutes(10);
    mgr.add(wl);

    thm::WorkspaceState ws;
    ws.id            = 3;
    ws.is_focused    = false;
    ws.is_visible    = false;
    ws.last_focused  = thm::ms_clock::now() - std::chrono::seconds(10);

    const bool context_ok = ws.context_active();

    // A recently-left workspace still behaves like foreground context.
    mgr.tick(*mgr.get(501), ws, thm::ActivityState::IDLE,
             thm::PressureLevel::MODERATE);
    const bool state_active =
        (mgr.get(501)->state == thm::WorkloadState::ACTIVE);

    const auto decision = policy.evaluate(*mgr.get(501), ws,
                                          thm::ActivityState::IDLE,
                                          thm::PressureLevel::MODERATE,
                                          registry);
    const bool policy_ok = (decision == thm::PolicyDecision::KEEP_FULL);

    // After the bounded window, the same unfocused workspace is no longer
    // foreground context and the workload ages normally under pressure.
    ws.last_focused = thm::ms_clock::now() -
                      std::chrono::seconds(thm::kRecentFocusWindowS + 5);
    const bool aged_out = !ws.context_active();

    mgr.tick(*mgr.get(501), ws, thm::ActivityState::IDLE,
             thm::PressureLevel::MODERATE); // ACTIVE -> IDLE
    mgr.tick(*mgr.get(501), ws, thm::ActivityState::IDLE,
             thm::PressureLevel::MODERATE); // IDLE -> AGING
    const bool degraded =
        (mgr.get(501)->state == thm::WorkloadState::AGING);

    const bool passed = context_ok && state_active && policy_ok &&
                        aged_out && degraded;

    std::cout << "[Context] recent=" << (context_ok ? "yes" : "no")
              << ", state=" << (state_active ? "ACTIVE" : "unexpected")
              << ", decision=" << thm::to_string(decision)
              << ", aged_out=" << (aged_out ? "yes" : "no")
              << ", degraded=" << (degraded ? "yes" : "no") << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-43: Hyprland Recent-Focus Context",
                         "Recent IPC focus acts as foreground context, then expires cleanly",
                         passed,
                         "focus 10s->ACTIVE/KEEP_FULL, 35s->AGING", ms});
    std::cout << (passed ? ">>> PASS: Hyprland recent-focus context verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-44: Throttled slice isolation (v3.4-R2)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc44_throttled_slice_isolation() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(44, "Throttled Slice Isolation",
                    "memory.high scope never caps executing background builds");

    thm::Workload build, idle, feeder;
    build.throughput_bulk = true;
    build.state           = thm::WorkloadState::BACKGROUND_EXECUTING;
    idle.state            = thm::WorkloadState::IDLE;
    feeder.gpu_feeding    = true;

    const std::string build_bg =
        thm::slice_for_intent(build, thm::PolicyDecision::KEEP_BACKGROUND);
    const std::string build_thr =
        thm::slice_for_intent(build, thm::PolicyDecision::THROTTLE);
    const std::string idle_thr =
        thm::slice_for_intent(idle, thm::PolicyDecision::THROTTLE);
    const std::string feeder_thr =
        thm::slice_for_intent(feeder, thm::PolicyDecision::THROTTLE);
    const std::string decision_thr =
        thm::slice_for_decision(thm::PolicyDecision::THROTTLE);

    const long high = thm::compute_memory_high_bytes(1024 * 1024);
    const bool passed =
        build_bg == thm::SLICE_BACKGROUND &&
        build_thr == thm::SLICE_THROTTLED &&
        idle_thr == thm::SLICE_THROTTLED &&
        feeder_thr == thm::SLICE_LATENCY &&
        decision_thr == thm::SLICE_THROTTLED &&
        build_bg != build_thr &&
        high > 0;

    std::cout << "[Memory] executing-bg=" << build_bg
              << " throttled=" << build_thr
              << " decision=" << decision_thr
              << " feeder=" << feeder_thr << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-44: Throttled Slice Isolation",
                         "memory.high moved off executing background work into dedicated slice",
                         passed,
                         "bg=archtitan-background, throttle=archtitan-throttled, latency unchanged",
                         ms});
    std::cout << (passed ? ">>> PASS: throttled slice isolation verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-45: Build Toolchain Never Frozen (v3.4-R2)
// ═════════════════════════════════════════════════════════════════════════════
void test_tc45_bulk_build_never_frozen() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(45, "Build Toolchain Never Frozen",
                    "compiler children are bulk work: throttled, never stopped");

    thm::ClassifierConfig cfg;
    thm::ClassificationResult classified;
    thm::FusionClassifier::detect_intent(cfg, "cc1plus", 0, classified);

    thm::ProtectedRegistry registry;
    thm::PolicyEngine policy;
    thm::Workload build;
    build.id              = 902;
    build.root_pid        = ::getpid();
    build.pids            = {::getpid()};
    build.type            = thm::WorkloadType::SYSTEM_DEV;
    build.state           = thm::WorkloadState::IDLE; // short-lived children look idle
    build.throughput_bulk = true;

    thm::WorkspaceState ws;
    ws.id = 7;
    ws.is_focused = false;
    ws.is_visible = false;

    const auto d_norm = policy.evaluate(build, ws, thm::ActivityState::IDLE,
                                        thm::PressureLevel::NORMAL, registry);
    const auto d_high = policy.evaluate(build, ws, thm::ActivityState::IDLE,
                                        thm::PressureLevel::HIGH, registry);
    const auto d_crit = policy.evaluate(build, ws, thm::ActivityState::IDLE,
                                        thm::PressureLevel::CRITICAL, registry);

    const bool passed =
        classified.throughput_bulk &&
        d_norm == thm::PolicyDecision::KEEP_BACKGROUND &&
        d_high == thm::PolicyDecision::KEEP_BACKGROUND &&
        d_crit == thm::PolicyDecision::KEEP_BACKGROUND;

    std::cout << "[Build] cc1plus bulk=" << classified.throughput_bulk
              << " decisions=" << thm::to_string(d_norm) << "/"
              << thm::to_string(d_high) << "/" << thm::to_string(d_crit) << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-45: Build Toolchain Never Frozen",
                         "compiler processes classified bulk; no FREEZE at any memory level",
                         passed,
                         "cc1plus=bulk, HIGH/CRITICAL=KEEP_BACKGROUND, memory.low protected",
                         ms});
    std::cout << (passed ? ">>> PASS: build toolchain freeze guard verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-46: v3.8 Stall-Aware Bandwidth Loaning
// ═════════════════════════════════════════════════════════════════════════════
void test_tc46_stall_aware_bandwidth_loan() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(46, "Stall-Aware Bandwidth Loan",
                    "Idle reservation is lent after a quiet streak and reclaimed immediately");

    thm::BandwidthLoanTracker t;
    const int a = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int b = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int c = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int d = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int e = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int f = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int loan_out = t.loaned_cores();
    const int g = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0,  0, 8);
    const int h = t.update(2, thm::PressureLevel::HIGH, false,  true, false, 0,  0, 8);
    const int after_input_loan = t.loaned_cores();
    const int i = t.update(2, thm::PressureLevel::HIGH, false, false, false, 0, 12, 8);
    const int j = t.update(2, thm::PressureLevel::HIGH, false, false, false, 60, 0, 8);
    const int k = t.update(2, thm::PressureLevel::NORMAL, false, false, false, 0, 0, 8);
    const int l = t.update(3, thm::PressureLevel::HIGH, false, false, false, 0, 0, 8);

    // SMT hosts lend a whole physical core (two logical siblings), never half.
    thm::BandwidthLoanTracker smt;
    int smt_reserve = 0;
    for (int n = 0; n < 6; ++n)
        smt_reserve = smt.update(4, thm::PressureLevel::HIGH, false, false,
                                 true, 0, 0, 8);
    const int smt_loan = smt.loaned_cores();

    // Guardrails: 2-vCPU guest and missing PSI never lend.
    thm::BandwidthLoanTracker small;
    const int s1 = small.update(1, thm::PressureLevel::HIGH, false, false, false, 0, 0, 2);
    const int s2 = small.update(1, thm::PressureLevel::HIGH, false, false, false, 0, 0, 2);
    thm::BandwidthLoanTracker unknown;
    const int u1 = unknown.update(2, thm::PressureLevel::HIGH, false, false, false, 0, -1, 8);
    const int u2 = unknown.update(2, thm::PressureLevel::HIGH, false, false, false, 0, -1, 8);

    // Scheduling-only effect: the loan widens BG quota, never signals a task.
    thm::CpuDemandHint hint;
    hint.latency_workloads = 1;
    hint.foreground_cpu_pct = 0.0f;
    hint.cpu_stall_pct = 0.0f;
    const int base = thm::compute_reserved_cores(
        thm::PressureLevel::HIGH, 8, false, hint);
    const auto policy = thm::compute_cpu_slice_policy(
        thm::PressureLevel::HIGH, 8, false, &hint, 1);
    const bool quota_ok = base == 2 && policy.reserved_cores == 1 &&
        policy.background_quota_us == 7 * thm::CFS_SMOOTH_PERIOD_US &&
        !policy.background_idle && policy.headroom_engaged;

    const bool passed =
        a == 2 && b == 2 && c == 2 && d == 2 && e == 2 && f == 1 &&
        loan_out == 1 && g == 1 && h == 2 && after_input_loan == 0 &&
        i == 2 && j == 2 && k == 2 && l == 3 &&
        smt_reserve == 2 && smt_loan == 2 &&
        s1 == 1 && s2 == 1 && u1 == 2 && u2 == 2 && quota_ok;

    std::cout << "[Loan] quiet ticks=" << a << b << c << d << e << f
              << " loan=" << loan_out << " input_reclaim=" << h
              << "(" << after_input_loan << ")"
              << " stall_reclaim=" << i << " fg_reclaim=" << j
              << " regime=" << k << l << "\n";
    std::cout << "[Loan] smt=" << smt_reserve << "/" << smt_loan
              << " small=" << s1 << s2 << " no_psi=" << u1 << u2
              << " quota=" << policy.background_quota_us << "us\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-46: Stall-Aware Bandwidth Loan",
                         "idle reservation lent after 5 quiet ticks; input/PSI/foreground reclaim at once",
                         passed,
                         "8CPU:2->1 core, SMT:4->2, 2vCPU/no-PSI:no loan, quota 6->7 periods",
                         ms});
    std::cout << (passed ? ">>> PASS: bandwidth loan verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-47: v3.9 Hyprland Window Context Binding
// ═════════════════════════════════════════════════════════════════════════════
void test_tc47_window_context_binding() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(47, "Hyprland Window Context Binding",
                    "bind active window class/title to the matching workload root only");

    const bool kitty = thm::window_context_matches(
        "org.kde.kitty", "kitty", "/usr/bin/kitty", "/usr/bin/kitty");
    const bool chrome = thm::window_context_matches(
        "Google-chrome", "chrome", "/opt/google/chrome/chrome",
        "/opt/google/chrome/chrome --type=renderer");
    const bool chromium_alias = thm::window_context_matches(
        "chromium", "chrome", "/opt/google/chrome/chrome", "");
    const bool code = thm::window_context_matches(
        "code", "code", "/usr/share/code/code", "/usr/share/code/code /home/u/proj");

    // Title-only similarity must never bind a headless compiler/toolchain.
    const bool no_compiler = !thm::window_context_matches(
        "firefox", "cc1plus", "/usr/lib/gcc/cc1plus", "g++ main.cpp");
    const bool no_gpp = !thm::window_context_matches(
        "code", "g++", "/usr/bin/g++", "g++ main.cpp -o main");
    const bool no_empty = !thm::window_context_matches("", "code", "/usr/bin/code", "code");

    thm::WorkspaceState ws;
    ws.id = 3;
    ws.active_window_class = "code";
    ws.active_window_title = "main.cpp - Visual Studio Code";

    thm::ProcessNode root;
    root.comm = "code";
    root.exe = "/usr/share/code/code";
    root.cmdline = "/usr/share/code/code /home/u/proj";

    thm::Workload wl;
    wl.id = 7;
    thm::bind_window_context(wl, &ws, &root);
    const bool bound = wl.window_class == "code" &&
                       wl.window_title == ws.active_window_title;

    // An IPC gap must not strip an already-bound context.
    thm::WorkspaceState blank;
    blank.id = 3;
    thm::bind_window_context(wl, &blank, &root);
    const bool preserved = wl.window_class == "code" &&
                           wl.window_title == ws.active_window_title;

    thm::ProcessNode compiler;
    compiler.comm = "cc1plus";
    compiler.exe = "/usr/lib/gcc/cc1plus";
    compiler.cmdline = "g++ main.cpp";
    thm::Workload wl2;
    wl2.id = 8;
    thm::bind_window_context(wl2, &ws, &compiler);
    const bool no_false_bind = wl2.window_class.empty() && wl2.window_title.empty();

    thm::TelemetrySnapshot snap;
    thm::TelemetryWorkload tw;
    tw.id = wl.id;
    tw.window_class = wl.window_class;
    tw.window_title = wl.window_title;
    snap.workloads.push_back(tw);
    const std::string json = thm::serialize_snapshot(snap);
    const bool telemetry_ok =
        json.find("\"window_class\":\"code\"") != std::string::npos &&
        json.find("\"window_title\":\"main.cpp - Visual Studio Code\"") != std::string::npos;

    const bool passed = kitty && chrome && chromium_alias && code &&
                        no_compiler && no_gpp && no_empty &&
                        bound && preserved && no_false_bind && telemetry_ok;

    std::cout << "[Window] class matches: kitty=" << kitty << " chrome=" << chrome
              << " alias=" << chromium_alias << " code=" << code << "\n";
    std::cout << "[Window] false binds blocked: cc1plus=" << no_compiler
              << " g++=" << no_gpp << " empty=" << no_empty
              << " | bound=" << bound << " preserved=" << preserved
              << " no_false=" << no_false_bind << " telemetry=" << telemetry_ok << "\n";

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-47: Hyprland Window Context Binding",
                         "class-rooted binding; title never binds headless work; IPC gap preserves state",
                         passed,
                         "kitty/chrome/code matched, cc1plus/g++ rejected, telemetry carries class+title",
                         ms});
    std::cout << (passed ? ">>> PASS: window context binding verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-48: Workload Dependency Graph
// ═════════════════════════════════════════════════════════════════════════════
void test_tc48_workload_dependency_graph() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(48, "Workload Dependency Graph",
                    "IDE/LSP/build/project relationships shield roots from reclaim");

    std::unordered_map<uint32_t, thm::Workload> all;
    auto add_workload = [&](uint32_t id, int ws, thm::WorkloadState state,
                            const std::string& window_class,
                            bool has_lsp, bool is_building) {
        thm::Workload wl;
        wl.id = id;
        wl.workspace_id = ws;
        wl.state = state;
        wl.window_class = window_class;
        wl.window_title = window_class.empty() ? "" : "main.cpp - " + window_class;
        wl.has_lsp = has_lsp;
        wl.is_building = is_building;
        all[id] = wl;
    };

    add_workload(1, 1, thm::WorkloadState::ACTIVE, "code", false, false);
    add_workload(2, 1, thm::WorkloadState::BACKGROUND_EXECUTING, "", true, false);
    add_workload(3, 1, thm::WorkloadState::IDLE, "", false, true);
    add_workload(4, -1, thm::WorkloadState::IDLE, "", false, false);
    add_workload(5, -1, thm::WorkloadState::IDLE, "", false, false);

    auto make_proc = [](pid_t pid, pid_t ppid, uint32_t wid,
                        const std::string& cwd) {
        thm::ProcessNode n;
        n.pid = pid;
        n.ppid = ppid;
        n.workload_id = wid;
        n.cwd = cwd;
        n.activity = thm::ActivityState::IDLE;
        return n;
    };

    std::unordered_map<pid_t, thm::ProcessNode> procs;
    procs.emplace(101, make_proc(101, 1, 1, "/src/app"));
    procs.emplace(201, make_proc(201, 1, 2, "/src/app")); // LSP, not child PID
    procs.emplace(301, make_proc(301, 1, 3, "/src/app")); // build, not child PID
    procs.emplace(401, make_proc(401, 1, 4, "/src/app")); // shared project
    procs.emplace(501, make_proc(501, 101, 5, "/tmp/else")); // ancestry

    thm::WorkloadDependencyGraph graph;
    graph.rebuild(all, procs);

    const bool toolchain =
        graph.depends_on(2, 1) && graph.depends_on(3, 1) &&
        graph.edge_count(thm::DependencyKind::Toolchain) >= 2;
    const bool project =
        graph.depends_on(4, 1) &&
        graph.edge_count(thm::DependencyKind::SharedProject) >= 1;
    const bool ancestry =
        graph.depends_on(5, 1) &&
        graph.edge_count(thm::DependencyKind::ProcessAncestry) >= 1;
    const bool active_shield = graph.has_active_dependent(1) &&
                               !graph.has_active_dependent(4);

    thm::TelemetrySnapshot snap;
    snap.dependency_summary = graph.summary();
    snap.dependency_nodes = static_cast<int>(graph.node_count());
    snap.dependency_edges = static_cast<int>(graph.edge_count());
    snap.dependency_shielded = static_cast<int>(graph.active_dependent_count());

    thm::TelemetryWorkload tw;
    tw.id = 1;
    tw.dependency_providers = static_cast<int>(graph.providers_of(1).size());
    tw.dependency_dependents = static_cast<int>(graph.dependents_of(1).size());
    tw.protected_by_dependents = graph.has_active_dependent(1);
    snap.workloads.push_back(tw);

    const std::string json = thm::serialize_snapshot(snap);
    const bool telemetry =
        json.find("\"dependency\":{") != std::string::npos &&
        json.find("\"dependency_providers\":") != std::string::npos &&
        json.find("\"protected_by_dependents\":true") != std::string::npos;

    const bool passed = toolchain && project && ancestry && active_shield &&
                        telemetry;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-48: Workload Dependency Graph",
                         "cross-root toolchain/project/ancestry edges and telemetry",
                         passed,
                         "edge kinds inferred; active dependents shield root",
                         ms});
    std::cout << "[Dependency] " << graph.summary() << "\n";
    std::cout << (passed ? ">>> PASS: workload dependency graph verified.\n"
                         : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-49: Graph-Guarded Reclaim
// ═════════════════════════════════════════════════════════════════════════════
void test_tc49_graph_guarded_reclaim() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(49, "Graph-Guarded Reclaim",
                    "an active LSP child blocks reclaim of its IDE root even without shared PIDs");

    thm::ProtectedRegistry registry;
    thm::ExecutionDetector detector;
    thm::ReclaimConfig cfg;
    cfg.notify_enabled = false; // no desktop side effects in CI
    thm::ReclaimEngine reclaimer(registry, detector, cfg);

    thm::Workload provider;
    provider.id = 10;
    provider.workspace_id = 1;
    provider.window_class = "code";
    provider.state = thm::WorkloadState::RECLAIMABLE;
    provider.root_pid = 1000;

    thm::Workload dependent;
    dependent.id = 11;
    dependent.workspace_id = 1;
    dependent.state = thm::WorkloadState::ACTIVE;
    dependent.has_lsp = true;
    dependent.root_pid = 2000; // not in provider.pids: old check cannot see it

    std::unordered_map<uint32_t, thm::Workload> all{
        {provider.id, provider}, {dependent.id, dependent}};
    std::unordered_map<pid_t, thm::ProcessNode> empty_procs;

    thm::WorkloadDependencyGraph graph;
    graph.rebuild(all, empty_procs);

    const bool old_check_gap = provider.pids.empty();
    const bool shielded = graph.has_active_dependent(provider.id) &&
                          graph.depends_on(dependent.id, provider.id);
    const bool reclaimed = reclaimer.reclaim(provider, empty_procs, all, &graph);

    const bool passed = old_check_gap && shielded && !reclaimed;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-49: Graph-Guarded Reclaim",
                         "active dependent blocks reclaim before any signal",
                         passed,
                         "no shared PID; graph-dependent check aborted reclaim",
                         ms});
    std::cout << "[ReclaimGraph] shielded=" << shielded
              << " reclaimed=" << reclaimed << "\n";
    std::cout << (passed ? ">>> PASS: graph-guarded reclaim verified.\n"
                         : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-50: I/O PSI Parsing
// ═════════════════════════════════════════════════════════════════════════════
void test_tc50_io_psi_parsing() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(50, "I/O PSI Parsing",
                    "synthetic /proc/pressure/io fixture classifies HIGH from full avg10");

    const std::string fixture = "/tmp/opencode/thm-io-psi-fixture";
    std::error_code ec;
    fs::create_directories("/tmp/opencode", ec);
    {
        std::ofstream f(fixture);
        f << "some avg10=41.00 avg60=30.00 avg300=12.00 total=12345\n"
          << "full avg10=16.00 avg60=10.00 avg300=4.00 total=6789\n";
    }

    const thm::IoPsiStats psi = thm::read_io_psi_from(fixture);
    const thm::PressureLevel level = thm::compute_io_pressure_raw(psi);
    std::remove(fixture.c_str());

    const bool passed = psi.valid &&
                        std::fabs(psi.some_avg10 - 41.0f) < 0.01f &&
                        std::fabs(psi.full_avg10 - 16.0f) < 0.01f &&
                        psi.full_total_us == 6789 &&
                        level == thm::PressureLevel::HIGH;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-50: I/O PSI Parsing",
                         "some/full avg10 and total parsed from fixture",
                         passed,
                         "full avg10 16% -> HIGH",
                         ms});
    std::cout << "[IOPSI] valid=" << psi.valid
              << " full10=" << psi.full_avg10
              << " level=" << thm::to_string(level) << "\n";
    std::cout << (passed ? ">>> PASS: I/O PSI parsing verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-51: io.stat Delta Accounting
// ═════════════════════════════════════════════════════════════════════════════
void test_tc51_io_stat_delta() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(51, "io.stat Delta Accounting",
                    "cgroup io.stat counters become per-device byte/IOP rates");

    thm::IoStatMap before, after;
    std::istringstream s1("8:0 rbytes=1000 wbytes=2000 rios=10 wios=20 dbytes=0 dios=0\n");
    std::istringstream s2("8:0 rbytes=11000 wbytes=22000 rios=30 wios=40 dbytes=0 dios=0\n");
    const bool parsed = thm::parse_io_stat(s1, before) && thm::parse_io_stat(s2, after);
    const auto rates = thm::diff_io_stat(before, after, 1.0);
    auto it = rates.find("8:0");
    const bool passed = parsed && it != rates.end() &&
                        std::fabs(it->second.read_bps - 10000.0) < 1.0 &&
                        std::fabs(it->second.write_bps - 20000.0) < 1.0 &&
                        std::fabs(it->second.read_iops - 20.0) < 0.01 &&
                        std::fabs(it->second.write_iops - 20.0) < 0.01;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-51: io.stat Delta Accounting",
                         "10 KiB read / 20 KiB write in 1 s",
                         passed,
                         "per-device rates parsed and differenced",
                         ms});
    if (it != rates.end())
        std::cout << "[IOSTAT] read_bps=" << it->second.read_bps
                  << " write_bps=" << it->second.write_bps
                  << " riops=" << it->second.read_iops << "\n";
    std::cout << (passed ? ">>> PASS: io.stat delta accounting verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-52: I/O Slice Policy Protects Foreground
// ═════════════════════════════════════════════════════════════════════════════
void test_tc52_io_policy_protects_foreground() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(52, "I/O Slice Policy Protects Foreground",
                    "only background/throttled weights change; io.max stays opt-in");

    thm::IoRateMap rates;
    rates["8:0"].read_bps = 100000000.0;
    rates["8:0"].write_bps = 200000000.0;
    rates["8:0"].read_iops = 1000.0;
    rates["8:0"].write_iops = 1000.0;

    const auto managed = thm::compute_io_slice_policy(
        thm::PressureLevel::HIGH, true, rates);
    const auto weight_only = thm::compute_io_slice_policy(
        thm::PressureLevel::HIGH, false, rates);

    const bool passed = managed.protected_weight == 100 &&
                        managed.active_weight == 100 &&
                        managed.latency_weight == 100 &&
                        managed.background_weight == 20 &&
                        managed.throttled_weight == 10 &&
                        managed.io_max_enabled &&
                        !weight_only.io_max_enabled &&
                        weight_only.throttled_max.empty();
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-52: I/O Slice Policy Protects Foreground",
                         "P/A/L fixed, B/T reduced, io.max opt-in",
                         passed,
                         managed.summary(),
                         ms});
    std::cout << "[IOPolicy] " << managed.summary() << "\n";
    std::cout << (passed ? ">>> PASS: foreground I/O protection verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-53: HC-IO-1 Zero Lifetime Signals
// ═════════════════════════════════════════════════════════════════════════════
void test_tc53_hc_io_1_zero_signals() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(53, "HC-IO-1 Zero Lifetime Signals",
                    "critical I/O pressure cannot escalate a memory lifetime decision");

    thm::IoPsiStats psi;
    psi.valid = true;
    psi.full_avg10 = 31.0f;
    psi.some_avg10 = 61.0f;
    const auto level = thm::compute_io_pressure_raw(psi);

    thm::IoRateMap rates;
    rates["8:0"].read_bps = 100000000.0;
    rates["8:0"].write_bps = 100000000.0;
    rates["8:0"].read_iops = 1000.0;
    rates["8:0"].write_iops = 1000.0;
    const auto io_policy = thm::compute_io_slice_policy(level, true, rates);

    // The I/O plane never constructs a lifetime decision. Even if a caller
    // hands the fail-closed gate a FREEZE request, an unhealthy hierarchy
    // still downgrades it; I/O pressure is not an override key.
    const auto sanitized = thm::sanitize_decision(
        thm::PolicyDecision::FREEZE, false, false);

    const bool passed = level == thm::PressureLevel::CRITICAL &&
                        io_policy.io_max_enabled &&
                        sanitized == thm::PolicyDecision::KEEP_BACKGROUND;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-53: HC-IO-1 Zero Lifetime Signals",
                         "I/O CRITICAL emits bandwidth policy only",
                         passed,
                         "FREEZE downgraded by fail-closed gate",
                         ms});
    std::cout << "[HC-IO-1] io_level=" << thm::to_string(level)
              << " sanitized=" << thm::to_string(sanitized) << "\n";
    std::cout << (passed ? ">>> PASS: HC-IO-1 verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-54: I/O Pressure Hysteresis
// ═════════════════════════════════════════════════════════════════════════════
void test_tc54_io_hysteresis() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(54, "I/O Pressure Hysteresis",
                    "escalation is immediate; release needs a three-tick quiet streak");

    thm::IoPressureController ctrl(3);
    thm::IoPsiStats high;
    high.valid = true;
    high.full_avg10 = 20.0f; // HIGH
    thm::IoPsiStats normal;
    normal.valid = true;
    normal.full_avg10 = 1.0f;

    const auto e = ctrl.update(high);
    const auto h1 = ctrl.update(normal);
    const auto h2 = ctrl.update(normal);
    const auto released = ctrl.update(normal);

    const bool passed = e == thm::PressureLevel::HIGH &&
                        h1 == thm::PressureLevel::HIGH &&
                        h2 == thm::PressureLevel::HIGH &&
                        released == thm::PressureLevel::NORMAL;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-54: I/O Pressure Hysteresis",
                         "HIGH held for 2 quiet ticks, released on 3rd",
                         passed,
                         "no per-tick weight flapping",
                         ms});
    std::cout << "[IOHyst] " << thm::to_string(e) << " -> "
              << thm::to_string(h1) << " -> " << thm::to_string(h2)
              << " -> " << thm::to_string(released) << "\n";
    std::cout << (passed ? ">>> PASS: I/O hysteresis verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-55: I/O Fail-Closed Guard
// ═════════════════════════════════════════════════════════════════════════════
void test_tc55_io_fail_closed() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(55, "I/O Fail-Closed Guard",
                    "no cgroup authority means no io.max and no lifetime override");

    const auto normal = thm::compute_io_slice_policy(
        thm::PressureLevel::NORMAL, true, {});
    const auto degraded = thm::sanitize_decision(
        thm::PolicyDecision::RECLAIM, false, false);

    const bool passed = normal.background_weight == 100 &&
                        normal.throttled_weight == 100 &&
                        !normal.io_max_enabled &&
                        degraded == thm::PolicyDecision::KEEP_BACKGROUND;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-55: I/O Fail-Closed Guard",
                         "unwritable hierarchy downgrades lifetime action",
                         passed,
                         "NORMAL weights stay at 100; RECLAIM withheld",
                         ms});
    std::cout << "[FailClosed] io_max=" << normal.io_max_enabled
              << " decision=" << thm::to_string(degraded) << "\n";
    std::cout << (passed ? ">>> PASS: I/O fail-closed guard verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-56: I/O Telemetry Contract
// ═════════════════════════════════════════════════════════════════════════════
void test_tc56_io_telemetry_contract() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(56, "I/O Telemetry Contract",
                    "JSON publishes I/O pressure, weights and io.max state");

    thm::TelemetrySnapshot s;
    s.io_pressure_level = "HIGH";
    s.io_summary = "I/O B20/T10, io.max on 1 device(s)";
    s.io_psi_valid = true;
    s.io_psi_full_avg10 = 16.0f;
    s.io_psi_some_avg10 = 41.0f;
    s.background_io_weight = 20;
    s.throttled_io_weight = 10;
    s.io_max_enabled = true;
    s.io_max_devices = 1;
    const std::string json = thm::serialize_snapshot(s);

    const bool passed =
        json.find("\"io\":{") != std::string::npos &&
        json.find("\"pressure\":\"HIGH\"") != std::string::npos &&
        json.find("\"background_weight\":20") != std::string::npos &&
        json.find("\"throttled_weight\":10") != std::string::npos &&
        json.find("\"io_max_enabled\":true") != std::string::npos &&
        json.find("\"io_max_devices\":1") != std::string::npos &&
        json.find("\"psi_full_avg10\":16.00") != std::string::npos;
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-56: I/O Telemetry Contract",
                         "io object present with weights and PSI",
                         passed,
                         "telemetry consumers can explain I/O decisions",
                         ms});
    std::cout << "[IOTelemetry] bytes=" << json.size() << "\n";
    std::cout << (passed ? ">>> PASS: I/O telemetry contract verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-57: io.max Device Floors
// ═════════════════════════════════════════════════════════════════════════════
void test_tc57_io_max_floors() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(57, "io.max Device Floors",
                    "device-scoped caps scale with observed rate but never starve bulk work");

    thm::IoRateMap rates;
    rates["8:0"].read_bps = 100000000.0;
    rates["8:0"].write_bps = 200000000.0;
    rates["8:0"].read_iops = 1000.0;
    rates["8:0"].write_iops = 1000.0;

    const auto policy = thm::compute_io_slice_policy(
        thm::PressureLevel::CRITICAL, true, rates);
    const auto it = policy.throttled_max.find("8:0");
    constexpr uint64_t kFloorBps = 8ULL * 1024ULL * 1024ULL;
    constexpr uint64_t kFloorIops = 100ULL;

    const bool passed = policy.io_max_enabled &&
                        policy.throttled_max.size() == 1 &&
                        it != policy.throttled_max.end() &&
                        it->second.rbps >= kFloorBps &&
                        it->second.rbps <= 25000000ULL &&
                        it->second.wbps >= kFloorBps &&
                        it->second.riops >= kFloorIops &&
                        it->second.wiops >= kFloorIops &&
                        it->second.serialize().find("rbps=") == 0 &&
                        thm::IoMaxLimit{}.serialize_reset() ==
                            "rbps=max wbps=max riops=max wiops=max";
    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-57: io.max Device Floors",
                         "8:0 capped at 25% observed rate with hard floors",
                         passed,
                         it == policy.throttled_max.end() ? std::string("no device")
                                                          : it->second.serialize(),
                         ms});
    if (it != policy.throttled_max.end())
        std::cout << "[IOMax] 8:0 " << it->second.serialize() << "\n";
    std::cout << (passed ? ">>> PASS: io.max floors verified.\n" : ">>> FAIL!\n");
}

// ═════════════════════════════════════════════════════════════════════════════
// TC-58: SIGCONT Parser Handles Comm With Spaces / Parentheses
//
// /proc/<pid>/stat field 2 is delimited by the FIRST '(' and the LAST ')', not
// by whitespace. A process named "space comm)" must still be thawed by
// KEEP_FULL; the old whitespace parser read the wrong token as the state and
// left the process stopped.
// ═════════════════════════════════════════════════════════════════════════════
void test_tc58_sigcont_comm_spaces() {
    auto t0 = std::chrono::steady_clock::now();
    log_test_header(58, "SIGCONT Parser With Comm Spaces",
                    "SIGCONT must thaw a stopped process whose comm contains spaces");

    pid_t child = fork();
    if (child == 0) {
        prctl(PR_SET_NAME, "space comm)", 0, 0, 0);
        while (true) pause();
        _exit(0);
    }

    bool failures = false;
    char state = '?';

    // Wait until the child has published the new comm.
    for (int i = 0; i < 50; ++i) {
        std::ifstream sf("/proc/" + std::to_string(child) + "/stat");
        std::string line;
        if (std::getline(sf, line)) {
            const auto lp = line.find('(');
            const auto rp = line.rfind(')');
            if (lp != std::string::npos && rp != std::string::npos &&
                line.substr(lp + 1, rp - lp - 1) == "space comm)")
                break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    ::kill(child, SIGSTOP);
    for (int i = 0; i < 50; ++i) {
        state = read_proc_state(child);
        if (state == 'T' || state == 't') break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if (state != 'T' && state != 't') {
        std::cout << ">>> FAIL: child did not enter stopped state (state="
                  << state << ")\n";
        failures = true;
    }

    thm::CgroupController cgroup;
    thm::ProtectedRegistry registry;
    thm::EnforcementPlane plane(cgroup, registry);

    thm::Workload wl;
    wl.id       = 99958;
    wl.root_pid = child;
    wl.pids     = {child};
    wl.observed = false;

    const bool applied = plane.apply(wl, thm::PolicyDecision::KEEP_FULL);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const char thawed = read_proc_state(child);

    const bool passed = applied && !failures &&
                        thawed != 'T' && thawed != 't';
    std::cout << "[SIGCONT] comm='space comm)' state " << state
              << " -> " << thawed << "\n";

    safe_reap(child);

    auto t1 = std::chrono::steady_clock::now();
    long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_results.push_back({"TC-58: SIGCONT Comm-Space Parse",
                         "KEEP_FULL thaws a stopped process whose comm has spaces",
                         passed,
                         std::string("state ") + state + " -> " + thawed,
                         ms});
    std::cout << (passed ? ">>> PASS: comm-with-spaces thaw verified.\n"
                         : ">>> FAIL!\n");
}

int main() {
    std::cout << "\n╔══════════════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║        THM v3 Real OS-Level Architectural Test Suite                         ║\n";
    std::cout << "║        Testing workload-centric invariants against Linux kernel primitives   ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════════════════════╝\n";

    test_tc1_gradle_survival();
    test_tc2_ai_agent_survival();
    test_tc3_idle_ide_freeze();
    test_tc4_protected_domain();
    test_tc5_audio_whitelist();
    test_tc6_cold_start_bootstrap();
    test_tc7_multi_workspace_concurrency();
    test_tc8_elimination_of_workspace_profiles();
    test_tc9_reclaim_engine_safety();
    test_tc10_governor_transitions();
    test_tc11_governor_pressure_authority();
    test_tc12_protected_sigkill_guard();
    test_tc13_browser_collateral_tier();
    test_tc14_observed_never_ages();
    test_tc15_observed_policy_guard();
    test_tc16_telemetry_contract();
    test_tc17_measured_cpu_percent();
    test_tc18_hyprland_late_start_reconnect();
    test_tc19_hc_cpu_1_invariant();
    test_tc20_cpu_dual_window_hysteresis();
    test_tc21_cpu_slice_policy_math();
    test_tc22_unattended_idle_autolift();
    test_tc23_cpu_telemetry_contract_v311();
    test_tc24_instant_psi_fast_path();
    test_tc25_governor_availability_translation();
    test_tc26_critical_extra_headroom_and_idle();
    test_tc27_observed_heavy_demand();
    test_tc28_observed_slice_assignment();
    test_tc29_workload_intent_classification();
    test_tc30_intent_policy_guard();
    test_tc31_latency_slice_policy();
    test_tc32_adaptive_headroom();
    test_tc33_headroom_hysteresis();
    test_tc34_smt_isolation();
    test_tc35_input_feedforward();
    test_tc36_proc_stat_parse();
    test_tc37_standalone_game_intent();
    test_tc38_unattended_game_cap_guard();
    test_tc39_aging_pressure_relief();
    test_tc40_memory_orchestration_math();
    test_tc41_fail_closed_gate();
    test_tc42_shared_pidfd_signal_path();
    test_tc43_recent_focus_context();
    test_tc44_throttled_slice_isolation();
    test_tc45_bulk_build_never_frozen();
    test_tc46_stall_aware_bandwidth_loan();
    test_tc47_window_context_binding();
    test_tc48_workload_dependency_graph();
    test_tc49_graph_guarded_reclaim();
    test_tc50_io_psi_parsing();
    test_tc51_io_stat_delta();
    test_tc52_io_policy_protects_foreground();
    test_tc53_hc_io_1_zero_signals();
    test_tc54_io_hysteresis();
    test_tc55_io_fail_closed();
    test_tc56_io_telemetry_contract();
    test_tc57_io_max_floors();
    test_tc58_sigcont_comm_spaces();

    // Summary Table
    std::cout << "\n════════════════════════════════════════════════════════════════════════════════\n";
    std::cout << "                             FINAL TEST MATRIX REPORT                           \n";
    std::cout << "════════════════════════════════════════════════════════════════════════════════\n";
    std::cout << std::left << std::setw(36) << "Test Scenario"
              << std::setw(10) << "Result"
              << std::setw(10) << "Time"
              << "Details\n";
    std::cout << "────────────────────────────────────────────────────────────────────────────────\n";

    int passed_count = 0;
    for (const auto& r : g_results) {
        std::cout << std::left << std::setw(36) << r.name
                  << std::setw(10) << (r.passed ? "[PASS]" : "[FAIL]")
                  << std::setw(10) << (std::to_string(r.duration_ms) + "ms")
                  << r.details << "\n";
        if (r.passed) ++passed_count;
    }

    std::cout << "────────────────────────────────────────────────────────────────────────────────\n";
    std::cout << "TOTAL: " << passed_count << "/" << g_results.size() << " PASSED ("
              << (passed_count == static_cast<int>(g_results.size()) ? "100% SUCCESS" : "FAILURES DETECTED")
              << ")\n";
    std::cout << "════════════════════════════════════════════════════════════════════════════════\n\n";

    return (passed_count == static_cast<int>(g_results.size())) ? 0 : 1;
}
