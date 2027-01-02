#include "titan_bar/common.hpp"
#include "titan_bar/git_hud.hpp"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <iostream>
#include <poll.h>
#include <string>
#include <string_view>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_map>

namespace {

using namespace titan::bar;

constexpr long long kGracePeriodMs = 300000;
constexpr long long kActiveFocusPollMs = 4000;
constexpr long long kIdlePollMs = 15000;
constexpr long long kInotifyDebounceMs = 150;

volatile std::sig_atomic_t g_stop = 0;

void handle_signal(int) { g_stop = 1; }

void print_help() {
    std::cout << "Usage: titan-git-hud [--action {terminal,remote,copy,status}]\n";
}

bool is_browser_class(std::string_view wm_class) {
    std::string low(wm_class);
    for (char &c : low) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    for (const char *b : {"firefox", "chromium", "chrome", "zen", "brave",
                          "titanbrowser", "titan-browser", "org.archtitan.titanbrowser"}) {
        if (low.find(b) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool is_dev_class(std::string_view wm_class) {
    std::string low(wm_class);
    for (char &c : low) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    for (const char *d : {"kitty", "alacritty", "terminal", "foot", "konsole",
                          "code", "antigravity", "cursor", "sublime", "kate", "nvim"}) {
        if (low.find(d) != std::string::npos) {
            return true;
        }
    }
    return false;
}

struct GitWatch {
    UniqueFd inotify_fd;
    std::string watched_repo;

    void reset() {
        inotify_fd.reset();
        watched_repo.clear();
    }

    void watch_repo(const std::string &repo_path) {
        if (repo_path == watched_repo) {
            return;
        }
        reset();
        if (repo_path.empty()) {
            return;
        }
        UniqueFd fd(::inotify_init1(IN_NONBLOCK | IN_CLOEXEC));
        if (!fd) {
            return;
        }
        const std::string git_dir = repo_path + "/.git";
        constexpr uint32_t mask = IN_MODIFY | IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_DELETE;
        const int w1 = ::inotify_add_watch(fd.fd, git_dir.c_str(), mask);
        const std::string refs_heads = git_dir + "/refs/heads";
        ::inotify_add_watch(fd.fd, refs_heads.c_str(), mask);
        if (w1 >= 0) {
            inotify_fd = std::move(fd);
            watched_repo = repo_path;
        }
    }
};

bool write_line_stdout(const std::string &line) {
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

} // namespace

int main(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            print_help();
            return 0;
        }
        if (arg == "--action" && i + 1 < argc) {
            return run_git_hud_action(argv[++i]);
        }
        if (arg.rfind("--action=", 0) == 0) {
            return run_git_hud_action(arg.substr(9));
        }
    }

    ::signal(SIGPIPE, SIG_IGN);
    ::signal(SIGINT, handle_signal);
    ::signal(SIGTERM, handle_signal);

    const std::string state_path = git_hud_state_path();
    std::unordered_map<std::string, std::string> remote_cache;
    GitWatch watch;

    UniqueFd hypr_sock;
    std::string hypr_buf;
    long long next_reconnect_ms = 0;

    std::string last_known_repo;
    long long last_known_ms = 0;
    std::string last_emitted;
    long long dirty_git_at_ms = -1;

    while (!g_stop) {
        long long now = monotonic_ms();
        if (!hypr_sock && now >= next_reconnect_ms) {
            const std::string p = find_hyprland_socket(".socket2.sock");
            if (!p.empty()) {
                hypr_sock.reset(connect_unix_socket(p, true));
            }
            if (!hypr_sock) {
                next_reconnect_ms = now + 2000;
            }
        }

        const auto win = query_hyprland_active_window();
        const AppContext ctx = detect_app_context(win.wm_class, win.title);
        std::string repo = find_repo_from_pid(win.pid);
        if (repo.empty() && !win.title.empty()) {
            repo = check_title_for_workspace(win.title);
        }

        if (!repo.empty()) {
            last_known_repo = repo;
            last_known_ms = now;
        } else if (!last_known_repo.empty() && (now - last_known_ms) < kGracePeriodMs &&
                   is_browser_class(win.wm_class)) {
            repo = last_known_repo;
        }

        watch.watch_repo(repo);

        std::optional<GitInfo> info;
        if (!repo.empty()) {
            info = query_git_info(repo, &remote_cache);
            if (info) {
                save_git_hud_state(state_path, *info);
            }
        }

        const std::string out = format_git_hud_json(info, ctx);
        if (out != last_emitted) {
            if (!write_line_stdout(out)) {
                break;
            }
            last_emitted = out;
        }

        long long base_wait_ms = is_dev_class(win.wm_class) ? kActiveFocusPollMs : kIdlePollMs;
        if (dirty_git_at_ms > 0) {
            const long long rem = dirty_git_at_ms - now;
            base_wait_ms = std::max(10LL, std::min(base_wait_ms, rem));
        }

        pollfd pfds[2]{};
        nfds_t nfds = 0;
        int idx_hypr = -1;
        int idx_ino = -1;
        if (hypr_sock) {
            idx_hypr = static_cast<int>(nfds);
            pfds[nfds++] = {hypr_sock.fd, POLLIN, 0};
        }
        if (watch.inotify_fd) {
            idx_ino = static_cast<int>(nfds);
            pfds[nfds++] = {watch.inotify_fd.fd, POLLIN, 0};
        }

        const int pr = ::poll(pfds, nfds, static_cast<int>(base_wait_ms));
        if (pr < 0 && errno == EINTR) {
            continue;
        }
        now = monotonic_ms();

        if (idx_hypr >= 0 && (pfds[idx_hypr].revents & (POLLIN | POLLERR | POLLHUP))) {
            char buf[4096];
            bool closed = false;
            for (;;) {
                const ssize_t n = ::read(hypr_sock.fd, buf, sizeof(buf));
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
            if (hypr_buf.size() > 16384) {
                hypr_buf.erase(0, hypr_buf.size() - 4096);
            }
            if (closed || (pfds[idx_hypr].revents & (POLLERR | POLLHUP))) {
                hypr_sock.reset();
                hypr_buf.clear();
                next_reconnect_ms = now + 2000;
            }
            dirty_git_at_ms = -1;
        }

        if (idx_ino >= 0 && (pfds[idx_ino].revents & POLLIN)) {
            char ibuf[4096];
            while (::read(watch.inotify_fd.fd, ibuf, sizeof(ibuf)) > 0) {
            }
            if (dirty_git_at_ms < 0) {
                dirty_git_at_ms = now + kInotifyDebounceMs;
            }
        } else if (dirty_git_at_ms > 0 && now >= dirty_git_at_ms) {
            dirty_git_at_ms = -1;
        }
    }

    return 0;
}

