// SPDX-License-Identifier: GPL-3.0-or-later
// titan-sandboxd v2 — ArchTitan OS Hardened Application & AUR Build Sandbox
//
// Defense-in-depth isolation engine combining:
//   1. Linux namespaces (Mount + MS_PRIVATE, PID, User w/ sync pipe, IPC, UTS, optional Net)
//   2. Secret & persistence path masking (~/.ssh, ~/.gnupg, browser profiles, systemd/shell rc)
//   3. Surgical socket forwarding (Wayland + PipeWire ONLY — never raw host D-Bus!)
//   4. Linux Landlock LSM filesystem allowlisting (runtime ABI detection)
//   5. Hardened libseccomp allowlist tiers + TIOCSTI/TIOCLINUX ioctl blocking
//   6. Capability drop + PR_SET_NO_NEW_PRIVS + PR_SET_DUMPABLE(0) + RLIMITs
//   7. Environment secret scrubbing

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <filesystem>
#include <optional>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <cstdlib>

#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sched.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/capability.h>
#include <seccomp.h>

#if __has_include(<linux/landlock.h>)
#include <linux/landlock.h>
#define TITAN_HAS_LANDLOCK_HEADERS 1
#else
#define TITAN_HAS_LANDLOCK_HEADERS 0
#endif

namespace fs = std::filesystem;

extern "C" char** environ;

namespace {

// ─── Policy Model ─────────────────────────────────────────────────────────────

struct Policy {
    std::string name;
    std::string description;
    std::vector<std::string> rw_paths;
    std::vector<std::string> ro_paths;
    bool network_enabled = false;
    bool allow_unix_sockets = true;
    bool desktop_wayland = false;
    bool desktop_pipewire = false;
    bool desktop_pulse = false;
    bool fail_closed = true;
    std::vector<std::string> devices;
    std::string risk_tier = "strict"; // strict | aur-build | medium | low | dev-debug
    std::vector<std::string> allowed_caps;
    uint64_t max_procs = 256;
    uint64_t max_file_mb = 2048;
    uint64_t tmpfs_mb = 512;
};

// Sensitive host paths that are NEVER exposed inside a sandbox, even if
// a caller passes PROJECT_DIR=$HOME.
const std::vector<std::string>& sensitive_home_subpaths() {
    static const std::vector<std::string> paths = {
        ".ssh",
        ".gnupg",
        ".aws",
        ".kube",
        ".docker",
        ".npmrc",
        ".pypirc",
        ".netrc",
        ".git-credentials",
        ".password-store",
        ".local/share/keyrings",
        ".local/share/kwalletd",
        ".config/systemd",
        ".config/autostart",
        ".config/hypr",
        ".config/fish",
        ".bashrc",
        ".bash_profile",
        ".zshrc",
        ".zprofile",
        ".profile",
        ".mozilla",
        ".config/chromium",
        ".config/google-chrome",
        ".config/BraveSoftware",
        ".config/vivaldi",
        ".config/microsoft-edge",
    };
    return paths;
}

static std::string trim(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n\"'");
    const size_t b = s.find_last_not_of(" \t\r\n\"'");
    if (a == std::string::npos) return "";
    return s.substr(a, b - a + 1);
}

static std::vector<std::string> parse_toml_array(const std::string& val) {
    std::vector<std::string> result;
    const size_t start = val.find('[');
    const size_t end   = val.rfind(']');
    if (start == std::string::npos || end == std::string::npos || end <= start) return result;
    std::string inner = val.substr(start + 1, end - start - 1);
    std::istringstream ss(inner);
    std::string token;
    while (std::getline(ss, token, ',')) {
        std::string t = trim(token);
        if (!t.empty()) result.push_back(t);
    }
    return result;
}

static bool is_forbidden_mount_path(const std::string& path, const std::string& home) {
    // Reject wholesale /run/user mounts (classic host D-Bus escape vector)
    if (path == "/run/user" || path == "/run/user/" ||
        path.rfind("/run/user/", 0) == 0) {
        return true;
    }
    if (path == "/etc/shadow" || path == "/etc/gshadow" ||
        path == "/etc/sudoers" || path == "/etc/sudoers.d" ||
        path == "/root" || path == "/boot") {
        return true;
    }
    if (!home.empty()) {
        for (const auto& rel : sensitive_home_subpaths()) {
            const std::string full = home + "/" + rel;
            if (path == full || path.rfind(full + "/", 0) == 0) {
                return true;
            }
        }
    }
    return false;
}

