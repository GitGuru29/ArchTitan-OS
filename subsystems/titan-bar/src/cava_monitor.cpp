#include "titan_bar/cava_monitor.hpp"
#include "titan_bar/common.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <glob.h>
#include <string>
#include <vector>

namespace titan::bar {

namespace {

constexpr const char *kBarGlyphs[] = {
    " ",
    "\xE2\x96\x82", // ▂
    "\xE2\x96\x83", // ▃
    "\xE2\x96\x84", // ▄
    "\xE2\x96\x85", // ▅
    "\xE2\x96\x86", // ▆
    "\xE2\x96\x87", // ▇
    "\xE2\x96\x88", // █
};

} // namespace

bool has_active_audio(const char *glob_pattern) {
    glob_t g{};
    if (::glob(glob_pattern, GLOB_NOSORT, nullptr, &g) != 0) {
        ::globfree(&g);
        return false;
    }
    bool running = false;
    for (std::size_t i = 0; i < g.gl_pathc; ++i) {
        if (auto txt = read_file_raw(g.gl_pathv[i], 4096)) {
            if (txt->find("RUNNING") != std::string::npos) {
                running = true;
                break;
            }
        }
    }
    ::globfree(&g);
    return running;
}

std::string format_cava_bars(std::string_view frame_line, bool &has_sound) {
    has_sound = false;
    std::string bars;
    std::size_t pos = 0;
    while (pos <= frame_line.size()) {
        const std::size_t sep = frame_line.find(';', pos);
        const std::string_view tok = (sep == std::string_view::npos)
                                         ? frame_line.substr(pos)
                                         : frame_line.substr(pos, sep - pos);
        int val = -1;
        bool valid = false;
        for (char c : tok) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                if (!valid) {
                    val = 0;
                    valid = true;
                }
                val = val * 10 + (c - '0');
            }
        }
        if (valid) {
            if (val > 0) {
                has_sound = true;
            }
            const int idx = std::clamp(val, 0, 7);
            bars += kBarGlyphs[idx];
        }
        if (sep == std::string_view::npos) {
            break;
        }
        pos = sep + 1;
    }
    return bars;
}

std::string render_cava_playing_json(std::string_view bars, std::string_view track_title) {
    const std::string tooltip = track_title.empty()
                                    ? std::string("Audio Visualizer")
                                    : ("Now Playing:\n" + std::string(track_title));
    nlohmann::json out = {
        {"text", "\xF3\xB0\x9D\x9A  " + std::string(bars)},
        {"tooltip", tooltip},
        {"class", "playing"},
    };
    return out.dump();
}

std::string render_cava_silent_json() {
    nlohmann::json out = {
        {"text", ""},
        {"class", "silent"},
    };
    return out.dump();
}

} // namespace titan::bar

