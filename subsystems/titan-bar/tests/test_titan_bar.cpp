#include "titan_bar/bar_formatter.hpp"
#include "titan_bar/cava_monitor.hpp"
#include "titan_bar/common.hpp"
#include "titan_bar/git_hud.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <unordered_map>

namespace fs = std::filesystem;
using namespace titan::bar;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "FAIL at line " << __LINE__ << ": " << #cond << "\n";                     \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (0)

namespace {

void test_common_escaping_and_utf8_truncation() {
    CHECK(html_escape("Tom & Jerry <dev>") == "Tom &amp; Jerry &lt;dev&gt;");
    CHECK(truncate_clean("  hello\n   world  ", 20) == "hello world");
    // Multi-byte UTF-8 glyphs must never be sliced mid-codepoint.
    const std::string s = "ArchTitan \xE2\x80\x94 C++20";
    const std::string trunc = truncate_clean(s, 11);
    CHECK(trunc == "ArchTitan \xE2\x80\x94\xE2\x80\xA6");
}

void test_bar_formatter_pages_and_sensors() {
    BarState s;
    CHECK(std::string(bar_page_name(s.page_idx)) == "media");
    CHECK(is_page_hidden(s, static_cast<std::size_t>(BarPage::Temperature)));
    CHECK(is_page_hidden(s, static_cast<std::size_t>(BarPage::Battery)));
    CHECK(is_page_hidden(s, static_cast<std::size_t>(BarPage::Gpu)));

    s.title = "Track <One>";
    s.artist = "Artist & Band";
    s.play_status = "Playing";
    s.position_us = 65000000;
    s.length_us = 130000000;
    CHECK(format_duration_us(s.position_us) == "1:05");
    CHECK(format_duration_us(s.length_us) == "2:10");

    const std::string media_json = render_bar_json(s);
    const auto parsed = nlohmann::json::parse(media_json);
    CHECK(parsed["alt"] == "media");
    CHECK(parsed["class"] == "a-fwd");
    CHECK(parsed["text"].get<std::string>().find("Track &lt;One&gt;") != std::string::npos);

    // Advance from Media -> Power -> Window -> (skip Temp) -> DateTime -> (skip Batt, Gpu) -> Media
    advance_bar_page(s, 1);
    CHECK(std::string(bar_page_name(s.page_idx)) == "power");
    CHECK(nlohmann::json::parse(render_bar_json(s))["class"] == "b-fwd");

    s.power_profile = "performance";
    CHECK(build_bar_text(s).find("Performance") != std::string::npos);

    advance_bar_page(s, 1);
    CHECK(std::string(bar_page_name(s.page_idx)) == "window");

    advance_bar_page(s, 1);
    CHECK(std::string(bar_page_name(s.page_idx)) == "datetime");

    std::tm fixed_tm{};
    fixed_tm.tm_year = 127;
    fixed_tm.tm_mon = 0;
    fixed_tm.tm_mday = 2;
    fixed_tm.tm_wday = 6;
    fixed_tm.tm_hour = 19;
    fixed_tm.tm_min = 45;
    CHECK(build_bar_text(s, &fixed_tm).find("19:45") != std::string::npos);

    // Enable temp sensor and cycle backwards from DateTime -> Temperature
    s.cpu_temp = 82;
    advance_bar_page(s, -1);
    CHECK(std::string(bar_page_name(s.page_idx)) == "temperature");
    CHECK(build_bar_text(s).find("#f38ba8") != std::string::npos);
    CHECK(nlohmann::json::parse(render_bar_json(s))["class"] == "a-rev");

    jump_to_media_page(s);
    CHECK(std::string(bar_page_name(s.page_idx)) == "media");
}

void test_git_hud_context_and_real_repo() {
    auto ctx1 = detect_app_context("kitty", "nvim src/main.cpp");
    CHECK(ctx1.lang == "C++");

    auto ctx2 = detect_app_context("kitty", "zsh");
    CHECK(ctx2.lang == "Term");

    auto ctx3 = detect_app_context("code", "Dashboard");
    CHECK(ctx3.lang == "IDE");

    const fs::path tmp = fs::temp_directory_path() / ("titan-bar-test-" + std::to_string(::getpid()));
    fs::remove_all(tmp);
    fs::create_directories(tmp / "nested");

    CHECK(exec_capture({"git", "-C", tmp.string(), "init", "-q"}, 2000).exit_code == 0);
    CHECK(exec_capture({"git", "-C", tmp.string(), "config", "user.email", "test@archtitan.local"}, 2000).exit_code == 0);
    CHECK(exec_capture({"git", "-C", tmp.string(), "config", "user.name", "ArchTitan"}, 2000).exit_code == 0);
    {
        std::ofstream f(tmp / "README.md");
        f << "hello\n";
    }
    CHECK(exec_capture({"git", "-C", tmp.string(), "add", "README.md"}, 2000).exit_code == 0);
    CHECK(exec_capture({"git", "-C", tmp.string(), "commit", "-q", "-m", "init commit"}, 2000).exit_code == 0);
    {
        std::ofstream f(tmp / "untracked.txt");
        f << "u\n";
    }

    CHECK(find_git_root((tmp / "nested").string()) == tmp.string());

    std::unordered_map<std::string, std::string> cache;
    const auto info = query_git_info(tmp.string(), &cache);
    CHECK(info.has_value());
    CHECK(info->untracked == 1);
    CHECK(info->last_commit.find("init commit") != std::string::npos);

    const std::string hud_json_raw = format_git_hud_json(info, ctx1);
    const auto hud_json = nlohmann::json::parse(hud_json_raw);
    CHECK(hud_json["text"].get<std::string>().find("?1") != std::string::npos);
    CHECK(hud_json["tooltip"].get<std::string>().find("init commit") != std::string::npos);

    const std::string collapsed = format_git_hud_json(std::nullopt, {});
    CHECK(nlohmann::json::parse(collapsed)["class"][1] == "collapsed");

    fs::remove_all(tmp);
}

void test_cava_formatting() {
    bool sound = false;
    const std::string quiet = format_cava_bars("0;0;0;0;0;0;0;0;", sound);
    CHECK(!sound);
    CHECK(quiet == "        ");

    const std::string loud = format_cava_bars("0;1;7;9;", sound);
    CHECK(sound);
    CHECK(!loud.empty());

    const auto p = nlohmann::json::parse(render_cava_playing_json(loud, "Track \xE2\x80\x94 Artist"));
    CHECK(p["class"] == "playing");
    CHECK(p["tooltip"].get<std::string>().find("Track") != std::string::npos);

    const auto s = nlohmann::json::parse(render_cava_silent_json());
    CHECK(s["class"] == "silent");
    CHECK(s["text"] == "");
}

} // namespace

int main() {
    test_common_escaping_and_utf8_truncation();
    test_bar_formatter_pages_and_sensors();
    test_git_hud_context_and_real_repo();
    test_cava_formatting();
    std::cout << "All titan-bar C++ unit tests passed.\n";
    return 0;
}