static std::optional<Policy> load_policy(const std::string& path,
                                         const std::string& project_dir,
                                         const std::string& app_private_dir,
                                         const std::string& build_dir) {
    std::ifstream f(path);
    if (!f) {
        std::cerr << "[sandboxd] Cannot open policy: " << path << "\n";
        return std::nullopt;
    }

    Policy p;
    std::string section, line;

    auto expand = [&](std::string s) {
        auto rep = [](std::string& str, const std::string& from, const std::string& to) {
            size_t pos = 0;
            while ((pos = str.find(from, pos)) != std::string::npos) {
                str.replace(pos, from.size(), to);
                pos += to.size();
            }
        };
        rep(s, "{PROJECT_DIR}",     project_dir.empty()     ? "/tmp/sandbox-project" : project_dir);
        rep(s, "{APP_PRIVATE_DIR}", app_private_dir.empty() ? "/tmp/sandbox-app"     : app_private_dir);
        rep(s, "{BUILD_DIR}",       build_dir.empty()       ? "/tmp/sandbox-build"   : build_dir);
        return s;
    };

    while (std::getline(f, line)) {
        const auto cm = line.find('#');
        if (cm != std::string::npos) line = line.substr(0, cm);
        line = trim(line);
        if (line.empty()) continue;

        if (line.front() == '[') {
            const auto close = line.find(']');
            if (close != std::string::npos) {
                section = trim(line.substr(1, close - 1));
            }
            continue;
        }

        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(line.substr(0, eq));
        std::string val = trim(line.substr(eq + 1));

        if (val.find('[') != std::string::npos && val.find(']') == std::string::npos) {
            std::string continuation;
            while (std::getline(f, continuation)) {
                const auto c_pos = continuation.find('#');
                if (c_pos != std::string::npos) continuation = continuation.substr(0, c_pos);
                val += " " + trim(continuation);
                if (continuation.find(']') != std::string::npos) break;
            }
        }

        if (section == "identity") {
            if      (key == "name")        p.name        = trim(val);
            else if (key == "description") p.description = trim(val);
        } else if (section == "filesystem") {
            if      (key == "rw_paths") { auto v = parse_toml_array(val); for (auto& x : v) p.rw_paths.push_back(expand(x)); }
            else if (key == "ro_paths") { auto v = parse_toml_array(val); for (auto& x : v) p.ro_paths.push_back(expand(x)); }
        } else if (section == "network") {
            if      (key == "enabled")            p.network_enabled    = (val == "true");
            else if (key == "allow_unix_sockets") p.allow_unix_sockets = (val == "true");
        } else if (section == "desktop") {
            if      (key == "wayland")  p.desktop_wayland  = (val == "true");
            else if (key == "pipewire") p.desktop_pipewire = (val == "true");
            else if (key == "pulse")    p.desktop_pulse    = (val == "true");
        } else if (section == "devices") {
            if (key == "allowed") p.devices = parse_toml_array(val);
        } else if (section == "syscalls") {
            if (key == "risk_tier") p.risk_tier = trim(val);
        } else if (section == "capabilities") {
            if (key == "allowed") p.allowed_caps = parse_toml_array(val);
        } else if (section == "security") {
            if (key == "fail_closed") p.fail_closed = (val == "true");
        } else if (section == "limits") {
            try {
                if      (key == "max_procs")   p.max_procs   = std::stoull(val);
                else if (key == "max_file_mb") p.max_file_mb = std::stoull(val);
                else if (key == "tmpfs_mb")    p.tmpfs_mb    = std::stoull(val);
            } catch (...) {}
        }
    }

    return p;
}

// ─── Environment Scrubbing ────────────────────────────────────────────────────

static void scrub_environment(const Policy& policy) {
    // Drop credential & escape-enabling env vars before execvp
    static const std::vector<std::string> exact_drop = {
        "DBUS_SESSION_BUS_ADDRESS",
        "SSH_AUTH_SOCK",
        "SSH_AGENT_PID",
        "GPG_AGENT_INFO",
        "GITHUB_TOKEN",
        "GH_TOKEN",
        "GITLAB_TOKEN",
        "NPM_TOKEN",
        "PYPI_TOKEN",
        "FIREBASE_TOKEN",
        "GOOGLE_APPLICATION_CREDENTIALS",
        "OPENAI_API_KEY",
        "ANTHROPIC_API_KEY",
        "GEMINI_API_KEY",
        "LD_PRELOAD",
        "LD_LIBRARY_PATH",
        "LD_AUDIT",
    };
    for (const auto& k : exact_drop) {
        unsetenv(k.c_str());
    }

    // Also strip any AWS_* or *_SECRET* / *_API_KEY* vars
    std::vector<std::string> to_unset;
    if (::environ) {
        for (char** e = ::environ; *e; ++e) {
            std::string entry(*e);
            const auto eq = entry.find('=');
            if (eq == std::string::npos) continue;
            std::string name = entry.substr(0, eq);
            if (name.rfind("AWS_", 0) == 0 ||
                name.find("_SECRET") != std::string::npos ||
                name.find("_API_KEY") != std::string::npos ||
                name.find("_TOKEN") != std::string::npos) {
                to_unset.push_back(name);
            }
        }
    }
    for (const auto& k : to_unset) {
        unsetenv(k.c_str());
    }

    if (!policy.desktop_wayland) {
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("DISPLAY");
    }
}

// ─── Resource Limits ──────────────────────────────────────────────────────────

static void apply_rlimits(const Policy& policy) {
    // Disable core dumps to avoid leaking memory / secrets
    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
    struct rlimit core_rl{0, 0};
    setrlimit(RLIMIT_CORE, &core_rl);

    if (policy.max_procs > 0) {
        struct rlimit nproc_rl{policy.max_procs, policy.max_procs};
        setrlimit(RLIMIT_NPROC, &nproc_rl);
    }
    if (policy.max_file_mb > 0) {
        const rlim_t bytes = static_cast<rlim_t>(policy.max_file_mb) * 1024ULL * 1024ULL;
        struct rlimit fsize_rl{bytes, bytes};
        setrlimit(RLIMIT_FSIZE, &fsize_rl);
    }
}

// ─── Landlock LSM Defense-in-Depth ────────────────────────────────────────────

