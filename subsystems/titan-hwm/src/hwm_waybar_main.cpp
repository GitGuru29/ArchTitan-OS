#include "titan_hwm/hwm_waybar.hpp"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <poll.h>
#include <string>
#include <string_view>
#include <sys/inotify.h>
#include <unistd.h>

namespace {

volatile std::sig_atomic_t g_stop = 0;

void on_signal(int) { g_stop = 1; }

bool write_line(const std::string &line) {
    const std::string payload = line + "\n";
    std::size_t off = 0;
    while (off < payload.size()) {
        const ssize_t n = ::write(STDOUT_FILENO, payload.data() + off, payload.size() - off);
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

int run_watch(const std::string &telemetry_path) {
    ::signal(SIGPIPE, SIG_IGN);
    ::signal(SIGINT, on_signal);
    ::signal(SIGTERM, on_signal);

    namespace fs = std::filesystem;
    const fs::path p(telemetry_path);
    const std::string parent = p.has_parent_path() ? p.parent_path().string() : std::string(".");
    const std::string target_name = p.filename().string();

    int ifd = -1;
    auto close_watch = [&]() {
        if (ifd >= 0) {
            ::close(ifd);
            ifd = -1;
        }
    };
    auto ensure_watch = [&]() {
        if (ifd >= 0) {
            return;
        }
        const int fd = ::inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        if (fd < 0) {
            return;
        }
        constexpr uint32_t mask = IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_DELETE | IN_MODIFY;
        if (::inotify_add_watch(fd, parent.c_str(), mask) >= 0) {
            ifd = fd;
        } else {
            ::close(fd);
        }
    };

    std::string last_emitted;
    while (!g_stop) {
        ensure_watch();
        const std::string out = titan::hwm::render_hwm_waybar_json(telemetry_path);
        if (out != last_emitted) {
            if (!write_line(out)) {
                break;
            }
            last_emitted = out;
        }

        if (ifd < 0) {
            ::usleep(3000000);
            continue;
        }

        pollfd pfd{ifd, POLLIN, 0};
        const int pr = ::poll(&pfd, 1, 5000);
        if (pr < 0 && errno == EINTR) {
            continue;
        }
        if (pr > 0 && (pfd.revents & POLLIN)) {
            char buf[4096];
            bool saw_target = false;
            for (;;) {
                const ssize_t n = ::read(ifd, buf, sizeof(buf));
                if (n <= 0) {
                    break;
                }
                ssize_t i = 0;
                while (i < n) {
                    const auto *ev = reinterpret_cast<const inotify_event *>(buf + i);
                    if (ev->len > 0 && std::string_view(ev->name) == target_name) {
                        saw_target = true;
                    }
                    if (ev->mask & (IN_DELETE_SELF | IN_MOVE_SELF)) {
                        close_watch();
                        saw_target = true;
                    }
                    i += static_cast<ssize_t>(sizeof(inotify_event) + ev->len);
                }
            }
            if (!saw_target) {
                continue;
            }
        }
    }
    close_watch();
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    bool watch = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--watch" || arg == "-w") {
            watch = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: titan-hwm-waybar [--watch]\n";
            return 0;
        }
    }

    const char *env_path = std::getenv("THM_TELEMETRY_PATH");
    const std::string path =
        (env_path && env_path[0] != '\0') ? std::string(env_path) : "/run/archtitan/thm-state.json";
    if (watch) {
        return run_watch(path);
    }

    std::cout << titan::hwm::render_hwm_waybar_json(path) << '\n';
    return 0;
}
