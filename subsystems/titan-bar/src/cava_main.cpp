#include "titan_bar/cava_monitor.hpp"
#include "titan_bar/common.hpp"
#include "titan_bar/dbus_mpris.hpp"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

namespace {

using namespace titan::bar;

constexpr const char *kCavaConf =
    "[general]\n"
    "bars = 8\n"
    "framerate = 30\n"
    "autosens = 1\n"
    "[input]\n"
    "method = pulse\n"
    "source = auto\n"
    "[output]\n"
    "method = raw\n"
    "raw_target = /dev/stdout\n"
    "data_format = ascii\n"
    "ascii_max_range = 7\n"
    "bar_delimiter = 59\n";

volatile std::sig_atomic_t g_stop = 0;

void on_sig(int) { g_stop = 1; }

bool emit_json_line(const std::string &json_str) {
    const std::string line = json_str + "\n";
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

} // namespace

int main() {
    ::signal(SIGPIPE, SIG_IGN);
    ::signal(SIGINT, on_sig);
    ::signal(SIGTERM, on_sig);

    char conf_path[] = "/tmp/titan-cava-XXXXXX";
    const int conf_fd = ::mkstemp(conf_path);
    if (conf_fd < 0) {
        return 1;
    }
    {
        const std::size_t len = std::strlen(kCavaConf);
        std::size_t off = 0;
        while (off < len) {
            const ssize_t n = ::write(conf_fd, kCavaConf + off, len - off);
            if (n > 0) {
                off += static_cast<std::size_t>(n);
            } else if (n < 0 && errno == EINTR) {
                continue;
            } else {
                break;
            }
        }
        ::close(conf_fd);
    }

    pid_t cava_pid = -1;
    UniqueFd cava_stdout;
    auto stop_cava = [&]() {
        cava_stdout.reset();
        if (cava_pid > 0) {
            ::kill(cava_pid, SIGTERM);
            int st = 0;
            bool reaped = false;
            for (int i = 0; i < 10; ++i) {
                const pid_t r = ::waitpid(cava_pid, &st, WNOHANG);
                if (r == cava_pid || (r < 0 && errno == ECHILD)) {
                    reaped = true;
                    break;
                }
                ::usleep(50000);
            }
            if (!reaped) {
                ::kill(cava_pid, SIGKILL);
                while (::waitpid(cava_pid, &st, 0) < 0 && errno == EINTR) {
                }
            }
            cava_pid = -1;
        }
    };

    auto start_cava = [&]() -> bool {
        int pfd[2]{-1, -1};
        if (::pipe2(pfd, O_CLOEXEC) != 0) {
            return false;
        }
        const pid_t pid = ::fork();
        if (pid < 0) {
            ::close(pfd[0]);
            ::close(pfd[1]);
            return false;
        }
        if (pid == 0) {
            ::dup2(pfd[1], STDOUT_FILENO);
            ::close(pfd[0]);
            ::close(pfd[1]);
            int devnull = ::open("/dev/null", O_RDWR);
            if (devnull >= 0) {
                ::dup2(devnull, STDIN_FILENO);
                ::dup2(devnull, STDERR_FILENO);
                if (devnull > STDERR_FILENO) ::close(devnull);
            }
            char *argv[] = {
                const_cast<char *>("cava"),
                const_cast<char *>("-p"),
                conf_path,
                nullptr,
            };
            ::execvp("cava", argv);
            ::_exit(127);
        }
        ::close(pfd[1]);
        cava_pid = pid;
        cava_stdout.reset(pfd[0]);
        return true;
    };

    SdBusHandle user_bus;
    init_user_mpris_bus(user_bus, nullptr);

    int silent_frames = 0;
    bool was_visible = false;
    long long last_mpris_ms = 0;
    std::string cached_title;
    std::string line_buf;

    if (!emit_json_line(render_cava_silent_json())) {
        ::unlink(conf_path);
        return 0;
    }

    while (!g_stop) {
        if (!has_active_audio()) {
            if (was_visible) {
                if (!emit_json_line(render_cava_silent_json())) {
                    break;
                }
                was_visible = false;
            }
            stop_cava();
            line_buf.clear();
            ::usleep(1500000);
            continue;
        }

        if (cava_pid <= 0) {
            if (!start_cava()) {
                ::usleep(1500000);
                continue;
            }
            silent_frames = 0;
            line_buf.clear();
        }

        pollfd pfd{cava_stdout.fd, POLLIN, 0};
        const int pr = ::poll(&pfd, 1, 1000);
        if (pr < 0) {
            if (errno == EINTR) continue;
            stop_cava();
            ::usleep(500000);
            continue;
        }
        if (pr == 0) {
            continue;
        }

        char buf[1024];
        const ssize_t n = ::read(cava_stdout.fd, buf, sizeof(buf));
        if (n <= 0) {
            stop_cava();
            line_buf.clear();
            ::usleep(500000);
            continue;
        }
        line_buf.append(buf, static_cast<std::size_t>(n));

        std::size_t nl = 0;
        while ((nl = line_buf.find('\n')) != std::string::npos) {
            const std::string frame = line_buf.substr(0, nl);
            line_buf.erase(0, nl + 1);

            bool has_sound = false;
            const std::string bars = format_cava_bars(frame, has_sound);
            if (bars.empty()) {
                continue;
            }

            if (has_sound) {
                silent_frames = 0;
                const long long now = monotonic_ms();
                if (now - last_mpris_ms > 2000) {
                    if (!user_bus) {
                        init_user_mpris_bus(user_bus, nullptr);
                    }
                    cached_title = query_mpris_title_artist(user_bus.bus);
                    last_mpris_ms = now;
                }
                if (!emit_json_line(render_cava_playing_json(bars, cached_title))) {
                    g_stop = 1;
                    break;
                }
                was_visible = true;
            } else {
                ++silent_frames;
                if (silent_frames >= 10 && was_visible) {
                    if (!emit_json_line(render_cava_silent_json())) {
                        g_stop = 1;
                        break;
                    }
                    was_visible = false;
                }
                if (silent_frames >= 135) {
                    stop_cava();
                    line_buf.clear();
                    ::usleep(1000000);
                    break;
                }
            }
        }
    }

    stop_cava();
    ::unlink(conf_path);
    return 0;
}