static int apply_landlock(const Policy& policy,
                          const std::string& runtime_dir,
                          const std::string& isolated_home) {
#if TITAN_HAS_LANDLOCK_HEADERS
    const long abi = syscall(SYS_landlock_create_ruleset, nullptr, 0, LANDLOCK_CREATE_RULESET_VERSION);
    if (abi < 1) {
        return 0; // Kernel doesn't enable Landlock; namespaces + seccomp still enforce isolation
    }

    uint64_t ro_access =
        LANDLOCK_ACCESS_FS_EXECUTE |
        LANDLOCK_ACCESS_FS_READ_FILE |
        LANDLOCK_ACCESS_FS_READ_DIR;

    uint64_t rw_access = ro_access |
        LANDLOCK_ACCESS_FS_WRITE_FILE |
        LANDLOCK_ACCESS_FS_REMOVE_DIR |
        LANDLOCK_ACCESS_FS_REMOVE_FILE |
        LANDLOCK_ACCESS_FS_MAKE_CHAR |
        LANDLOCK_ACCESS_FS_MAKE_DIR |
        LANDLOCK_ACCESS_FS_MAKE_REG |
        LANDLOCK_ACCESS_FS_MAKE_SOCK |
        LANDLOCK_ACCESS_FS_MAKE_FIFO |
        LANDLOCK_ACCESS_FS_MAKE_SYM;

#ifdef LANDLOCK_ACCESS_FS_REFER
    if (abi >= 2) rw_access |= LANDLOCK_ACCESS_FS_REFER;
#endif
#ifdef LANDLOCK_ACCESS_FS_TRUNCATE
    if (abi >= 3) rw_access |= LANDLOCK_ACCESS_FS_TRUNCATE;
#endif

    struct landlock_ruleset_attr attr{};
    attr.handled_access_fs = rw_access;

    const int ruleset_fd = static_cast<int>(syscall(SYS_landlock_create_ruleset, &attr, sizeof(attr), 0));
    if (ruleset_fd < 0) {
        return 0;
    }

    auto allow_path = [&](const std::string& p, uint64_t access) {
        const int fd = open(p.c_str(), O_PATH | O_CLOEXEC);
        if (fd < 0) return;
        struct stat st{};
        uint64_t effective = access;
        if (fstat(fd, &st) == 0 && !S_ISDIR(st.st_mode)) {
            // Directory-only Landlock flags are invalid on regular files/sockets
            effective &= (LANDLOCK_ACCESS_FS_EXECUTE |
                          LANDLOCK_ACCESS_FS_WRITE_FILE |
                          LANDLOCK_ACCESS_FS_READ_FILE
#ifdef LANDLOCK_ACCESS_FS_TRUNCATE
                          | (abi >= 3 ? LANDLOCK_ACCESS_FS_TRUNCATE : 0ULL)
#endif
            );
        }
        struct landlock_path_beneath_attr rule{};
        rule.allowed_access = effective;
        rule.parent_fd = fd;
        syscall(SYS_landlock_add_rule, ruleset_fd, LANDLOCK_RULE_PATH_BENEATH, &rule, 0);
        close(fd);
    };

    // Always allow read-only /proc, /dev, /sys (when present), and rw /tmp + /dev/shm inside the pivoted root
    allow_path("/proc",    ro_access | LANDLOCK_ACCESS_FS_WRITE_FILE);
    allow_path("/dev",     ro_access | LANDLOCK_ACCESS_FS_WRITE_FILE);
    allow_path("/dev/shm", rw_access);
    allow_path("/dev/pts", ro_access | LANDLOCK_ACCESS_FS_WRITE_FILE);
    allow_path("/sys",     ro_access);
    allow_path("/tmp",     rw_access);

    for (const auto& p : policy.ro_paths) {
        allow_path(p, ro_access);
    }
    for (const auto& p : policy.rw_paths) {
        allow_path(p, rw_access);
    }
    if (!isolated_home.empty()) {
        allow_path(isolated_home, rw_access);
    }
    if (!runtime_dir.empty() && (policy.desktop_wayland || policy.desktop_pipewire || policy.desktop_pulse)) {
        allow_path(runtime_dir, ro_access | LANDLOCK_ACCESS_FS_WRITE_FILE);
    }

    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) {
        close(ruleset_fd);
        return -1;
    }
    const int rc = static_cast<int>(syscall(SYS_landlock_restrict_self, ruleset_fd, 0));
    close(ruleset_fd);
    return rc;
#else
    (void)policy;
    (void)runtime_dir;
    return 0;
#endif
}

// ─── Hardened Seccomp-BPF Filter ──────────────────────────────────────────────
// Default-deny (EPERM). Explicitly blocks classic container/sandbox escapes:
//   - NEVER allows mount/umount2/pivot_root/chroot/unshare/setns/bpf/kexec/modules/io_uring/userfaultfd
//   - NEVER allows ptrace in strict / aur-build / medium / low (only in explicit "dev-debug")
//   - Blocks TIOCSTI (0x5412) and TIOCLINUX (0x541C) terminal keystroke injection ioctls!

