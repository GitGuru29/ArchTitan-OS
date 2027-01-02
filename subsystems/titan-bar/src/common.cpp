#include "titan_bar/common.hpp"

#include <nlohmann/json.hpp>

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <sstream>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace titan::bar {

UniqueFd::~UniqueFd() { reset(); }

UniqueFd &UniqueFd::operator=(UniqueFd &&other) noexcept {
    if (this != &other) {
        reset(other.fd);
        other.fd = -1;
    }
    return *this;
}

void UniqueFd::reset(int new_fd) {
    if (fd >= 0) {
        ::close(fd);
    }
    fd = new_fd;
}

int UniqueFd::release() {
    int old = fd;
    fd = -1;
    return old;
}

std::string env_or(const char *name, std::string_view fallback) {
    const char *v = std::getenv(name);
    if (v && v[0] != '\0') {
        return std::string(v);
    }
    return std::string(fallback);
}

std::string home_dir() {
    const char *h = std::getenv("HOME");
    if (h && h[0] != '\0') {
        return std::string(h);
    }
    if (struct passwd *pw = ::getpwuid(::getuid())) {
        if (pw->pw_dir) {
            return std::string(pw->pw_dir);
        }
    }
    return "/tmp";
}

std::string runtime_dir() {
    return env_or("XDG_RUNTIME_DIR", "/tmp");
}

std::string config_dir() {
    const char *xdg = std::getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0] != '\0') {
        return std::string(xdg);
    }
    return home_dir() + "/.config";
}

std::string html_escape(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        default: out.push_back(c); break;
        }
    }
    return out;
}

std::string truncate_clean(std::string_view s, std::size_t max_chars) {
    // Match Python `" ".join(str(s).splitlines()).strip()` cleanly.
    std::string collapsed;
    collapsed.reserve(s.size());
    bool in_line_ws = false;
    bool started = false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\r' || c == '\n') {
            if (started) {
                in_line_ws = true;
            }
            continue;
        }
        if (c == ' ' || c == '\t') {
            if (started) {
                if (in_line_ws) {
                    continue;
                }
                collapsed.push_back(' ');
            }
        } else {
            if (in_line_ws && !collapsed.empty() && collapsed.back() != ' ') {
                collapsed.push_back(' ');
            }
            in_line_ws = false;
            started = true;
            collapsed.push_back(c);
        }
    }
    while (!collapsed.empty() && collapsed.back() == ' ') {
        collapsed.pop_back();
    }

    // Count UTF-8 codepoints and truncate cleanly on codepoint boundaries.
    std::size_t cp_count = 0;
    std::size_t cut_byte = collapsed.size();
    for (std::size_t i = 0; i < collapsed.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(collapsed[i]);
        if ((ch & 0xC0) != 0x80) {
            if (cp_count == max_chars) {
                cut_byte = i;
            }
            ++cp_count;
        }
    }
    if (cp_count <= max_chars) {
        return collapsed;
    }
    return collapsed.substr(0, cut_byte) + "\xE2\x80\xA6";
}

std::optional<std::string> read_file_raw(const std::string &path, std::size_t max_bytes) {
    UniqueFd fd(::open(path.c_str(), O_RDONLY | O_CLOEXEC));
    if (!fd) {
        return std::nullopt;
    }
    std::string data;
    char buf[8192];
    while (data.size() < max_bytes) {
        const std::size_t to_read = std::min(sizeof(buf), max_bytes - data.size());
        const ssize_t n = ::read(fd.fd, buf, to_read);
        if (n > 0) {
            data.append(buf, static_cast<std::size_t>(n));
        } else if (n == 0) {
            break;
        } else if (errno != EINTR) {
            return std::nullopt;
        }
    }
    return data;
}

std::optional<std::string> read_file_trimmed(const std::string &path, std::size_t max_bytes) {
    auto raw = read_file_raw(path, max_bytes);
    if (!raw) {
        return std::nullopt;
    }
    std::string &s = *raw;
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return std::string{};
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

bool atomic_write_text(const std::string &path, std::string_view content) {
    const std::string tmp = path + ".tmp." + std::to_string(::getpid());
    {
        UniqueFd fd(::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644));
        if (!fd) {
            return false;
        }
        std::size_t written = 0;
        while (written < content.size()) {
            const ssize_t n = ::write(fd.fd, content.data() + written, content.size() - written);
            if (n > 0) {
                written += static_cast<std::size_t>(n);
            } else if (n < 0 && errno != EINTR) {
                ::unlink(tmp.c_str());
                return false;
            }
        }
    }
    if (::rename(tmp.c_str(), path.c_str()) != 0) {
        ::unlink(tmp.c_str());
        return false;
    }
    return true;
}

