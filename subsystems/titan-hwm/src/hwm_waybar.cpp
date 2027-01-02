#include "titan_hwm/hwm_waybar.hpp"

#include <nlohmann/json.hpp>

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <fcntl.h>
#include <optional>
#include <string>
#include <unistd.h>

namespace titan::hwm {

namespace {

std::optional<std::string> read_trimmed(const std::string &path, std::size_t max_bytes) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return std::nullopt;
    }
    std::string raw;
    char buf[8192];
    while (raw.size() < max_bytes) {
        const std::size_t chunk = std::min(sizeof(buf), max_bytes - raw.size());
        const ssize_t n = ::read(fd, buf, chunk);
        if (n > 0) {
            raw.append(buf, static_cast<std::size_t>(n));
        } else if (n == 0) {
            break;
        } else if (errno != EINTR) {
            ::close(fd);
            return std::nullopt;
        }
    }
    ::close(fd);

    const auto first = raw.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return std::string{};
    }
    const auto last = raw.find_last_not_of(" \t\r\n");
    return raw.substr(first, last - first + 1);
}

std::string json_scalar_str(const nlohmann::json &obj, const char *key, const char *fallback) {
    if (!obj.is_object() || !obj.contains(key)) {
        return fallback;
    }
    const auto &v = obj[key];
    if (v.is_string()) {
        return v.get<std::string>();
    }
    if (v.is_number_integer()) {
        return std::to_string(v.get<long long>());
    }
    if (v.is_number_float()) {
        const double d = v.get<double>();
        if (std::floor(d) == d) {
            return std::to_string(static_cast<long long>(d));
        }
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", d);
        return std::string(buf);
    }
    if (v.is_boolean()) {
        return v.get<bool>() ? "true" : "false";
    }
    return fallback;
}

std::string inactive_payload(const std::string &state_path) {
    nlohmann::json out = {
        {"text", "\xF3\xB0\x92\x8B THM"},
        {"class", "inactive"},
        {"tooltip",
         "Titan Hardware Manager (THM)\nDaemon not running\nNo telemetry at " +
             state_path + "\n\nClick: Open THM status (or run: titan-hwm help)"},
    };
    return out.dump();
}

} // namespace

std::string render_hwm_waybar_json(const std::string &telemetry_path) {
    auto raw = read_trimmed(telemetry_path, 262144);
    if (!raw || raw->empty()) {
        return inactive_payload(telemetry_path);
    }

    nlohmann::json doc;
    try {
        doc = nlohmann::json::parse(*raw);
    } catch (...) {
        return inactive_payload(telemetry_path);
    }
    if (!doc.is_object()) {
        return inactive_payload(telemetry_path);
    }

    const auto pressure = doc.contains("pressure") && doc["pressure"].is_object()
                              ? doc["pressure"]
                              : nlohmann::json::object();
    const auto last_act = doc.contains("last_action") && doc["last_action"].is_object()
                              ? doc["last_action"]
                              : nlohmann::json::object();

    const std::string level = json_scalar_str(pressure, "level", "UNKNOWN");
    const std::string psi = json_scalar_str(pressure, "psi_some_avg10", "0");
    const std::string mem_used = json_scalar_str(pressure, "mem_used_pct", "0");
    const std::string governor = json_scalar_str(doc, "governor", "-");
    const std::string wcount = json_scalar_str(doc, "workload_count", "0");
    const std::string acount = json_scalar_str(doc, "active_workloads", "0");
    const std::string action = json_scalar_str(last_act, "decision", "none");

    std::string css_class = "inactive";
    if (level == "NORMAL") css_class = "normal";
    else if (level == "MODERATE") css_class = "moderate";
    else if (level == "HIGH") css_class = "high";
    else if (level == "CRITICAL") css_class = "critical";

    const std::string tooltip =
        "Titan Hardware Manager (THM) v3\n"
        "Pressure: " + level + "\n"
        "PSI (10s some): " + psi + "%\n"
        "RAM Used: " + mem_used + "%\n"
        "CPU Governor: " + governor + "\n"
        "Workloads: " + acount + " active / " + wcount + " tracked\n"
        "Last action: " + action + "\n\n"
        "Click: View THM status & scan\n"
        "Super+Alt+H: THM quick view\n"
        "Run: titan-hwm help";

    nlohmann::json out = {
        {"text", "THM " + level},
        {"class", css_class},
        {"tooltip", tooltip},
    };
    return out.dump();
}

} // namespace titan::hwm