static int apply_seccomp(const Policy& policy) {
    const std::string& tier = policy.risk_tier;
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ERRNO(EPERM));
    if (!ctx) return -1;

    // Common safe syscalls for all tiers
    const std::vector<int> common = {
        SCMP_SYS(read), SCMP_SYS(write), SCMP_SYS(open), SCMP_SYS(openat), SCMP_SYS(openat2),
        SCMP_SYS(close), SCMP_SYS(close_range),
        SCMP_SYS(stat), SCMP_SYS(fstat), SCMP_SYS(lstat), SCMP_SYS(newfstatat), SCMP_SYS(statx),
        SCMP_SYS(statfs), SCMP_SYS(fstatfs),
        SCMP_SYS(mmap), SCMP_SYS(mprotect), SCMP_SYS(munmap), SCMP_SYS(brk),
        SCMP_SYS(rt_sigaction), SCMP_SYS(rt_sigprocmask), SCMP_SYS(rt_sigreturn),
        SCMP_SYS(rt_sigpending), SCMP_SYS(rt_sigtimedwait), SCMP_SYS(sigaltstack),
        SCMP_SYS(pread64), SCMP_SYS(pwrite64),
        SCMP_SYS(readv), SCMP_SYS(writev), SCMP_SYS(preadv), SCMP_SYS(pwritev),
        SCMP_SYS(pipe), SCMP_SYS(pipe2),
        SCMP_SYS(select), SCMP_SYS(pselect6), SCMP_SYS(poll), SCMP_SYS(ppoll),
        SCMP_SYS(epoll_create1), SCMP_SYS(epoll_ctl), SCMP_SYS(epoll_wait), SCMP_SYS(epoll_pwait),
        SCMP_SYS(dup), SCMP_SYS(dup2), SCMP_SYS(dup3),
        SCMP_SYS(fcntl), SCMP_SYS(lseek), SCMP_SYS(flock),
        SCMP_SYS(exit), SCMP_SYS(exit_group),
        SCMP_SYS(getpid), SCMP_SYS(getppid), SCMP_SYS(gettid),
        SCMP_SYS(getuid), SCMP_SYS(getgid), SCMP_SYS(geteuid), SCMP_SYS(getegid),
        SCMP_SYS(getresuid), SCMP_SYS(getresgid), SCMP_SYS(getgroups),
        SCMP_SYS(access), SCMP_SYS(faccessat), SCMP_SYS(faccessat2),
        SCMP_SYS(readlink), SCMP_SYS(readlinkat),
        SCMP_SYS(getcwd), SCMP_SYS(chdir), SCMP_SYS(fchdir),
        SCMP_SYS(mkdir), SCMP_SYS(mkdirat), SCMP_SYS(rmdir),
        SCMP_SYS(unlink), SCMP_SYS(unlinkat),
        SCMP_SYS(rename), SCMP_SYS(renameat), SCMP_SYS(renameat2),
        SCMP_SYS(symlink), SCMP_SYS(symlinkat), SCMP_SYS(link), SCMP_SYS(linkat),
        SCMP_SYS(chmod), SCMP_SYS(fchmod), SCMP_SYS(fchmodat),
        SCMP_SYS(chown), SCMP_SYS(fchown), SCMP_SYS(lchown), SCMP_SYS(fchownat),
        SCMP_SYS(utimensat), SCMP_SYS(futimesat),
        SCMP_SYS(getdents), SCMP_SYS(getdents64),
        SCMP_SYS(clock_gettime), SCMP_SYS(clock_getres), SCMP_SYS(clock_nanosleep),
        SCMP_SYS(nanosleep), SCMP_SYS(gettimeofday), SCMP_SYS(times),
        SCMP_SYS(futex), SCMP_SYS(set_robust_list), SCMP_SYS(get_robust_list),
        SCMP_SYS(rseq), SCMP_SYS(set_tid_address),
        SCMP_SYS(sched_yield), SCMP_SYS(sched_getaffinity), SCMP_SYS(sched_setaffinity),
        SCMP_SYS(sched_getparam), SCMP_SYS(sched_setparam),
        SCMP_SYS(sched_getscheduler), SCMP_SYS(sched_setscheduler),
        SCMP_SYS(sched_get_priority_max), SCMP_SYS(sched_get_priority_min),
        SCMP_SYS(getpriority), SCMP_SYS(setpriority), SCMP_SYS(getcpu),
        SCMP_SYS(clone), SCMP_SYS(clone3), SCMP_SYS(fork), SCMP_SYS(vfork),
        SCMP_SYS(execve), SCMP_SYS(execveat),
        SCMP_SYS(wait4), SCMP_SYS(waitid), SCMP_SYS(kill), SCMP_SYS(tgkill), SCMP_SYS(tkill),
        SCMP_SYS(pidfd_open), SCMP_SYS(pidfd_send_signal),
        SCMP_SYS(setpgid), SCMP_SYS(getpgid), SCMP_SYS(getpgrp), SCMP_SYS(setsid), SCMP_SYS(getsid),
        SCMP_SYS(madvise), SCMP_SYS(mincore),
        SCMP_SYS(prctl), SCMP_SYS(arch_prctl),
        SCMP_SYS(getrlimit), SCMP_SYS(setrlimit), SCMP_SYS(prlimit64), SCMP_SYS(getrusage),
        SCMP_SYS(uname), SCMP_SYS(sysinfo),
        SCMP_SYS(memfd_create), SCMP_SYS(msync), SCMP_SYS(mremap),
        SCMP_SYS(getrandom),
        SCMP_SYS(timerfd_create), SCMP_SYS(timerfd_settime), SCMP_SYS(timerfd_gettime),
        SCMP_SYS(eventfd), SCMP_SYS(eventfd2),
        SCMP_SYS(signalfd), SCMP_SYS(signalfd4),
        SCMP_SYS(inotify_init), SCMP_SYS(inotify_init1), SCMP_SYS(inotify_add_watch), SCMP_SYS(inotify_rm_watch),
        SCMP_SYS(epoll_create),
        SCMP_SYS(getxattr), SCMP_SYS(lgetxattr), SCMP_SYS(fgetxattr),
        SCMP_SYS(listxattr), SCMP_SYS(llistxattr), SCMP_SYS(flistxattr),
        SCMP_SYS(umask), SCMP_SYS(truncate), SCMP_SYS(ftruncate), SCMP_SYS(fallocate),
        SCMP_SYS(fadvise64), SCMP_SYS(readahead), SCMP_SYS(utime), SCMP_SYS(utimes),
        SCMP_SYS(sendfile), SCMP_SYS(copy_file_range), SCMP_SYS(splice),
        SCMP_SYS(fsync), SCMP_SYS(fdatasync),
        SCMP_SYS(capget),
    };
    for (int sc : common) seccomp_rule_add(ctx, SCMP_ACT_ALLOW, sc, 0);

    // Allow ioctl ONLY when request != TIOCSTI (0x5412) and != TIOCLINUX (0x541C)
    // to completely block terminal keystroke injection escapes.
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(ioctl), 2,
                     SCMP_A1(SCMP_CMP_NE, static_cast<scmp_datum_t>(TIOCSTI)),
                     SCMP_A1(SCMP_CMP_NE, static_cast<scmp_datum_t>(TIOCLINUX)));

    // Socket policy:
    //  - If network_enabled: allow AF_UNIX, AF_INET, AF_INET6, AF_NETLINK
    //  - If offline (!network_enabled) and allow_unix_sockets: allow AF_UNIX ONLY (Wayland/PipeWire/local IPC)
    if (policy.network_enabled) {
        const std::vector<int> net_sc = {
            SCMP_SYS(socket), SCMP_SYS(socketpair), SCMP_SYS(connect),
            SCMP_SYS(accept), SCMP_SYS(accept4), SCMP_SYS(bind), SCMP_SYS(listen),
            SCMP_SYS(getsockname), SCMP_SYS(getpeername),
            SCMP_SYS(setsockopt), SCMP_SYS(getsockopt),
            SCMP_SYS(sendto), SCMP_SYS(sendmsg), SCMP_SYS(sendmmsg),
            SCMP_SYS(recvfrom), SCMP_SYS(recvmsg), SCMP_SYS(recvmmsg),
            SCMP_SYS(shutdown),
        };
        for (int sc : net_sc) seccomp_rule_add(ctx, SCMP_ACT_ALLOW, sc, 0);
    } else if (policy.allow_unix_sockets) {
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(socket), 1,
                         SCMP_A0(SCMP_CMP_EQ, static_cast<scmp_datum_t>(AF_UNIX)));
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(socketpair), 1,
                         SCMP_A0(SCMP_CMP_EQ, static_cast<scmp_datum_t>(AF_UNIX)));
        const std::vector<int> local_sock = {
            SCMP_SYS(connect), SCMP_SYS(accept), SCMP_SYS(accept4),
            SCMP_SYS(bind), SCMP_SYS(listen),
            SCMP_SYS(getsockname), SCMP_SYS(getpeername),
            SCMP_SYS(setsockopt), SCMP_SYS(getsockopt),
            SCMP_SYS(sendto), SCMP_SYS(sendmsg), SCMP_SYS(recvfrom), SCMP_SYS(recvmsg),
            SCMP_SYS(shutdown),
        };
        for (int sc : local_sock) seccomp_rule_add(ctx, SCMP_ACT_ALLOW, sc, 0);
    }

    // GUI apps (medium) get SysV shared memory (needed by XWayland/Chromium/Qt/GTK)
    if (tier == "medium" || tier == "low" || tier == "dev-debug") {
        const std::vector<int> gui_sc = {
            SCMP_SYS(shmat), SCMP_SYS(shmget), SCMP_SYS(shmctl), SCMP_SYS(shmdt),
            SCMP_SYS(semop), SCMP_SYS(semget), SCMP_SYS(semctl),
            SCMP_SYS(mq_open), SCMP_SYS(mq_unlink),
            SCMP_SYS(mlock), SCMP_SYS(munlock),
        };
        for (int sc : gui_sc) seccomp_rule_add(ctx, SCMP_ACT_ALLOW, sc, 0);
    }

    // Browsers (medium) may install their own nested seccomp filter
    if (tier == "medium") {
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(seccomp), 0);
    }

    // ptrace is ONLY allowed in explicit dev-debug tier (never in medium/browser/aur-build/strict)
    if (tier == "dev-debug") {
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(ptrace), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(personality), 0);
    }

    const int rc = seccomp_load(ctx);
    seccomp_release(ctx);
    return rc;
}