static bool is_socket_file(const std::string &path) {
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0 && S_ISSOCK(st.st_mode);
}

std::string find_hyprland_socket(std::string_view sock_name) {
    const std::string uid_str = std::to_string(::getuid());
    const char *his = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");

    std::vector<std::string> candidates;
    if (his && his[0] != '\0') {
        candidates.push_back(runtime_dir() + "/hypr/" + his + "/" + std::string(sock_name));
        candidates.push_back("/run/user/" + uid_str + "/hypr/" + his + "/" + std::string(sock_name));
        candidates.push_back("/tmp/hypr/" + std::string(his) + "/" + std::string(sock_name));
    }

    const std::vector<std::string> bases = {
        runtime_dir() + "/hypr",
        "/run/user/" + uid_str + "/hypr",
        "/tmp/hypr",
    };

    for (const auto &c : candidates) {
        if (is_socket_file(c)) {
            return c;
        }
    }

    std::string best_path;
    time_t best_mtime = -1;
    for (const auto &base : bases) {
        DIR *dir = ::opendir(base.c_str());
        if (!dir) {
            continue;
        }
        while (struct dirent *ent = ::readdir(dir)) {
            if (ent->d_name[0] == '.') {
                continue;
            }
            const std::string full = base + "/" + ent->d_name + "/" + std::string(sock_name);
            struct stat st {};
            if (::stat(full.c_str(), &st) == 0 && S_ISSOCK(st.st_mode)) {
                if (st.st_mtime >= best_mtime) {
                    best_mtime = st.st_mtime;
                    best_path = full;
                }
            }
        }
        ::closedir(dir);
    }
    return best_path;
}

