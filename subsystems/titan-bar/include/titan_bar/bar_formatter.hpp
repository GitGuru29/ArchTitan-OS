#pragma once

#include <cstdint>
#include <ctime>
#include <optional>
#include <string>

namespace titan::bar {

enum class BarPage : std::size_t {
    Media = 0,
    Power = 1,
    Window = 2,
    Temperature = 3,
    DateTime = 4,
    Battery = 5,
    Gpu = 6,
    Count = 7
};

struct BarState {
    std::size_t page_idx{0};
    bool forward{true};
    int anim_token{0};

    // MPRIS
    std::string title;
    std::string artist;
    std::string album;
    std::int64_t position_us{0};
    std::int64_t length_us{0};
    std::string play_status{"Stopped"};
    std::string player_name;

    // System telemetry
    std::string power_profile{"balanced"};
    std::string active_window{"Desktop"};
    std::string active_app;
    std::optional<int> cpu_temp;
    std::optional<int> battery_pct;
    std::string battery_status{"Unknown"};
    std::optional<int> gpu_temp;
    std::string gpu_model;
};

/// Return the Waybar `alt` string name for `page_idx`.
const char *bar_page_name(std::size_t page_idx);

/// True when `page_idx` has no backing hardware sensor and should be skipped during rotation.
bool is_page_hidden(const BarState &s, std::size_t page_idx);

/// Advance `page_idx` by `+1` or `-1` skipping hidden pages, updating `forward` and `anim_token`.
void advance_bar_page(BarState &s, int delta);

/// Jump straight to the `media` page (`SUPER+M` / `SIGRTMIN`).
void jump_to_media_page(BarState &s);

/// Format microseconds as `M:SS`.
std::string format_duration_us(std::int64_t us);

/// Render ASCII progress bar matching Python `_progress_bar`.
std::string format_progress_bar(std::int64_t pos_us, std::int64_t len_us, int width = 14);

/// Build Waybar Pango text for the active page (supply `now_tm` optionally for deterministic tests).
std::string build_bar_text(const BarState &s, const std::tm *now_tm = nullptr);

/// Build Waybar tooltip for the active page.
std::string build_bar_tooltip(const BarState &s);

/// Serialize complete single-line Waybar JSON payload `{text, tooltip, class, alt}`.
std::string render_bar_json(const BarState &s, const std::tm *now_tm = nullptr);

/// Manage `~/.config/waybar/music-aurora.css` and touch `style.css` only on transition.
class WaybarAuroraController {
public:
    WaybarAuroraController();

    /// Update aurora CSS respecting `~/.config/archtitan/no-waybar-rgb` & `appearance.json` and 2.5 s stop debounce.
    void update(bool is_playing, long long now_ms);

    /// Explicitly apply active or idle aurora CSS (e.g. startup or clean shutdown).
    void apply(bool active, bool force = false);

private:
    bool enabled() const;

    std::string m_waybar_dir;
    std::string m_style_css;
    std::string m_aurora_css;
    std::string m_appearance_json;
    std::string m_disable_file;
    std::optional<bool> m_active;
    long long m_last_playing_ms{0};
};

} // namespace titan::bar