// ─── Capability Drop ──────────────────────────────────────────────────────────

static int drop_capabilities(const std::vector<std::string>& keep) {
    cap_t caps = cap_get_proc();
    if (!caps) return -1;

    cap_clear(caps);
    for (const auto& name : keep) {
        cap_value_t cap;
        if (cap_from_name(name.c_str(), &cap) == 0) {
            cap_set_flag(caps, CAP_PERMITTED,   1, &cap, CAP_SET);
            cap_set_flag(caps, CAP_EFFECTIVE,   1, &cap, CAP_SET);
            cap_set_flag(caps, CAP_INHERITABLE, 1, &cap, CAP_SET);
        } else {
            std::cerr << "[sandboxd] Unknown capability ignored: " << name << "\n";
        }
    }

    const int rc = cap_set_proc(caps);
    cap_free(caps);
    if (rc != 0) {
        std::cerr << "[sandboxd] cap_set_proc failed: " << strerror(errno) << "\n";
        return -1;
    }

    return prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);
}

// ─── Filesystem Setup ─────────────────────────────────────────────────────────
// Builds a strictly private mount namespace (MS_PRIVATE), masks all sensitive
// home subpaths, surgically binds Wayland/PipeWire sockets (never host D-Bus),
// and pivots root into an ephemeral tmpfs.

