#include "titan_bar/bar_formatter.hpp"
#include "titan_bar/common.hpp"
#include "titan_bar/dbus_mpris.hpp"

#include <systemd/sd-bus.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <poll.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

using namespace titan::bar;

constexpr long long kRotationIntervalMs = 4500;
constexpr long long kSensorsIntervalMs = 3000;
constexpr long long kMediaTickIntervalMs = 2000;
constexpr long long kDatetimeTickIntervalMs = 15000;
constexpr long long kMprisSafetyRefreshMs = 10000;

bool emit_stdout_json(const BarState &s) {
    const std::string line = render_bar_json(s) + "\n";
    std::size_t off = 0;
    while (off < line.size()) {
        const ssize_t n = ::write(STDOUT_FILENO, line.data() + off, line.size() - off);
        if (n > 0) {
            off += static_cast<std::size_t>(n);
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else {
            return false;
        }
    }
    return true;
}

std::optional<int> read_cpu_temp() {
    std::vector<std::string> zones;
    if (DIR *d = ::opendir("/sys/class/thermal")) {
        while (struct dirent *ent = ::readdir(d)) {
            if (ent->d_name[0] != '.') {
                zones.emplace_back(ent->d_name);
            }
        }
        ::closedir(d);
    }
    std::sort(zones.begin(), zones.end());
    for (const auto &z : zones) {
        const std::string base = "/sys/class/thermal/" + z;
        auto ztype = read_file_trimmed(base + "/type", 128);
        auto tval = read_file_trimmed(base + "/temp", 64);
        if (!ztype || !tval) {
            continue;
        }
        for (char &c : *ztype) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        if (ztype->find("pkg") != std::string::npos ||
            ztype->find("cpu") != std::string::npos ||
            ztype->find("x86") != std::string::npos ||
            ztype->find("acpitz") != std::string::npos) {
            try {
                return static_cast<int>(std::llround(std::stod(*tval) / 1000.0));
            } catch (...) {
            }
        }
    }

    std::vector<std::string> hwmons;
    if (DIR *d = ::opendir("/sys/class/hwmon")) {
        while (struct dirent *ent = ::readdir(d)) {
            if (ent->d_name[0] != '.') {
                hwmons.emplace_back(ent->d_name);
            }
        }
        ::closedir(d);
    }
    std::sort(hwmons.begin(), hwmons.end());
    for (const auto &h : hwmons) {
        const std::string base = "/sys/class/hwmon/" + h;
        auto name = read_file_trimmed(base + "/name", 64);
        if (!name || (*name != "coretemp" && *name != "k10temp" && *name != "zenpower")) {
            continue;
        }
        for (int i = 1; i < 12; ++i) {
            auto tf = read_file_trimmed(base + "/temp" + std::to_string(i) + "_input", 64);
            if (!tf) {
                continue;
            }
            auto lf = read_file_trimmed(base + "/temp" + std::to_string(i) + "_label", 128);
            const std::string lbl = lf.value_or("");
            if (lbl.empty() || lbl.find("Package") != std::string::npos ||
                lbl.find("Tctl") != std::string::npos || i == 1) {
                try {
                    return static_cast<int>(std::llround(std::stod(*tf) / 1000.0));
                } catch (...) {
                }
            }
        }
    }
    return std::nullopt;
}

void read_battery(std::optional<int> &pct_out, std::string &status_out) {
    pct_out.reset();
    status_out = "Unknown";
    if (DIR *d = ::opendir("/sys/class/power_supply")) {
        while (struct dirent *ent = ::readdir(d)) {
            if (ent->d_name[0] == '.') {
                continue;
            }
            const std::string base = std::string("/sys/class/power_supply/") + ent->d_name;
            auto ptype = read_file_trimmed(base + "/type", 64);
            if (ptype && *ptype == "Battery") {
                if (auto cap = read_file_trimmed(base + "/capacity", 64)) {
                    try {
                        pct_out = std::stoi(*cap);
                    } catch (...) {
                    }
                }
                if (auto st = read_file_trimmed(base + "/status", 64)) {
                    if (!st->empty()) {
                        status_out = *st;
                    }
                }
                break;
            }
        }
        ::closedir(d);
    }
}

bool has_nvidia_driver() {
    if (::access("/proc/driver/nvidia/version", F_OK) == 0) {
        return true;
    }
    if (DIR *d = ::opendir("/sys/class/drm")) {
        while (struct dirent *ent = ::readdir(d)) {
            if (std::strncmp(ent->d_name, "card", 4) != 0 || std::strchr(ent->d_name, '-')) {
                continue;
            }
            const std::string vp = std::string("/sys/class/drm/") + ent->d_name + "/device/vendor";
            if (auto v = read_file_trimmed(vp, 32)) {
                if (*v == "0x10de") {
                    ::closedir(d);
                    return true;
                }
            }
        }
        ::closedir(d);
    }
    return false;
}

void read_gpu(bool nvidia_present, std::optional<int> &temp_out, std::string &model_out) {
    temp_out.reset();
    model_out.clear();

    if (nvidia_present && command_exists("nvidia-smi")) {
        const auto res = exec_capture(
            {"nvidia-smi", "--query-gpu=temperature.gpu,name", "--format=csv,noheader,nounits"},
            1500);
        if (res.exit_code == 0 && !res.stdout_text.empty()) {
            const auto comma = res.stdout_text.find(',');
            try {
                temp_out = std::stoi(
                    comma == std::string::npos ? res.stdout_text : res.stdout_text.substr(0, comma));
                if (comma != std::string::npos) {
                    std::string gm = res.stdout_text.substr(comma + 1);
                    const auto nl = gm.find('\n');
                    if (nl != std::string::npos) gm.erase(nl);
                    const auto first = gm.find_first_not_of(" \t\r\n");
                    gm = (first == std::string::npos) ? "" : gm.substr(first);
                    if (gm.size() > 16) gm.resize(16);
                    model_out = gm;
                } else {
                    model_out = "NVIDIA GPU";
                }
                return;
            } catch (...) {
                temp_out.reset();
            }
        }
    }

    if (DIR *d = ::opendir("/sys/class/hwmon")) {
        while (struct dirent *ent = ::readdir(d)) {
            if (ent->d_name[0] == '.') {
                continue;
            }
            const std::string base = std::string("/sys/class/hwmon/") + ent->d_name;
            auto name = read_file_trimmed(base + "/name", 64);
            if (name && (*name == "amdgpu" || *name == "radeon")) {
                if (auto tf = read_file_trimmed(base + "/temp1_input", 64)) {
                    try {
                        temp_out = static_cast<int>(std::llround(std::stod(*tf) / 1000.0));
                        model_out = "AMD GPU";
                        break;
                    } catch (...) {
                    }
                }
            }
        }
        ::closedir(d);
    }
}

bool refresh_active_window(BarState &state) {
    const auto aw = query_hyprland_active_window();
    if (!aw.valid) {
        return false;
    }
    const std::string win_name = !aw.title.empty() ? aw.title : (!aw.wm_class.empty() ? aw.wm_class : "Desktop");
    const bool changed = (state.active_window != win_name || state.active_app != aw.wm_class);
    state.active_window = win_name;
    state.active_app = aw.wm_class;
    return changed;
}

bool refresh_mpris(sd_bus *user_bus, BarState &state, WaybarAuroraController &aurora, long long now_ms) {
    const MprisInfo info = query_mpris_state(user_bus);
    const bool playing = (info.status == "Playing" && !info.title.empty());
    bool changed = false;

    if (!info.title.empty()) {
        changed = (state.title != info.title || state.artist != info.artist ||
                   state.album != info.album || state.play_status != info.status ||
                   state.player_name != info.player_name || state.length_us != info.length_us);
        state.title = info.title;
        state.artist = info.artist;
        state.album = info.album;
        state.play_status = info.status;
        state.position_us = info.position_us;
        state.length_us = info.length_us;
        state.player_name = info.player_name;
    } else {
        changed = (!state.title.empty() || state.play_status != "Stopped" || !state.player_name.empty());
        state.title.clear();
        state.artist.clear();
        state.album.clear();
        state.play_status = "Stopped";
        state.position_us = 0;
        state.length_us = 0;
        state.player_name.clear();
    }

    aurora.update(playing, now_ms);
    return changed;
}

} // namespace

