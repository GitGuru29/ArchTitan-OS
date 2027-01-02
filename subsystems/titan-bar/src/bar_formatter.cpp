#include "titan_bar/bar_formatter.hpp"
#include "titan_bar/common.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

namespace titan::bar {

namespace {

constexpr const char *kPages[] = {
    "media", "power", "window", "temperature", "datetime", "battery", "gpu"
};

constexpr long long kAuroraStopDebounceMs = 2500;

constexpr const char *kAuroraIdleCss =
    "/* ArchTitan OS — Ambient RGB Aurora Liquid Glass Overlay (managed by titan-bar-daemon)\n"
    " * Idle by default; dynamically populated while MPRIS media/music is playing. */\n";

constexpr const char *kAuroraActiveCss =
    "/* ArchTitan OS — Ambient RGB Glass Aurora Overlay (ACTIVE: music playing) */\n"
    "@keyframes titan-aurora-bar {\n"
    "    0% {\n"
    "        border-color: rgba(0, 210, 255, 0.68);\n"       // tdl-allow
    "        background-color: rgba(8, 36, 56, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(0, 210, 255, 0.30);\n" // tdl-allow
    "    }\n"
    "    16.6% {\n"
    "        border-color: rgba(99, 102, 241, 0.68);\n"      // tdl-allow
    "        background-color: rgba(24, 22, 62, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(99, 102, 241, 0.30);\n" // tdl-allow
    "    }\n"
    "    33.3% {\n"
    "        border-color: rgba(192, 132, 252, 0.68);\n"     // tdl-allow
    "        background-color: rgba(42, 20, 66, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(192, 132, 252, 0.30);\n" // tdl-allow
    "    }\n"
    "    50% {\n"
    "        border-color: rgba(244, 114, 182, 0.68);\n"     // tdl-allow
    "        background-color: rgba(54, 18, 46, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(244, 114, 182, 0.30);\n" // tdl-allow
    "    }\n"
    "    66.6% {\n"
    "        border-color: rgba(251, 146, 60, 0.64);\n"      // tdl-allow
    "        background-color: rgba(52, 28, 16, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(251, 146, 60, 0.26);\n" // tdl-allow
    "    }\n"
    "    83.3% {\n"
    "        border-color: rgba(52, 211, 153, 0.68);\n"      // tdl-allow
    "        background-color: rgba(12, 46, 38, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(52, 211, 153, 0.30);\n" // tdl-allow
    "    }\n"
    "    100% {\n"
    "        border-color: rgba(0, 210, 255, 0.68);\n"       // tdl-allow
    "        background-color: rgba(8, 36, 56, 0.54);\n"    // tdl-allow
    "        box-shadow: inset 0 0 18px rgba(0, 210, 255, 0.30);\n" // tdl-allow
    "    }\n"
    "}\n\n"
    "@keyframes titan-aurora-pill {\n"
    "    0%     { border-color: rgba(0, 210, 255, 0.50); }\n"   // tdl-allow
    "    16.6%  { border-color: rgba(99, 102, 241, 0.50); }\n"  // tdl-allow
    "    33.3%  { border-color: rgba(192, 132, 252, 0.50); }\n" // tdl-allow
    "    50%    { border-color: rgba(244, 114, 182, 0.50); }\n" // tdl-allow
    "    66.6%  { border-color: rgba(251, 146, 60, 0.46); }\n"  // tdl-allow
    "    83.3%  { border-color: rgba(52, 211, 153, 0.50); }\n"  // tdl-allow
    "    100%   { border-color: rgba(0, 210, 255, 0.50); }\n"   // tdl-allow
    "}\n\n"
    "window#waybar > box {\n"
    "    animation: titan-aurora-bar 12s linear infinite;\n"
    "}\n\n"
    "#custom-titan-center,\n"
    "#audio,\n"
    "#workspaces button.active {\n"
    "    animation: titan-aurora-pill 12s linear infinite;\n"
    "}\n";

std::string lower_ascii(std::string_view s) {
    std::string out(s);
    for (char &c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

} // namespace

const char *bar_page_name(std::size_t page_idx) {
    constexpr std::size_t count = static_cast<std::size_t>(BarPage::Count);
    return kPages[page_idx % count];
}

bool is_page_hidden(const BarState &s, std::size_t page_idx) {
    const std::size_t count = static_cast<std::size_t>(BarPage::Count);
    switch (static_cast<BarPage>(page_idx % count)) {
    case BarPage::Temperature: return !s.cpu_temp.has_value();
    case BarPage::Battery: return !s.battery_pct.has_value();
    case BarPage::Gpu: return !s.gpu_temp.has_value();
    default: return false;
    }
}

void advance_bar_page(BarState &s, int delta) {
    constexpr std::size_t count = static_cast<std::size_t>(BarPage::Count);
    std::size_t idx = s.page_idx % count;
    const int step = (delta >= 0) ? 1 : -1;
    for (std::size_t i = 0; i < count; ++i) {
        idx = static_cast<std::size_t>((static_cast<int>(idx) + step + static_cast<int>(count)) %
                                       static_cast<int>(count));
        if (!is_page_hidden(s, idx)) {
            break;
        }
    }
    s.page_idx = idx;
    s.forward = (delta > 0);
    ++s.anim_token;
}

void jump_to_media_page(BarState &s) {
    s.page_idx = static_cast<std::size_t>(BarPage::Media);
    s.forward = true;
    ++s.anim_token;
}

std::string format_duration_us(std::int64_t us) {
    if (us <= 0) {
        return "0:00";
    }
    const long long secs = static_cast<long long>(us / 1000000LL);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld:%02lld", secs / 60, secs % 60);
    return std::string(buf);
}

std::string format_progress_bar(std::int64_t pos_us, std::int64_t len_us, int width) {
    if (width <= 0) {
        return {};
    }
    std::string out;
    if (len_us <= 0) {
        out.reserve(static_cast<std::size_t>(width) * 3);
        for (int i = 0; i < width; ++i) {
            out += "\xE2\x94\x80"; // ─
        }
        return out;
    }
    double r = static_cast<double>(pos_us) / static_cast<double>(len_us);
    r = std::clamp(r, 0.0, 1.0);
    const int n = static_cast<int>(r * static_cast<double>(width - 1));
    out.reserve(static_cast<std::size_t>(width) * 3);
    for (int i = 0; i < n; ++i) {
        out += "\xE2\x94\x81"; // ━
    }
    out += "\xE2\x97\x8F"; // ●
    for (int i = 0; i < width - 1 - n; ++i) {
        out += "\xE2\x94\x80"; // ─
    }
    return out;
}

std::string build_bar_text(const BarState &s, const std::tm *now_tm) {
    constexpr std::size_t count = static_cast<std::size_t>(BarPage::Count);
    switch (static_cast<BarPage>(s.page_idx % count)) {
    case BarPage::Media: {
        if (s.title.empty() || s.play_status == "Stopped") {
            return "<span alpha=\"60%\">\xF3\xB0\x9D\x9A</span>  "
                   "<span alpha=\"60%\">No media playing</span>";
        }
        const std::string title = html_escape(truncate_clean(s.title, 24));
        const std::string artist =
            s.artist.empty() ? std::string{} : html_escape(truncate_clean(s.artist, 18));
        const char *icon = (s.play_status == "Playing") ? "\xF3\xB0\x8F\xA4" : "\xF3\xB0\x90\x8A";
        const std::string pos = format_duration_us(s.position_us);
        const std::string dur = format_duration_us(s.length_us);
        const std::string bar = format_progress_bar(s.position_us, s.length_us);
        const std::string a_part =
            artist.empty() ? std::string{} : "<span alpha=\"70%\"> \xE2\x80\x94 " + artist + "</span>";
        return "<span alpha=\"85%\">\xF3\xB0\x9D\x9A</span>  "
               "<span weight=\"600\">" + title + "</span>" + a_part +
               "  <span alpha=\"45%\">\xF3\xB0\x92\xAE</span> "
               "<span alpha=\"85%\">" + std::string(icon) + "</span> "
               "<span alpha=\"55%\">\xF3\xB0\x92\xAD  " + pos + " / " + dur + "  " + bar + "</span>";
    }
    case BarPage::Power: {
        const std::string p = lower_ascii(s.power_profile);
        const char *icon = "\xF3\xB0\x8C\xAA"; // 󰌪
        const char *lbl = "Balanced";
        const char *desc = "Optimized Efficiency";
        if (p.find("perf") != std::string::npos) {
            icon = "\xF3\xB0\x93\x85"; // 󰓅
            lbl = "Performance";
            desc = "High Performance";
        } else if (p.find("saver") != std::string::npos) {
            icon = "\xF3\xB0\x9A\xA5"; // 󰚥
            lbl = "Power Saver";
            desc = "Maximum Battery";
        }
        return "<span alpha=\"65%\">" + std::string(icon) + "</span>  "
               "<span alpha=\"65%\">POWER PROFILE</span>  "
               "<span weight=\"700\">" + std::string(lbl) + "</span>"
               "  <span alpha=\"50%\">\xC2\xB7 " + std::string(desc) + "</span>";
    }
    case BarPage::Window: {
        const std::string win =
            html_escape(truncate_clean(s.active_window.empty() ? "Desktop" : s.active_window, 36));
        return "<span alpha=\"65%\">\xF3\xB0\x96\xAF</span>  "
               "<span alpha=\"65%\">WINDOW</span>  "
               "<span weight=\"600\">" + win + "</span>";
    }
    case BarPage::Temperature: {
        if (!s.cpu_temp) {
            return {};
        }
        const int t = *s.cpu_temp;
        const char *status = "Normal";
        const char *col = "";
        if (t > 80) {
            status = "High";
            col = " color=\"#f38ba8\"";
        } else if (t > 65) {
            status = "Warm";
            col = " color=\"#fab387\"";
        }
        return "<span alpha=\"65%\">\xF3\xB0\x94\x8F</span>  "
               "<span alpha=\"65%\">CPU TEMP</span>  "
               "<span weight=\"600\"" + std::string(col) + ">" + std::to_string(t) + "\xC2\xB0" "C</span>"
               "  <span alpha=\"50%\">\xC2\xB7 " + std::string(status) + "</span>";
    }
    case BarPage::DateTime: {
        std::tm local_buf{};
        const std::tm *tm_ptr = now_tm;
        if (!tm_ptr) {
            const std::time_t now = std::time(nullptr);
            ::localtime_r(&now, &local_buf);
            tm_ptr = &local_buf;
        }
        char date_buf[96]{};
        char time_buf[16]{};
        std::strftime(date_buf, sizeof(date_buf), "%A, %d %B %Y", tm_ptr);
        std::strftime(time_buf, sizeof(time_buf), "%H:%M", tm_ptr);
        return "<span alpha=\"65%\">\xF3\xB0\xB8\x97</span>  "
               "<span weight=\"600\">" + std::string(date_buf) + "</span>"
               "  <span alpha=\"40%\">\xC2\xB7</span>  "
               "<span weight=\"600\">" + std::string(time_buf) + "</span>";
    }
    case BarPage::Battery: {
        if (!s.battery_pct) {
            return {};
        }
        const int pct = *s.battery_pct;
        const char *col = "";
        if (pct < 15) {
            col = " color=\"#f38ba8\"";
        } else if (pct < 30) {
            col = " color=\"#fab387\"";
        }
        const bool charging = (s.battery_status == "Charging" || s.battery_status == "Full");
        const char *icon = charging ? "\xF3\xB0\x82\x84" : "\xF3\xB0\x81\xB9";
        return "<span alpha=\"65%\">" + std::string(icon) + "</span>  "
               "<span alpha=\"65%\">BATTERY</span>  "
               "<span weight=\"600\"" + std::string(col) + ">" + std::to_string(pct) + "%</span>"
               "  <span alpha=\"50%\">\xC2\xB7 " + html_escape(s.battery_status) + "</span>";
    }
    case BarPage::Gpu: {
        if (!s.gpu_temp) {
            return {};
        }
        const std::string model =
            s.gpu_model.empty() ? std::string("GPU") : html_escape(truncate_clean(s.gpu_model, 16));
        return "<span alpha=\"65%\">\xF3\xB0\xA2\xAE</span>  "
               "<span alpha=\"65%\">GPU</span>  "
               "<span weight=\"600\">" + std::to_string(*s.gpu_temp) + "\xC2\xB0" "C</span>"
               "  <span alpha=\"50%\">\xC2\xB7 " + model + "</span>";
    }
    default:
        return {};
    }
}

std::string build_bar_tooltip(const BarState &s) {
    constexpr std::size_t count = static_cast<std::size_t>(BarPage::Count);
    switch (static_cast<BarPage>(s.page_idx % count)) {
    case BarPage::Media:
        if (!s.title.empty()) {
            return s.player_name + ": " + s.artist + " \xE2\x80\x94 " + s.title + "\n" + s.album;
        }
        return {};
    case BarPage::Power:
        return "Power Profile: " + s.power_profile;
    case BarPage::Window:
        return "Active Window: " + s.active_window;
    case BarPage::Temperature:
        if (s.cpu_temp) {
            return "CPU Temperature: " + std::to_string(*s.cpu_temp) + "\xC2\xB0" "C";
        }
        return {};
    case BarPage::Battery:
        if (s.battery_pct) {
            return "Battery: " + std::to_string(*s.battery_pct) + "% (" + s.battery_status + ")";
        }
        return {};
    case BarPage::Gpu:
        if (s.gpu_temp) {
            return "GPU: " + std::to_string(*s.gpu_temp) + "\xC2\xB0" "C (" + s.gpu_model + ")";
        }
        return {};
    default:
        return {};
    }
}

std::string render_bar_json(const BarState &s, const std::tm *now_tm) {
    const int token = ((s.anim_token % 2) + 2) % 2;
    const std::string css_class =
        std::string(token == 0 ? "a" : "b") + "-" + (s.forward ? "fwd" : "rev");

    nlohmann::json out = {
        {"text", build_bar_text(s, now_tm)},
        {"tooltip", build_bar_tooltip(s)},
        {"class", css_class},
        {"alt", bar_page_name(s.page_idx)},
    };
    return out.dump();
}

WaybarAuroraController::WaybarAuroraController() {
    const std::string cfg = config_dir();
    m_waybar_dir = cfg + "/waybar";
    m_style_css = m_waybar_dir + "/style.css";
    m_aurora_css = m_waybar_dir + "/music-aurora.css";
    m_appearance_json = cfg + "/archtitan/appearance.json";
    m_disable_file = cfg + "/archtitan/no-waybar-rgb";
}

bool WaybarAuroraController::enabled() const {
    if (::access(m_disable_file.c_str(), F_OK) == 0) {
        return false;
    }
    if (auto raw = read_file_raw(m_appearance_json, 65536)) {
        try {
            const auto j = nlohmann::json::parse(*raw);
            if (j.is_object() && j.contains("waybarMusicRgb") && j["waybarMusicRgb"].is_boolean()) {
                if (!j["waybarMusicRgb"].get<bool>()) {
                    return false;
                }
            }
        } catch (...) {
        }
    }
    return true;
}

void WaybarAuroraController::apply(bool active, bool force) {
    if (!force && m_active.has_value() && *m_active == active) {
        return;
    }
    struct stat st {};
    if (::stat(m_waybar_dir.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
        m_active = active;
        return;
    }
    const char *content = active ? kAuroraActiveCss : kAuroraIdleCss;
    if (atomic_write_text(m_aurora_css, content)) {
        // Trigger Waybar's inotify IN_CLOSE_WRITE reload_style_on_change without modifying style.css.
        struct stat sst {};
        if (::stat(m_style_css.c_str(), &sst) == 0 && S_ISREG(sst.st_mode)) {
            const int fd = ::open(m_style_css.c_str(), O_WRONLY | O_APPEND | O_CLOEXEC);
            if (fd >= 0) {
                ::close(fd);
            }
            ::utime(m_style_css.c_str(), nullptr);
        }
        m_active = active;
    }
}

void WaybarAuroraController::update(bool is_playing, long long now_ms) {
    const bool want_active = is_playing && enabled();
    if (want_active) {
        m_last_playing_ms = now_ms;
        apply(true, false);
    } else if (!m_active.has_value()) {
        apply(false, false);
    } else if (*m_active && (now_ms - m_last_playing_ms) >= kAuroraStopDebounceMs) {
        apply(false, false);
    }
}

} // namespace titan::bar