static int setup_filesystem(const Policy& policy,
                            const std::string& new_root,
                            const std::string& home_dir,
                            const std::string& runtime_dir,
                            const std::string& app_private_dir,
                            std::string& out_isolated_home) {
    // CRITICAL: Stop mount events from propagating back to the host mount namespace!
    if (mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr) < 0) {
        std::cerr << "[sandboxd] MS_PRIVATE failed: " << strerror(errno) << "\n";
        return -1;
    }

    if (mkdir(new_root.c_str(), 0755) < 0 && errno != EEXIST) {
        std::cerr << "[sandboxd] mkdir new_root failed: " << strerror(errno) << "\n";
        return -1;
    }

    const std::string tmpfs_opts = "size=" + std::to_string(std::max<uint64_t>(64, policy.tmpfs_mb)) + "m,mode=0755";
    if (mount("tmpfs", new_root.c_str(), "tmpfs", 0, tmpfs_opts.c_str()) < 0) {
        std::cerr << "[sandboxd] mount tmpfs failed: " << strerror(errno) << "\n";
        return -1;
    }

    // Minimal /dev
    const std::string dev = new_root + "/dev";
    mkdir(dev.c_str(), 0755);

    auto bind_file = [&](const std::string& src, const std::string& dst, bool readonly) -> bool {
        if (!fs::exists(src)) return false;
        fs::create_directories(fs::path(dst).parent_path());
        const int fd = open(dst.c_str(), O_WRONLY | O_CREAT, 0666);
        if (fd >= 0) close(fd);
        if (mount(src.c_str(), dst.c_str(), nullptr, MS_BIND, nullptr) < 0) return false;
        if (readonly) {
            mount(nullptr, dst.c_str(), nullptr, MS_BIND | MS_REMOUNT | MS_RDONLY, nullptr);
        }
        return true;
    };

    bind_file("/dev/null",    new_root + "/dev/null",    false);
    bind_file("/dev/zero",    new_root + "/dev/zero",    false);
    bind_file("/dev/urandom", new_root + "/dev/urandom", false);
    bind_file("/dev/random",  new_root + "/dev/random",  false);
    bind_file("/dev/tty",     new_root + "/dev/tty",     false);

    // Standard descriptor symlinks (required for shell redirection & process substitution)
    symlink("/proc/self/fd",   (new_root + "/dev/fd").c_str());
    symlink("/proc/self/fd/0", (new_root + "/dev/stdin").c_str());
    symlink("/proc/self/fd/1", (new_root + "/dev/stdout").c_str());
    symlink("/proc/self/fd/2", (new_root + "/dev/stderr").c_str());

    // Private /dev/pts + /dev/ptmx for terminal / PTY apps
    const std::string pts_dst = new_root + "/dev/pts";
    mkdir(pts_dst.c_str(), 0755);
    if (mount("devpts", pts_dst.c_str(), "devpts", MS_NOSUID | MS_NOEXEC, "newinstance,ptmxmode=0666,mode=0620") == 0) {
        symlink("pts/ptmx", (new_root + "/dev/ptmx").c_str());
    } else {
        bind_file("/dev/ptmx", new_root + "/dev/ptmx", false);
    }

    // /dev/shm (needed for Wayland wl_shm, PipeWire, Qt6, GTK, Chromium, build tools)
    const std::string shm_dst = new_root + "/dev/shm";
    mkdir(shm_dst.c_str(), 01777);
    mount("tmpfs", shm_dst.c_str(), "tmpfs", MS_NOSUID | MS_NODEV, "size=256m");

    // Policy-specified extra devices (e.g. /dev/dri/renderD128)
    for (const auto& d : policy.devices) {
        if (!fs::exists(d)) continue;
        const std::string dst = new_root + d;
        if (fs::is_directory(d)) {
            fs::create_directories(dst);
            mount(d.c_str(), dst.c_str(), nullptr, MS_BIND | MS_REC, nullptr);
        } else {
            bind_file(d, dst, false);
        }
    }

    // Preserve Arch usrmerge symlinks (/bin -> usr/bin, /sbin -> usr/bin, /lib -> usr/lib, /lib64 -> usr/lib)
    for (const char* link_name : {"/bin", "/sbin", "/lib", "/lib64"}) {
        std::error_code ec;
        if (fs::is_symlink(link_name, ec)) {
            const auto target = fs::read_symlink(link_name, ec);
            if (!ec) {
                symlink(target.c_str(), (new_root + link_name).c_str());
            }
        }
    }

    // Mount private ephemeral /tmp FIRST so any rw_paths under /tmp/... bind cleanly on top
    const std::string tmp_dst = new_root + "/tmp";
    mkdir(tmp_dst.c_str(), 01777);
    const std::string tmp_opts = "size=" + std::to_string(std::max<uint64_t>(128, policy.tmpfs_mb)) + "m,mode=1777";
    mount("tmpfs", tmp_dst.c_str(), "tmpfs", MS_NOSUID | MS_NODEV, tmp_opts.c_str());

    auto remount_ro = [](const std::string& dst, unsigned long base_flags) {
        struct statvfs st{};
        unsigned long preserve = 0;
        if (statvfs(dst.c_str(), &st) == 0) {
            if (st.f_flag & ST_NODEV)      preserve |= MS_NODEV;
            if (st.f_flag & ST_NOEXEC)     preserve |= MS_NOEXEC;
            if (st.f_flag & ST_NOSUID)     preserve |= MS_NOSUID;
            if (st.f_flag & ST_NOATIME)    preserve |= MS_NOATIME;
            if (st.f_flag & ST_NODIRATIME) preserve |= MS_NODIRATIME;
            if (st.f_flag & ST_RELATIME)   preserve |= MS_RELATIME;
        }
        mount(nullptr, dst.c_str(), nullptr,
              base_flags | preserve | MS_REMOUNT | MS_RDONLY | MS_NOSUID, nullptr);
    };

    auto bind_path = [&](const std::string& src, bool readonly) -> bool {
        if (is_forbidden_mount_path(src, home_dir)) {
            std::cerr << "[sandboxd] Blocked forbidden path from policy: " << src << "\n";
            return false;
        }
        if (src == "/tmp") return true; // /tmp is always private ephemeral tmpfs, never host /tmp
        std::error_code ec;
        if (fs::is_symlink(src, ec) && fs::is_symlink(new_root + src, ec)) {
            return true; // Already preserved as usrmerge symlink (e.g. /lib -> usr/lib)
        }
        if (!fs::exists(src, ec)) return false;

        const std::string dst = new_root + src;
        if (fs::is_directory(src, ec)) {
            fs::create_directories(dst, ec);
        } else {
            fs::create_directories(fs::path(dst).parent_path(), ec);
            const int fd = open(dst.c_str(), O_WRONLY | O_CREAT, 0644);
            if (fd >= 0) close(fd);
        }

        const unsigned long flags = MS_BIND | MS_REC;
        if (mount(src.c_str(), dst.c_str(), nullptr, flags, nullptr) < 0) {
            std::cerr << "[sandboxd] bind-mount failed: " << src << " : " << strerror(errno) << "\n";
            return false;
        }
        if (readonly) {
            remount_ro(dst, flags);
        }
        return true;
    };

    // 1. Read-only paths
    for (const auto& p : policy.ro_paths) {
        bind_path(p, true);
    }

    // 2. Read-write paths
    for (const auto& p : policy.rw_paths) {
        if (is_forbidden_mount_path(p, home_dir)) {
            std::cerr << "[sandboxd] Blocked forbidden rw_path: " << p << "\n";
            continue;
        }
        const std::string dst = new_root + p;
        fs::create_directories(dst);
        if (fs::exists(p)) {
            bind_path(p, false);
        }
    }

    // 2b. Provide a real, isolated writable $HOME backed by app_private_dir
    //     so GUI apps (Qt/GTK/Electron/browsers/AUR apps) never crash with ENOENT
    //     on $HOME/.config while host $HOME and all secrets stay 100% invisible.
    if (!app_private_dir.empty() && !home_dir.empty()) {
        std::error_code ec;
        const std::string dst_home = new_root + home_dir;
        if (!fs::exists(dst_home, ec) && fs::exists(app_private_dir, ec)) {
            fs::create_directories(app_private_dir + "/.config", ec);
            fs::create_directories(app_private_dir + "/.cache", ec);
            fs::create_directories(app_private_dir + "/.local/share", ec);
            fs::create_directories(dst_home, ec);
            if (mount(app_private_dir.c_str(), dst_home.c_str(), nullptr, MS_BIND | MS_REC, nullptr) == 0) {
                out_isolated_home = home_dir;
            }
        }
    }

    // 3. Mask sensitive subpaths inside new_root in case a parent directory (e.g. $HOME) was mounted
    if (!home_dir.empty() && out_isolated_home.empty()) {
        for (const auto& rel : sensitive_home_subpaths()) {
            const std::string masked = new_root + home_dir + "/" + rel;
            std::error_code ec;
            if (!fs::exists(masked, ec)) continue;
            if (fs::is_directory(masked, ec)) {
                mount("tmpfs", masked.c_str(), "tmpfs", MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOEXEC, "size=4k,mode=0500");
            } else {
                mount("/dev/null", masked.c_str(), nullptr, MS_BIND, nullptr);
                mount(nullptr, masked.c_str(), nullptr, MS_BIND | MS_REMOUNT | MS_RDONLY, nullptr);
            }
        }
    }

    // 3b. Read-only /sys for GPU/Mesa/Vulkan/EGL device discovery in desktop/GPU policies
    if (policy.desktop_wayland || !policy.devices.empty()) {
        bind_path("/sys", true);
    }

    // 4. Surgical Desktop Sockets ONLY (Wayland / PipeWire / Pulse — NEVER raw host D-Bus!)
    if (!runtime_dir.empty() && (policy.desktop_wayland || policy.desktop_pipewire || policy.desktop_pulse)) {
        const std::string dst_rt = new_root + runtime_dir;
        fs::create_directories(dst_rt);
        chmod(dst_rt.c_str(), 0700);

        if (policy.desktop_wayland) {
            const char* wl = getenv("WAYLAND_DISPLAY");
            const std::string wl_sock = wl ? wl : "wayland-0";
            bind_file(runtime_dir + "/" + wl_sock, dst_rt + "/" + wl_sock, false);
        }
        if (policy.desktop_pipewire) {
            bind_file(runtime_dir + "/pipewire-0", dst_rt + "/pipewire-0", false);
        }
        if (policy.desktop_pulse) {
            fs::create_directories(dst_rt + "/pulse");
            bind_file(runtime_dir + "/pulse/native", dst_rt + "/pulse/native", false);
        }
    }

    // 5. /proc (fresh PID namespace procfs)
    const std::string proc_dst = new_root + "/proc";
    mkdir(proc_dst.c_str(), 0555);
    mount("proc", proc_dst.c_str(), "proc", MS_NOSUID | MS_NODEV | MS_NOEXEC, nullptr);

    // 6. pivot_root into new_root and detach old host root
    const std::string put_old = new_root + "/.pivot_old";
    mkdir(put_old.c_str(), 0700);
    if (syscall(SYS_pivot_root, new_root.c_str(), put_old.c_str()) < 0) {
        std::cerr << "[sandboxd] pivot_root failed: " << strerror(errno) << "\n";
        return -1;
    }
    if (chdir("/") < 0) return -1;
    umount2("/.pivot_old", MNT_DETACH);
    rmdir("/.pivot_old");

    return 0;
}

