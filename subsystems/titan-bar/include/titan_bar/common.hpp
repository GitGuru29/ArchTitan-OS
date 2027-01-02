#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace titan::bar {

/// Simple RAII owner for POSIX file descriptors.
struct UniqueFd {
    int fd{-1};
    UniqueFd() = default;
    explicit UniqueFd(int f) : fd(f) {}
    ~UniqueFd();
    UniqueFd(const UniqueFd &) = delete;
    UniqueFd &operator=(const UniqueFd &) = delete;
    UniqueFd(UniqueFd &&other) noexcept : fd(other.fd) { other.fd = -1; }
    UniqueFd &operator=(UniqueFd &&other) noexcept;
    void reset(int new_fd = -1);
    int release();
    explicit operator bool() const { return fd >= 0; }
};

/// Return env var if non-empty, otherwise fallback.
std::string env_or(const char *name, std::string_view fallback);

std::string home_dir();
std::string runtime_dir();
std::string config_dir();

/// Escape `<`, `>`, `&` matching Python's `html.escape(s, quote=False)`.
std::string html_escape(std::string_view s);

/// Collapse newlines/runs of whitespace to single spaces, trim, and truncate to `max_chars`
/// Unicode codepoints appending UTF-8 ellipsis `…` if truncated.
std::string truncate_clean(std::string_view s, std::size_t max_chars);

/// Read up to `max_bytes` from a file, returning trimmed text or std::nullopt on failure.
std::optional<std::string> read_file_trimmed(const std::string &path, std::size_t max_bytes = 262144);

/// Read entire file up to `max_bytes`, returning raw contents or std::nullopt on failure.
std::optional<std::string> read_file_raw(const std::string &path, std::size_t max_bytes = 1048576);

/// Atomically write `content` to `path` using a PID-scoped temporary file + rename.
bool atomic_write_text(const std::string &path, std::string_view content);

/// Locate Hyprland event socket (`.socket2.sock`) or command socket (`.socket.sock`).
std::string find_hyprland_socket(std::string_view sock_name);

/// Connect to a Unix domain stream socket, optionally setting non-blocking mode.
int connect_unix_socket(const std::string &path, bool non_blocking);

struct ActiveWindowInfo {
    bool valid{false};
    int pid{0};
    std::string title;
    std::string wm_class;
};

/// Query `j/activewindow` directly over Hyprland `.socket.sock` (zero `hyprctl` forks).
ActiveWindowInfo query_hyprland_active_window();

struct CommandResult {
    int exit_code{-1};
    std::string stdout_text;
};

/// Execute `argv` directly without invoking `/bin/sh`, capturing stdout up to `timeout_ms`.
CommandResult exec_capture(const std::vector<std::string> &argv, int timeout_ms = 500,
                           std::string_view stdin_data = {});

/// Spawn `argv` in a detached session with stdout/stderr redirected to `/dev/null`.
bool spawn_detached(const std::vector<std::string> &argv);

/// Check if an executable name exists in PATH.
bool command_exists(std::string_view bin);

/// Current monotonic milliseconds.
long long monotonic_ms();

} // namespace titan::bar