int connect_unix_socket(const std::string &path, bool non_blocking) {
    if (path.empty() || path.size() >= sizeof(sockaddr_un::sun_path)) {
        return -1;
    }
    int flags = SOCK_STREAM | SOCK_CLOEXEC;
    if (non_blocking) {
        flags |= SOCK_NONBLOCK;
    }
    UniqueFd fd(::socket(AF_UNIX, flags, 0));
    if (!fd) {
        return -1;
    }
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::memcpy(addr.sun_path, path.c_str(), path.size() + 1);
    if (::connect(fd.fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0) {
        return -1;
    }
    return fd.release();
}

ActiveWindowInfo query_hyprland_active_window() {
    ActiveWindowInfo info;
    const std::string sock = find_hyprland_socket(".socket.sock");
    UniqueFd fd(connect_unix_socket(sock, false));
    if (!fd) {
        return info;
    }

    timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 300000;
    ::setsockopt(fd.fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd.fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    constexpr std::string_view cmd = "j/activewindow";
    if (::write(fd.fd, cmd.data(), cmd.size()) != static_cast<ssize_t>(cmd.size())) {
        return info;
    }

    std::string raw;
    char buf[4096];
    for (;;) {
        const ssize_t n = ::read(fd.fd, buf, sizeof(buf));
        if (n > 0) {
            raw.append(buf, static_cast<std::size_t>(n));
            if (raw.size() > 65536) {
                break;
            }
        } else if (n == 0 || errno != EINTR) {
            break;
        }
    }

    if (raw.empty()) {
        return info;
    }
    try {
        const auto j = nlohmann::json::parse(raw);
        if (j.is_object()) {
            info.valid = true;
            if (j.contains("pid") && j["pid"].is_number_integer()) {
                info.pid = j["pid"].get<int>();
            }
            if (j.contains("title") && j["title"].is_string()) {
                info.title = j["title"].get<std::string>();
            }
            if (j.contains("class") && j["class"].is_string()) {
                info.wm_class = j["class"].get<std::string>();
            }
        }
    } catch (...) {
    }
    return info;
}

CommandResult exec_capture(const std::vector<std::string> &argv, int timeout_ms,
                           std::string_view stdin_data) {
    CommandResult res;
    if (argv.empty()) {
        return res;
    }

    int out_pipe[2]{-1, -1};
    int in_pipe[2]{-1, -1};
    if (::pipe2(out_pipe, O_CLOEXEC | O_NONBLOCK) != 0) {
        return res;
    }
    const bool has_stdin = !stdin_data.empty();
    if (has_stdin && ::pipe2(in_pipe, O_CLOEXEC) != 0) {
        ::close(out_pipe[0]);
        ::close(out_pipe[1]);
        return res;
    }

    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(out_pipe[0]);
        ::close(out_pipe[1]);
        if (has_stdin) {
            ::close(in_pipe[0]);
            ::close(in_pipe[1]);
        }
        return res;
    }

    if (pid == 0) {
        ::dup2(out_pipe[1], STDOUT_FILENO);
        ::close(out_pipe[0]);
        ::close(out_pipe[1]);

        int devnull = ::open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            if (has_stdin) {
                ::dup2(in_pipe[0], STDIN_FILENO);
            } else {
                ::dup2(devnull, STDIN_FILENO);
            }
            ::dup2(devnull, STDERR_FILENO);
            if (devnull > STDERR_FILENO) {
                ::close(devnull);
            }
        }
        if (has_stdin) {
            ::close(in_pipe[0]);
            ::close(in_pipe[1]);
        }

        std::vector<char *> cargv;
        cargv.reserve(argv.size() + 1);
        for (const auto &a : argv) {
            cargv.push_back(const_cast<char *>(a.c_str()));
        }
        cargv.push_back(nullptr);
        ::execvp(cargv[0], cargv.data());
        ::_exit(127);
    }

    ::close(out_pipe[1]);
    UniqueFd read_fd(out_pipe[0]);
    if (has_stdin) {
        ::close(in_pipe[0]);
        std::size_t off = 0;
        while (off < stdin_data.size()) {
            const ssize_t n = ::write(in_pipe[1], stdin_data.data() + off, stdin_data.size() - off);
            if (n > 0) {
                off += static_cast<std::size_t>(n);
            } else if (n < 0 && errno == EINTR) {
                continue;
            } else {
                break;
            }
        }
        ::close(in_pipe[1]);
    }

    const long long deadline = monotonic_ms() + timeout_ms;
    char buf[4096];
    bool eof = false;
    while (!eof) {
        const long long rem = deadline - monotonic_ms();
        if (rem <= 0) {
            ::kill(pid, SIGKILL);
            break;
        }
        pollfd pfd{read_fd.fd, POLLIN, 0};
        const int pr = ::poll(&pfd, 1, static_cast<int>(rem));
        if (pr < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (pr == 0) {
            ::kill(pid, SIGKILL);
            break;
        }
        for (;;) {
            const ssize_t n = ::read(read_fd.fd, buf, sizeof(buf));
            if (n > 0) {
                res.stdout_text.append(buf, static_cast<std::size_t>(n));
            } else if (n == 0) {
                eof = true;
                break;
            } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            } else if (errno != EINTR) {
                eof = true;
                break;
            }
        }
    }

    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    if (WIFEXITED(status)) {
        res.exit_code = WEXITSTATUS(status);
    }
    return res;
}

bool spawn_detached(const std::vector<std::string> &argv) {
    if (argv.empty()) {
        return false;
    }
    const pid_t pid = ::fork();
    if (pid < 0) {
        return false;
    }
    if (pid == 0) {
        ::setsid();
        const pid_t grand = ::fork();
        if (grand < 0) {
            ::_exit(1);
        }
        if (grand > 0) {
            ::_exit(0);
        }
        int devnull = ::open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            ::dup2(devnull, STDIN_FILENO);
            ::dup2(devnull, STDOUT_FILENO);
            ::dup2(devnull, STDERR_FILENO);
            if (devnull > STDERR_FILENO) {
                ::close(devnull);
            }
        }
        std::vector<char *> cargv;
        cargv.reserve(argv.size() + 1);
        for (const auto &a : argv) {
            cargv.push_back(const_cast<char *>(a.c_str()));
        }
        cargv.push_back(nullptr);
        ::execvp(cargv[0], cargv.data());
        ::_exit(127);
    }
    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool command_exists(std::string_view bin) {
    if (bin.empty()) {
        return false;
    }
    if (bin.find('/') != std::string_view::npos) {
        return ::access(std::string(bin).c_str(), X_OK) == 0;
    }
    const char *path_env = std::getenv("PATH");
    if (!path_env) {
        return false;
    }
    std::stringstream ss(path_env);
    std::string dir;
    while (std::getline(ss, dir, ':')) {
        const std::string candidate = (dir.empty() ? "." : dir) + "/" + std::string(bin);
        if (::access(candidate.c_str(), X_OK) == 0) {
            return true;
        }
    }
    return false;
}

long long monotonic_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

} // namespace titan::bar