// ─── Child Entry Point ────────────────────────────────────────────────────────

struct ChildArgs {
    const Policy*              policy;
    const std::vector<char*>*  argv;
    std::string                new_root;
    std::string                home_dir;
    std::string                runtime_dir;
    std::string                app_private_dir;
    std::string                work_dir;
    int                        sync_read_fd;
};

static int box_child(void* arg) {
    auto* ca = static_cast<ChildArgs*>(arg);
    const Policy& policy = *ca->policy;

    // Wait for parent to finish writing uid_map & gid_map (fixes CLONE_NEWUSER race!)
    char go = 0;
    const ssize_t n = read(ca->sync_read_fd, &go, 1);
    close(ca->sync_read_fd);
    if (n != 1 || go != 'G') {
        _exit(124);
    }

    // Isolate UTS hostname
    const char* box_host = "titan-sandbox";
    sethostname(box_host, std::strlen(box_host));

    // Set up private filesystem view + isolated $HOME + secret masking + surgical sockets + pivot_root
    std::string isolated_home;
    if (setup_filesystem(policy, ca->new_root, ca->home_dir, ca->runtime_dir,
                         ca->app_private_dir, isolated_home) < 0) {
        _exit(125);
    }

    // Move into intended working directory inside sandbox if it exists
    if (!ca->work_dir.empty() && fs::exists(ca->work_dir)) {
        if (chdir(ca->work_dir.c_str()) != 0) {
            (void)chdir("/");
        }
    } else if (!isolated_home.empty() && fs::exists(isolated_home)) {
        (void)chdir(isolated_home.c_str());
    }

    // Scrub sensitive env vars & apply RLIMITs
    scrub_environment(policy);
    apply_rlimits(policy);

    // Drop all capabilities + lock PR_SET_NO_NEW_PRIVS
    if (drop_capabilities(policy.allowed_caps) < 0) {
        std::cerr << "[sandboxd] capability drop failed\n";
        _exit(126);
    }

    // Apply Landlock LSM defense-in-depth
    if (apply_landlock(policy, ca->runtime_dir, isolated_home) < 0) {
        std::cerr << "[sandboxd] landlock_restrict_self failed: " << strerror(errno) << "\n";
        if (policy.fail_closed) _exit(126);
    }

    // Apply hardened seccomp-BPF filter LAST
    if (apply_seccomp(policy) < 0) {
        std::cerr << "[sandboxd] seccomp_load failed: " << strerror(errno) << "\n";
        _exit(127);
    }

    execvp((*ca->argv)[0], ca->argv->data());
    std::cerr << "[sandboxd] execvp failed for " << (*ca->argv)[0] << ": " << strerror(errno) << "\n";
    _exit(127);
}

} // namespace

