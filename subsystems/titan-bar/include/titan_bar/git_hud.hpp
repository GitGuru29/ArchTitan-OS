#pragma once

#include "titan_bar/common.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace titan::bar {

struct GitInfo {
    std::string repo;
    std::string path;
    std::string branch;
    int ahead{0};
    int behind{0};
    int staged{0};
    int modified{0};
    int untracked{0};
    int conflicts{0};
    std::string last_commit;
    std::string remote_url;
};

struct AppContext {
    std::string icon;
    std::string lang;
};

/// Detect language glyph + label from window title tokens (e.g. `main.cpp` -> `C++`).
AppContext detect_language_from_title(std::string_view title);

/// Detect editor/terminal/language context from Hyprland window class and title.
AppContext detect_app_context(std::string_view win_class, std::string_view title);

/// Walk parent directories of `path` to locate `.git`. Returns empty string if none.
std::string find_git_root(const std::string &path);

/// Resolve a git repo root directly from `/proc/<pid>/cwd` and descendant processes (zero `pgrep`).
std::string find_repo_from_pid(int pid);

/// Inspect ` - ` separated window title fragments against standard workspace dirs (`~`, `~/projects`, `~/dev`, `~/src`).
std::string check_title_for_workspace(std::string_view title);

/// Collect git status, branch, ahead/behind, last commit, and cached remote URL for `repo_path`.
std::optional<GitInfo> query_git_info(
    const std::string &repo_path,
    std::unordered_map<std::string, std::string> *remote_cache = nullptr);

/// State file path `$XDG_RUNTIME_DIR/titan-git-hud-<uid>.json`.
std::string git_hud_state_path();

bool save_git_hud_state(const std::string &state_path, const GitInfo &info);
std::optional<GitInfo> load_git_hud_state(const std::string &state_path);

/// Render Waybar JSON string `{text, alt, tooltip, class}` for `info` (or collapsed if nullopt).
std::string format_git_hud_json(const std::optional<GitInfo> &info, const AppContext &ctx);

/// Handle `--action terminal|remote|copy|status` CLI invocation.
int run_git_hud_action(std::string_view action);

} // namespace titan::bar