int main() {
    ::signal(SIGPIPE, SIG_IGN);

    // Block signals handled via signalfd so delivery is deterministic inside poll().
    sigset_t sigmask{};
    sigemptyset(&sigmask);
    sigaddset(&sigmask, SIGUSR1);
    sigaddset(&sigmask, SIGUSR2);
    sigaddset(&sigmask, SIGRTMIN);
    sigaddset(&sigmask, SIGTERM);
    sigaddset(&sigmask, SIGINT);
    ::sigprocmask(SIG_BLOCK, &sigmask, nullptr);

    UniqueFd sfd(::signalfd(-1, &sigmask, SFD_NONBLOCK | SFD_CLOEXEC));

    const std::string pid_path = runtime_dir() + "/titan-bar-daemon.pid";
    atomic_write_text(pid_path, std::to_string(::getpid()));

    BarState state;
    WaybarAuroraController aurora;
    aurora.apply(false, true);

    const bool nvidia_present = has_nvidia_driver();

    bool user_bus_dirty = false;
    bool sys_bus_dirty = false;
    SdBusHandle user_bus;
    SdBusHandle sys_bus;
    init_user_mpris_bus(user_bus, &user_bus_dirty);
    init_system_power_bus(sys_bus, &sys_bus_dirty);

    long long now = monotonic_ms();
    refresh_active_window(state);
    refresh_mpris(user_bus.bus, state, aurora, now);
    if (auto prof = query_power_profile(sys_bus.bus)) {
        state.power_profile = *prof;
    }
    state.cpu_temp = read_cpu_temp();
    read_battery(state.battery_pct, state.battery_status);
    read_gpu(nvidia_present, state.gpu_temp, state.gpu_model);

    if (!emit_stdout_json(state)) {
        ::unlink(pid_path.c_str());
        return 0;
    }

    UniqueFd hypr_sock2;
    std::string hypr_buf;
    long long next_hypr_reconnect_ms = 0;
    auto ensure_hypr = [&]() {
        if (hypr_sock2 || now < next_hypr_reconnect_ms) {
            return;
        }
        const std::string p = find_hyprland_socket(".socket2.sock");
        if (!p.empty()) {
            hypr_sock2.reset(connect_unix_socket(p, true));
        }
        if (!hypr_sock2) {
            next_hypr_reconnect_ms = now + 2000;
        }
    };

    long long next_rotate_ms = now + kRotationIntervalMs;
    long long next_sensors_ms = now + kSensorsIntervalMs;
    long long next_media_tick_ms = now + kMediaTickIntervalMs;
    long long next_datetime_ms = now + kDatetimeTickIntervalMs;
    long long next_mpris_sync_ms = now + kMprisSafetyRefreshMs;
    int last_minute = -1;

    bool running = true;
    while (running) {
        now = monotonic_ms();
        ensure_hypr();

        long long next_wake = std::min({next_rotate_ms, next_sensors_ms, next_datetime_ms, next_mpris_sync_ms});
        if (state.play_status == "Playing") {
            next_wake = std::min(next_wake, next_media_tick_ms);
        }
        if (!hypr_sock2) {
            next_wake = std::min(next_wake, next_hypr_reconnect_ms);
        }
        const int timeout_ms = static_cast<int>(std::clamp(next_wake - now, 10LL, 15000LL));

        std::vector<pollfd> fds;
        int idx_sig = -1, idx_hypr = -1, idx_ubus = -1, idx_sbus = -1;
        if (sfd) {
            idx_sig = static_cast<int>(fds.size());
            fds.push_back({sfd.fd, POLLIN, 0});
        }
        if (hypr_sock2) {
            idx_hypr = static_cast<int>(fds.size());
            fds.push_back({hypr_sock2.fd, POLLIN, 0});
        }
        if (user_bus) {
            const int fd = sd_bus_get_fd(user_bus.bus);
            if (fd >= 0) {
                idx_ubus = static_cast<int>(fds.size());
                fds.push_back({fd, static_cast<short>(sd_bus_get_events(user_bus.bus)), 0});
            }
        }
        if (sys_bus) {
            const int fd = sd_bus_get_fd(sys_bus.bus);
            if (fd >= 0) {
                idx_sbus = static_cast<int>(fds.size());
                fds.push_back({fd, static_cast<short>(sd_bus_get_events(sys_bus.bus)), 0});
            }
        }

        const int pr = ::poll(fds.data(), fds.size(), timeout_ms);
        if (pr < 0 && errno == EINTR) {
            continue;
        }

        now = monotonic_ms();
        bool need_emit = false;

        // 1. Signals (navigation & clean exit)
        if (idx_sig >= 0 && (fds[idx_sig].revents & POLLIN)) {
            signalfd_siginfo si{};
            while (::read(sfd.fd, &si, sizeof(si)) == static_cast<ssize_t>(sizeof(si))) {
                const int sig = static_cast<int>(si.ssi_signo);
                if (sig == SIGTERM || sig == SIGINT) {
                    running = false;
                    break;
                } else if (sig == SIGUSR1) {
                    advance_bar_page(state, 1);
                    next_rotate_ms = now + kRotationIntervalMs;
                    need_emit = true;
                } else if (sig == SIGUSR2) {
                    advance_bar_page(state, -1);
                    next_rotate_ms = now + kRotationIntervalMs;
                    need_emit = true;
                } else if (sig == SIGRTMIN) {
                    jump_to_media_page(state);
                    next_rotate_ms = now + kRotationIntervalMs;
                    need_emit = true;
                }
            }
        }
        if (!running) {
            break;
        }

        // 2. Hyprland IPC events
        if (idx_hypr >= 0 && (fds[idx_hypr].revents & (POLLIN | POLLERR | POLLHUP))) {
            char buf[4096];
            bool closed = false;
            for (;;) {
                const ssize_t n = ::read(hypr_sock2.fd, buf, sizeof(buf));
                if (n > 0) {
                    hypr_buf.append(buf, static_cast<std::size_t>(n));
                } else if (n == 0) {
                    closed = true;
                    break;
                } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                } else {
                    closed = true;
                    break;
                }
            }

            std::size_t nl_pos = 0;
            while ((nl_pos = hypr_buf.find('\n')) != std::string::npos) {
                std::string line = hypr_buf.substr(0, nl_pos);
                hypr_buf.erase(0, nl_pos + 1);
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                if (line.rfind("activewindow>>", 0) == 0) {
                    std::string rest = line.substr(14);
                    const auto comma = rest.find(',');
                    const std::string app =
                        (comma == std::string::npos) ? rest : rest.substr(0, comma);
                    const std::string title =
                        (comma == std::string::npos) ? app : rest.substr(comma + 1);
                    const std::string wname = !title.empty() ? title : (!app.empty() ? app : "Desktop");
                    if (state.active_window != wname || state.active_app != app) {
                        state.active_window = wname;
                        state.active_app = app;
                        if (std::string_view(bar_page_name(state.page_idx)) == "window") {
                            need_emit = true;
                        }
                    }
                } else if (line.rfind("workspace>>", 0) == 0 || line.rfind("focusedmon>>", 0) == 0) {
                    if (refresh_active_window(state) &&
                        std::string_view(bar_page_name(state.page_idx)) == "window") {
                        need_emit = true;
                    }
                }
            }
            if (closed || (fds[idx_hypr].revents & (POLLERR | POLLHUP))) {
                hypr_sock2.reset();
                hypr_buf.clear();
                next_hypr_reconnect_ms = now + 2000;
            }
        }

        // 3. D-Bus MPRIS & PowerProfiles signals
        if (idx_ubus >= 0 && fds[idx_ubus].revents != 0) {
            user_bus_dirty = false;
            drain_dbus_events(user_bus.bus);
            if (user_bus_dirty) {
                if (refresh_mpris(user_bus.bus, state, aurora, now) &&
                    std::string_view(bar_page_name(state.page_idx)) == "media") {
                    need_emit = true;
                }
                next_mpris_sync_ms = now + kMprisSafetyRefreshMs;
            }
        }
        if (idx_sbus >= 0 && fds[idx_sbus].revents != 0) {
            sys_bus_dirty = false;
            drain_dbus_events(sys_bus.bus);
            if (sys_bus_dirty) {
                if (auto prof = query_power_profile(sys_bus.bus)) {
                    if (!prof->empty() && state.power_profile != *prof) {
                        state.power_profile = *prof;
                        if (std::string_view(bar_page_name(state.page_idx)) == "power") {
                            need_emit = true;
                        }
                    }
                }
            }
        }

        // 4. Periodic timers
        if (now >= next_mpris_sync_ms) {
            next_mpris_sync_ms = now + kMprisSafetyRefreshMs;
            if (!user_bus) {
                init_user_mpris_bus(user_bus, &user_bus_dirty);
            }
            if (user_bus && refresh_mpris(user_bus.bus, state, aurora, now) &&
                std::string_view(bar_page_name(state.page_idx)) == "media") {
                need_emit = true;
            }
        }

        if (now >= next_sensors_ms) {
            next_sensors_ms = now + kSensorsIntervalMs;
            state.cpu_temp = read_cpu_temp();
            read_battery(state.battery_pct, state.battery_status);
            read_gpu(nvidia_present, state.gpu_temp, state.gpu_model);
            if (!sys_bus) {
                init_system_power_bus(sys_bus, &sys_bus_dirty);
                if (auto prof = query_power_profile(sys_bus.bus); prof && !prof->empty()) {
                    state.power_profile = *prof;
                }
            }
            const std::string_view cur_page = bar_page_name(state.page_idx);
            if (cur_page == "temperature" || cur_page == "battery" || cur_page == "gpu") {
                need_emit = true;
            }
        }

        if (now >= next_media_tick_ms) {
            next_media_tick_ms = now + kMediaTickIntervalMs;
            if (state.play_status == "Playing") {
                state.position_us += 2000000LL;
                if (std::string_view(bar_page_name(state.page_idx)) == "media") {
                    need_emit = true;
                }
            }
        }

        if (now >= next_datetime_ms) {
            next_datetime_ms = now + kDatetimeTickIntervalMs;
            std::tm tm_now{};
            const std::time_t tt = std::time(nullptr);
            ::localtime_r(&tt, &tm_now);
            if (tm_now.tm_min != last_minute) {
                last_minute = tm_now.tm_min;
                if (std::string_view(bar_page_name(state.page_idx)) == "datetime") {
                    need_emit = true;
                }
            }
        }

        if (now >= next_rotate_ms) {
            next_rotate_ms = now + kRotationIntervalMs;
            advance_bar_page(state, 1);
            need_emit = true;
        }

        if (need_emit) {
            if (!emit_stdout_json(state)) {
                break;
            }
        }
    }

    aurora.apply(false, true);
    ::unlink(pid_path.c_str());
    return 0;
}