// ─── Main ─────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    // Defense-in-depth: titan-sandboxd uses unprivileged user namespaces and never
    // needs setuid privilege. Drop any accidental effective privilege immediately.
    if (geteuid() != getuid()) {
        if (setgid(getgid()) != 0 || setuid(getuid()) != 0) {
            std::cerr << "[sandboxd] Refusing to run with elevated euid\n";
            return 1;
        }
    }

    if (argc < 3) {
        std::cerr << "Usage: titan-sandboxd <policy.toml> <command> [args...]\n"
                  << "       titan-sandboxd <policy.toml> --verify\n";
        return 1;
    }

    const std::string policy_path = argv[1];
    const std::string command     = argv[2];

    const char* proj_env  = getenv("TITAN_SANDBOX_PROJECT_DIR");
    const char* app_env   = getenv("TITAN_SANDBOX_APP_DIR");
    const char* build_env = getenv("TITAN_SANDBOX_BUILD_DIR");
    const char* home_env  = getenv("HOME");
    const char* rt_env    = getenv("XDG_RUNTIME_DIR");
    const char* cwd_env   = getenv("TITAN_SANDBOX_WORKDIR");

    const std::string project_dir     = proj_env  ? proj_env  : "";
    const std::string app_private_dir = app_env   ? app_env   : "";
    const std::string build_dir       = build_env ? build_env : "";
    const std::string home_dir        = home_env  ? home_env  : "";
    const std::string runtime_dir     = rt_env    ? rt_env    : "";
    const std::string work_dir        = cwd_env   ? cwd_env   : (!build_dir.empty() ? build_dir : project_dir);

    auto policy_opt = load_policy(policy_path, project_dir, app_private_dir, build_dir);
    if (!policy_opt) return 1;
    const Policy& policy = *policy_opt;

    if (command == "--verify") {
#if TITAN_HAS_LANDLOCK_HEADERS
        const long ll_abi = syscall(SYS_landlock_create_ruleset, nullptr, 0, LANDLOCK_CREATE_RULESET_VERSION);
#else
        const long ll_abi = -1;
#endif
        std::cout << "[sandboxd] Policy: " << policy.name << " — " << policy.description << "\n"
                  << "  risk_tier:    " << policy.risk_tier << "\n"
                  << "  fail_closed:  " << (policy.fail_closed ? "true" : "false") << "\n"
                  << "  network:      " << (policy.network_enabled ? "enabled" : "disabled (CLONE_NEWNET)") << "\n"
                  << "  desktop:      wayland=" << (policy.desktop_wayland ? "yes" : "no")
                  << " pipewire=" << (policy.desktop_pipewire ? "yes" : "no")
                  << " dbus=BLOCKED\n"
                  << "  rw_paths:     " << policy.rw_paths.size() << "\n"
                  << "  ro_paths:     " << policy.ro_paths.size() << "\n"
                  << "  limits:       max_procs=" << policy.max_procs
                  << " max_file_mb=" << policy.max_file_mb << "\n"
                  << "  secret_masks: " << sensitive_home_subpaths().size() << " host secret/persistence paths\n"
                  << "  landlock_abi: " << (ll_abi >= 1 ? ("v" + std::to_string(ll_abi)) : "unavailable") << "\n";
        return 0;
    }

    std::vector<char*> child_argv;
    for (int i = 2; i < argc; ++i) child_argv.push_back(argv[i]);
    child_argv.push_back(nullptr);

    // Synchronization pipe so child waits until uid_map/gid_map are written
    int sync_pipe[2] = {-1, -1};
    if (pipe2(sync_pipe, O_CLOEXEC) < 0) {
        std::cerr << "[sandboxd] pipe2 failed: " << strerror(errno) << "\n";
        return 1;
    }

    const std::string new_root = "/tmp/titan-box-" + std::to_string(getpid());

    ChildArgs ca;
    ca.policy          = &policy;
    ca.argv            = &child_argv;
    ca.new_root        = new_root;
    ca.home_dir        = home_dir;
    ca.runtime_dir     = runtime_dir;
    ca.app_private_dir = app_private_dir;
    ca.work_dir        = work_dir;
    ca.sync_read_fd    = sync_pipe[0];

    int clone_flags = SIGCHLD
        | CLONE_NEWNS
        | CLONE_NEWPID
        | CLONE_NEWUSER
        | CLONE_NEWIPC
        | CLONE_NEWUTS;

    if (!policy.network_enabled) {
        clone_flags |= CLONE_NEWNET;
    }

    static char child_stack[1024 * 1024 * 4];
    const pid_t child_pid = clone(box_child, child_stack + sizeof(child_stack), clone_flags, &ca);
    close(sync_pipe[0]);

    if (child_pid < 0) {
        std::cerr << "[sandboxd] clone() failed: " << strerror(errno) << "\n";
        close(sync_pipe[1]);
        return 1;
    }

    // Map real UID/GID cleanly inside user namespace before unblocking child
    bool map_ok = true;
    {
        const uid_t real_uid = getuid();
        const gid_t real_gid = getgid();
        const std::string base = "/proc/" + std::to_string(child_pid);

        std::ofstream deny(base + "/setgroups");
        if (deny) deny << "deny\n";
        deny.close();

        // Always preserve real non-root UID/GID inside user namespace so Wayland
        // XDG_RUNTIME_DIR ownership, PipeWire, Qt/GTK, Chromium, and makepkg all work cleanly.
        const uid_t inner_uid = real_uid;
        const gid_t inner_gid = real_gid;

        std::ofstream umap(base + "/uid_map");
        std::ofstream gmap(base + "/gid_map");
        if (!umap || !gmap) {
            map_ok = false;
        } else {
            umap << inner_uid << " " << real_uid << " 1\n";
            gmap << inner_gid << " " << real_gid << " 1\n";
            umap.close();
            gmap.close();
            if (!umap || !gmap) map_ok = false;
        }
    }

    const char signal_byte = map_ok ? 'G' : 'X';
    (void)write(sync_pipe[1], &signal_byte, 1);
    close(sync_pipe[1]);

    if (!map_ok) {
        std::cerr << "[sandboxd] Failed to write uid_map/gid_map\n";
        waitpid(child_pid, nullptr, 0);
        return 1;
    }

    // Optional PID reporting when TITAN_SANDBOX_EMIT_PID=1 (keeps CLI stdout clean by default!)
    const char* emit_pid = getenv("TITAN_SANDBOX_EMIT_PID");
    if (emit_pid && std::string(emit_pid) == "1") {
        std::cout << "SANDBOX_PID=" << child_pid << "\n";
        std::cout.flush();
    }

    int status = 0;
    waitpid(child_pid, &status, 0);

    std::error_code ec;
    fs::remove_all(new_root, ec);

    if (WIFEXITED(status))   return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}
