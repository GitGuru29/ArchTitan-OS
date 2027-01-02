#pragma once

#include <string>
#include <string_view>

namespace titan::bar {

/// Check whether any ALSA playback PCM substream reports RUNNING.
bool has_active_audio(const char *glob_pattern = "/proc/asound/card*/pcm*p/sub*/status");

/// Parse cava ASCII frame (`0;2;5;...`) and return UTF-8 equalizer bars; sets `has_sound`.
std::string format_cava_bars(std::string_view frame_line, bool &has_sound);

/// Build Waybar JSON output when cava equalizer is visible.
std::string render_cava_playing_json(std::string_view bars, std::string_view track_title);

/// Build Waybar JSON output when cava equalizer is silent/collapsed.
std::string render_cava_silent_json();

} // namespace titan::bar

