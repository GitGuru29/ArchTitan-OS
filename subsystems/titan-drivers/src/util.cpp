#include "titan_drivers/util.hpp"
#include "titan_drivers/types.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <pwd.h>
#include <sstream>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;

namespace titan::drivers {

std::string to_string(BusType b) {
    switch (b) {
    case BusType::Pci:      return "pci";
    case BusType::Usb:      return "usb";
    case BusType::Platform: return "platform";
    }
    return "unknown";
}

std::string to_string(DeviceCategory c) {
    switch (c) {
    case DeviceCategory::Wifi:           return "wifi";
    case DeviceCategory::Ethernet:       return "ethernet";
    case DeviceCategory::Bluetooth:      return "bluetooth";
    case DeviceCategory::UsbModeswitch:  return "usb_modeswitch";
    case DeviceCategory::Gpu:            return "gpu";
    case DeviceCategory::Audio:          return "audio";
    case DeviceCategory::Biometric:      return "biometric";
    case DeviceCategory::Thermal:        return "thermal";
    case DeviceCategory::Virtualization: return "virtualization";
    case DeviceCategory::CardReader:     return "card_reader";
    case DeviceCategory::Storage:        return "storage";
    case DeviceCategory::Other:          return "other";
    }
    return "other";
}

std::string to_string(DriverStatus s) {
    switch (s) {
    case DriverStatus::Healthy:            return "healthy";
    case DriverStatus::QuirkRecommended:   return "quirk_recommended";
    case DriverStatus::FirmwareMissing:    return "firmware_missing";
    case DriverStatus::UnboundNeedsDriver: return "unbound_needs_driver";
    case DriverStatus::ModeswitchNeeded:   return "modeswitch_needed";
    case DriverStatus::DkmsActive:         return "dkms_active";
    }
    return "healthy";
}

namespace util {

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string normalize_hex4(const std::string& raw) {
    return normalize_hex_class(raw, 4);
}

std::string normalize_hex_class(const std::string& raw, size_t width) {
    std::string s = to_lower(trim(raw));
    if (s.rfind("0x", 0) == 0) {
        s = s.substr(2);
    }
    if (s.empty()) {
        return "";
    }
    for (unsigned char ch : s) {
        if (!std::isxdigit(ch)) {
            return "";
        }
    }
    if (s.size() < width) {
        s = std::string(width - s.size(), '0') + s;
    } else if (s.size() > width) {
        s = s.substr(s.size() - width);
    }
    return s;
}

std::string read_file_trimmed(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << ifs.rdbuf();
    return trim(ss.str());
}

std::vector<std::string> read_lines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        return lines;
    }
    std::string line;
    while (std::getline(ifs, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

std::string in_root(const std::string& root_prefix, const std::string& abs_path) {
    if (root_prefix.empty() || root_prefix == "/") {
        return abs_path;
    }
    std::string base = root_prefix;
    while (base.size() > 1 && base.back() == '/') {
        base.pop_back();
    }
    if (abs_path.empty() || abs_path.front() != '/') {
        return base + "/" + abs_path;
    }
    return base + abs_path;
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                out += buf;
            } else {
                out += static_cast<char>(c);
            }
            break;
        }
    }
    return out;
}

std::string detect_kernel_release(const std::string& override_kver) {
    if (!override_kver.empty()) {
        return override_kver;
    }
    struct utsname u {};
    if (uname(&u) == 0) {
        return std::string(u.release);
    }
    return "";
}

std::string kernel_headers_package(const std::string& kver) {
    if (kver.find("-lts") != std::string::npos) return "linux-lts-headers";
    if (kver.find("-zen") != std::string::npos) return "linux-zen-headers";
    if (kver.find("-hardened") != std::string::npos) return "linux-hardened-headers";
    return "linux-headers";
}

std::string read_symlink_basename(const std::string& path) {
    std::error_code ec;
    if (!fs::is_symlink(path, ec)) {
        return "";
    }
    fs::path target = fs::read_symlink(path, ec);
    if (ec) {
        return "";
    }
    return target.filename().string();
}

CmdResult run_argv(const std::vector<std::string>& argv) {
    CmdResult res;
    if (argv.empty()) {
        res.exit_code = 1;
        return res;
    }

    int pipefd[2]{-1, -1};
    if (pipe(pipefd) != 0) {
        res.exit_code = 1;
        res.output = "pipe() failed";
        return res;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        res.exit_code = 1;
        res.output = "fork() failed";
        return res;
    }

    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[1]);

        std::vector<char*> c_args;
        c_args.reserve(argv.size() + 1);
        for (const auto& s : argv) {
            c_args.push_back(const_cast<char*>(s.c_str()));
        }
        c_args.push_back(nullptr);
        execvp(c_args[0], c_args.data());
        _exit(127);
    }

    close(pipefd[1]);
    std::array<char, 4096> buf{};
    for (;;) {
        ssize_t n = read(pipefd[0], buf.data(), buf.size());
        if (n > 0) {
            res.output.append(buf.data(), static_cast<size_t>(n));
        } else if (n == 0) {
            break;
        } else if (errno != EINTR) {
            break;
        }
    }
    close(pipefd[0]);

    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if (WIFEXITED(status)) {
        res.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        res.exit_code = 128 + WTERMSIG(status);
    } else {
        res.exit_code = 1;
    }
    return res;
}

CmdResult run_argv_as_user(const std::string& username, const std::vector<std::string>& argv) {
    if (username.empty() || !is_root()) {
        return run_argv(argv);
    }
    std::vector<std::string> wrapped = {"runuser", "-u", username, "--"};
    wrapped.insert(wrapped.end(), argv.begin(), argv.end());
    return run_argv(wrapped);
}

std::string detect_build_user(const std::string& root_prefix) {
    if (const char* sudo_user = std::getenv("SUDO_USER")) {
        std::string u = trim(sudo_user);
        if (!u.empty() && u != "root") {
            return u;
        }
    }
    if (const char* pkexec_uid = std::getenv("PKEXEC_UID")) {
        uid_t uid = static_cast<uid_t>(std::strtoul(pkexec_uid, nullptr, 10));
        if (uid >= 1000) {
            if (struct passwd* pw = getpwuid(uid)) {
                return std::string(pw->pw_name);
            }
        }
    }

    const std::string passwd_path = in_root(root_prefix, "/etc/passwd");
    std::string live_fallback;
    for (const auto& line : read_lines(passwd_path)) {
        std::stringstream ss(line);
        std::string name, pw_field, uid_str;
        if (!std::getline(ss, name, ':')) continue;
        if (!std::getline(ss, pw_field, ':')) continue;
        if (!std::getline(ss, uid_str, ':')) continue;
        unsigned long uid = std::strtoul(uid_str.c_str(), nullptr, 10);
        if (uid >= 1000 && uid < 60000) {
            if (name == "archtitan") {
                live_fallback = name;
            } else {
                return name;
            }
        }
    }
    return live_fallback;
}

bool is_root() {
    return geteuid() == 0;
}

bool is_live_iso() {
    std::error_code ec;
    return fs::exists("/run/archiso", ec);
}

}  // namespace util
}  // namespace titan::drivers

