#include "titan_bar/git_hud.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <dirent.h>
#include <iostream>
#include <queue>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_set>

namespace titan::bar {

namespace {

std::string lower_ascii(std::string_view s) {
    std::string out(s);
    for (char &c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

bool contains_any(std::string_view haystack, std::initializer_list<const char *> needles) {
    for (const char *n : needles) {
        if (haystack.find(n) != std::string_view::npos) {
            return true;
        }
    }
    return false;
}

bool has_extension(std::string_view token, std::initializer_list<const char *> exts) {
    for (const char *ext : exts) {
        const std::size_t elen = std::char_traits<char>::length(ext);
        if (token.size() > elen &&
            token.compare(token.size() - elen, elen, ext) == 0) {
            return true;
        }
    }
    return false;
}

std::string trim_line(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) {
        s.pop_back();
    }
    const auto first = s.find_first_not_of(" \t\r\n");
    return (first == std::string::npos) ? std::string{} : s.substr(first);
}

std::string read_proc_cwd(int pid) {
    const std::string link = "/proc/" + std::to_string(pid) + "/cwd";
    char buf[4096];
    const ssize_t n = ::readlink(link.c_str(), buf, sizeof(buf) - 1);
    if (n <= 0) {
        return {};
    }
    buf[n] = '\0';
    struct stat st {};
    if (::stat(buf, &st) == 0 && S_ISDIR(st.st_mode)) {
        return std::string(buf);
    }
    return {};
}

std::vector<int> read_proc_children(int pid) {
    std::vector<int> kids;
    const std::string task_dir = "/proc/" + std::to_string(pid) + "/task";
    DIR *dir = ::opendir(task_dir.c_str());
    if (dir) {
        while (struct dirent *ent = ::readdir(dir)) {
            if (!std::isdigit(static_cast<unsigned char>(ent->d_name[0]))) {
                continue;
            }
            const std::string ch_path = task_dir + "/" + ent->d_name + "/children";
            if (auto txt = read_file_raw(ch_path, 32768)) {
                std::istringstream iss(*txt);
                int cpid = 0;
                while (iss >> cpid) {
                    if (cpid > 0) {
                        kids.push_back(cpid);
                    }
                }
            }
        }
        ::closedir(dir);
    }
    if (!kids.empty()) {
        return kids;
    }

    // Fallback scan of /proc/*/stat PPID when /proc/<pid>/task/*/children is unavailable.
    DIR *proc = ::opendir("/proc");
    if (!proc) {
        return kids;
    }
    while (struct dirent *ent = ::readdir(proc)) {
        if (!std::isdigit(static_cast<unsigned char>(ent->d_name[0]))) {
            continue;
        }
        const int cpid = std::atoi(ent->d_name);
        if (cpid <= 0 || cpid == pid) {
            continue;
        }
        if (auto stat_txt = read_file_raw("/proc/" + std::string(ent->d_name) + "/stat", 512)) {
            const auto rparen = stat_txt->rfind(')');
            if (rparen != std::string::npos && rparen + 2 < stat_txt->size()) {
                std::istringstream iss(stat_txt->substr(rparen + 2));
                char st = 0;
                int ppid = 0;
                if ((iss >> st >> ppid) && ppid == pid) {
                    kids.push_back(cpid);
                }
            }
        }
    }
    ::closedir(proc);
    return kids;
}

std::string normalize_remote_url(std::string url) {
    url = trim_line(std::move(url));
    if (url.rfind("git@", 0) == 0) {
        const auto colon = url.find(':');
        if (colon != std::string::npos && colon > 4) {
            const std::string host = url.substr(4, colon - 4);
            std::string path = url.substr(colon + 1);
            if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".git") == 0) {
                path.erase(path.size() - 4);
            }
            return "https://" + host + "/" + path;
        }
    } else if (url.size() >= 4 && url.compare(url.size() - 4, 4, ".git") == 0) {
        url.erase(url.size() - 4);
    }
    return url;
}

} // namespace

AppContext detect_language_from_title(std::string_view title) {
    struct ExtRule {
        std::initializer_list<const char *> exts;
        const char *icon;
        const char *lang;
    };
    static const ExtRule kRules[] = {
        {{".cpp", ".cxx", ".cc", ".c", ".h", ".hpp"}, "\xF3\xB0\x99\xB2", "C++"},
        {{".py"}, "\xF3\xB0\x8C\xA0", "Python"},
        {{".rs"}, "\xF3\xB1\x98\x97", "Rust"},
        {{".qml"}, "\xF3\xB0\x86\xA7", "QML"},
        {{".ts", ".tsx"}, "\xF3\xB0\x9B\xA6", "TS"},
        {{".js", ".jsx"}, "\xF3\xB0\x8C\x9E", "JS"},
        {{".sh", ".bash", ".zsh"}, "\xF3\xB1\x86\x83", "Shell"},
        {{".html", ".css", ".scss"}, "\xF3\xB0\x8C\x9D", "Web"},
        {{".go"}, "\xF3\xB0\x9F\x93", "Go"},
        {{".lua"}, "\xF3\xB0\xA2\xB1", "Lua"},
        {{".md"}, "\xF3\xB0\x8D\x94", "MD"},
        {{".json", ".toml", ".yaml", ".yml"}, "\xF3\xB0\x92\x93", "Config"},
    };

    std::istringstream iss{std::string(title)};
    std::string tok;
    while (iss >> tok) {
        while (!tok.empty() && std::string_view("[](),:\"'").find(tok.front()) != std::string_view::npos) {
            tok.erase(tok.begin());
        }
        while (!tok.empty() && std::string_view("[](),:\"'").find(tok.back()) != std::string_view::npos) {
            tok.pop_back();
        }
        const std::string low = lower_ascii(tok);
        for (const auto &rule : kRules) {
            if (has_extension(low, rule.exts)) {
                return {rule.icon, rule.lang};
            }
        }
    }
    return {};
}

AppContext detect_app_context(std::string_view win_class, std::string_view title) {
    if (auto ctx = detect_language_from_title(title); !ctx.icon.empty()) {
        return ctx;
    }
    const std::string w_class = lower_ascii(win_class);
    const std::string title_l = lower_ascii(title);

    if (contains_any(w_class, {"kitty", "alacritty", "terminal", "foot", "konsole"})) {
        if (contains_any(title_l, {"nvim", "vim"})) {
            return {"\xEE\x98\xAB", "Neovim"};
        }
        return {"\xF3\xB1\x86\x83", "Term"};
    }
    if (contains_any(w_class, {"code", "antigravity", "cursor", "sublime", "kate"})) {
        return {"\xF3\xB0\xA8\x9E", "IDE"};
    }
    return {};
}

std::string find_git_root(const std::string &path) {
    if (path.empty()) {
        return {};
    }
    char resolved[4096];
    std::string curr = path;
    if (::realpath(path.c_str(), resolved)) {
        curr = resolved;
    }
    while (!curr.empty() && curr != "/") {
        const std::string git_entry = curr + "/.git";
        if (::access(git_entry.c_str(), F_OK) == 0) {
            return curr;
        }
        const auto slash = curr.rfind('/');
        if (slash == std::string::npos || slash == 0) {
            break;
        }
        curr.erase(slash);
    }
    return {};
}

std::string find_repo_from_pid(int pid) {
    if (pid <= 0) {
        return {};
    }
    std::vector<int> search_pids{pid};
    std::unordered_set<int> visited{pid};

    const auto children = read_proc_children(pid);
    for (int c : children) {
        if (visited.insert(c).second) {
            search_pids.push_back(c);
        }
        const auto grand = read_proc_children(c);
        for (int gc : grand) {
            if (visited.insert(gc).second) {
                search_pids.push_back(gc);
            }
        }
    }

    for (int p : search_pids) {
        const std::string cwd = read_proc_cwd(p);
        if (!cwd.empty()) {
            const std::string repo = find_git_root(cwd);
            if (!repo.empty()) {
                return repo;
            }
        }
    }
    return {};
}

std::string check_title_for_workspace(std::string_view title) {
    const std::string h = home_dir();
    const std::vector<std::string> roots = {
        h, h + "/projects", h + "/dev", h + "/src",
    };

    std::size_t pos = 0;
    while (pos <= title.size()) {
        const std::size_t sep = title.find(" - ", pos);
        std::string_view seg = (sep == std::string_view::npos)
                                   ? title.substr(pos)
                                   : title.substr(pos, sep - pos);
        const std::string part = trim_line(std::string(seg));
        if (!part.empty()) {
            for (const auto &r : roots) {
                const std::string candidate = r + "/" + part;
                struct stat st {};
                if (::stat(candidate.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
                    const std::string repo = find_git_root(candidate);
                    if (!repo.empty()) {
                        return repo;
                    }
                }
            }
        }
        if (sep == std::string_view::npos) {
            break;
        }
        pos = sep + 3;
    }
    return {};
}

static std::string query_remote_url(
    const std::string &repo_path,
    std::unordered_map<std::string, std::string> *cache) {
    if (cache) {
        if (auto it = cache->find(repo_path); it != cache->end()) {
            return it->second;
        }
    }
    const auto r = exec_capture(
        {"git", "-C", repo_path, "remote", "get-url", "origin"}, 300);
    std::string url;
    if (r.exit_code == 0) {
        url = normalize_remote_url(r.stdout_text);
    }
    if (cache) {
        (*cache)[repo_path] = url;
    }
    return url;
}

std::optional<GitInfo> query_git_info(
    const std::string &repo_path,
    std::unordered_map<std::string, std::string> *remote_cache) {
    struct stat st {};
    if (repo_path.empty() || ::stat(repo_path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
        return std::nullopt;
    }

    GitInfo info;
    info.path = repo_path;
    const auto slash = repo_path.rfind('/');
    info.repo = (slash == std::string::npos) ? repo_path : repo_path.substr(slash + 1);

    auto br = exec_capture({"git", "-C", repo_path, "symbolic-ref", "--short", "HEAD"}, 300);
    if (br.exit_code == 0 && !trim_line(br.stdout_text).empty()) {
        info.branch = trim_line(br.stdout_text);
    } else {
        auto rev = exec_capture({"git", "-C", repo_path, "rev-parse", "--short", "HEAD"}, 300);
        info.branch = (rev.exit_code == 0 && !trim_line(rev.stdout_text).empty())
                          ? trim_line(rev.stdout_text)
                          : "HEAD";
    }

    auto ab = exec_capture(
        {"git", "-C", repo_path, "rev-list", "--left-right", "--count", "HEAD...@{u}"}, 300);
    if (ab.exit_code == 0) {
        std::istringstream iss(ab.stdout_text);
        int a = 0;
        int b = 0;
        if (iss >> a >> b) {
            info.ahead = a;
            info.behind = b;
        }
    }

    auto st_res = exec_capture({"git", "-C", repo_path, "status", "--porcelain=v1"}, 400);
    if (st_res.exit_code == 0) {
        std::istringstream iss(st_res.stdout_text);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.size() < 2) {
                continue;
            }
            const char x = line[0];
            const char y = line[1];
            if (std::string_view("MADRC").find(x) != std::string_view::npos) {
                ++info.staged;
            }
            if (std::string_view("MD").find(y) != std::string_view::npos) {
                ++info.modified;
            }
            if (x == '?' && y == '?') {
                ++info.untracked;
            }
            if (std::string_view("UAD").find(x) != std::string_view::npos &&
                std::string_view("UAD").find(y) != std::string_view::npos) {
                ++info.conflicts;
            }
        }
    }

    auto log_res = exec_capture({"git", "-C", repo_path, "log", "-1", "--format=%h %s"}, 300);
    if (log_res.exit_code == 0) {
        info.last_commit = trim_line(log_res.stdout_text);
    }

    info.remote_url = query_remote_url(repo_path, remote_cache);
    return info;
}

std::string git_hud_state_path() {
    return runtime_dir() + "/titan-git-hud-" + std::to_string(::getuid()) + ".json";
}

bool save_git_hud_state(const std::string &state_path, const GitInfo &info) {
    if (info.path.empty()) {
        return false;
    }
    nlohmann::json j = {
        {"repo", info.repo},
        {"path", info.path},
        {"branch", info.branch},
        {"ahead", info.ahead},
        {"behind", info.behind},
        {"staged", info.staged},
        {"modified", info.modified},
        {"untracked", info.untracked},
        {"conflicts", info.conflicts},
        {"last_commit", info.last_commit},
        {"remote_url", info.remote_url},
    };
    return atomic_write_text(state_path, j.dump());
}

std::optional<GitInfo> load_git_hud_state(const std::string &state_path) {
    auto raw = read_file_raw(state_path, 65536);
    if (!raw) {
        return std::nullopt;
    }
    try {
        const auto j = nlohmann::json::parse(*raw);
        if (!j.is_object()) {
            return std::nullopt;
        }
        GitInfo info;
        info.repo = j.value("repo", "");
        info.path = j.value("path", "");
        info.branch = j.value("branch", "main");
        info.ahead = j.value("ahead", 0);
        info.behind = j.value("behind", 0);
        info.staged = j.value("staged", 0);
        info.modified = j.value("modified", 0);
        info.untracked = j.value("untracked", 0);
        info.conflicts = j.value("conflicts", 0);
        info.last_commit = j.value("last_commit", "");
        info.remote_url = j.value("remote_url", "");
        return info;
    } catch (...) {
        return std::nullopt;
    }
}

std::string format_git_hud_json(const std::optional<GitInfo> &info, const AppContext &ctx) {
    if (!info) {
        nlohmann::json collapsed = {
            {"text", ""},
            {"alt", ""},
            {"tooltip", ""},
            {"class", {"git-hud", "collapsed"}},
        };
        return collapsed.dump();
    }

    std::vector<std::string> badges;
    if (info->staged > 0) badges.push_back("+" + std::to_string(info->staged));
    if (info->modified > 0) badges.push_back("*" + std::to_string(info->modified));
    if (info->untracked > 0) badges.push_back("?" + std::to_string(info->untracked));
    if (info->ahead > 0) badges.push_back("\xE2\x87\xA1" + std::to_string(info->ahead));
    if (info->behind > 0) badges.push_back("\xE2\x87\xA3" + std::to_string(info->behind));

    std::string badge_str;
    for (std::size_t i = 0; i < badges.size(); ++i) {
        if (i > 0) badge_str.push_back(' ');
        badge_str += badges[i];
    }

    std::vector<std::string> classes = {"git-hud", "active"};
    if (info->conflicts > 0) {
        classes.emplace_back("conflict");
    } else if (info->staged > 0) {
        classes.emplace_back("staged");
    } else if (info->modified > 0) {
        classes.emplace_back("dirty");
    } else if (info->ahead > 0 || info->behind > 0) {
        classes.emplace_back("diverged");
    } else {
        classes.emplace_back("clean");
    }

    std::string clean_branch;
    clean_branch.reserve(info->branch.size());
    for (char c : info->branch) {
        clean_branch.push_back((c == '\n' || c == '\r') ? ' ' : c);
    }
    const std::string branch_safe = html_escape(clean_branch);
    const std::string prefix = (!ctx.icon.empty() && !ctx.lang.empty())
                                   ? (ctx.icon + " " + ctx.lang + " \xC2\xB7 ")
                                   : std::string{};
    std::string text = prefix + "\xF3\xB0\x8A\xA2 " + branch_safe;
    if (!badge_str.empty()) {
        text += "  " + badge_str;
    }

    std::vector<std::string> tt;
    tt.push_back(
        "<b><span color='#94e2d5'>" + html_escape(info->repo) +
        "</span></b> \xC2\xB7 <span color='#00d2ff'>\xF3\xB0\x8A\xA2 " +
        html_escape(info->branch) + "</span>");
    tt.push_back("<span alpha='65%'>" + html_escape(info->path) + "</span>");
    tt.emplace_back();
    if (!info->last_commit.empty()) {
        tt.push_back("<b>Commit:</b> " + html_escape(info->last_commit));
    }

    std::vector<std::string> status_parts;
    if (info->staged > 0) {
        status_parts.push_back("<span color='#a6e3a1'>+" + std::to_string(info->staged) + " staged</span>");
    }
    if (info->modified > 0) {
        status_parts.push_back("<span color='#f9e2af'>*" + std::to_string(info->modified) + " modified</span>");
    }
    if (info->untracked > 0) {
        status_parts.push_back("<span color='#cba6f7'>?" + std::to_string(info->untracked) + " untracked</span>");
    }
    if (status_parts.empty()) {
        status_parts.emplace_back("<span color='#94e2d5'>\xE2\x9C\x93 Working tree clean</span>");
    }

    std::string joined_status;
    for (std::size_t i = 0; i < status_parts.size(); ++i) {
        if (i > 0) joined_status += " \xC2\xB7 ";
        joined_status += status_parts[i];
    }
    tt.push_back(joined_status);

    if (info->ahead > 0 || info->behind > 0) {
        tt.push_back(
            "<b>Remote:</b> \xE2\x87\xA1" + std::to_string(info->ahead) +
            " ahead, \xE2\x87\xA3" + std::to_string(info->behind) + " behind");
    } else if (!info->remote_url.empty()) {
        tt.emplace_back("<b>Remote:</b> <span color='#89b4fa'>Up to date with origin</span>");
    }
    tt.emplace_back();
    tt.emplace_back("<span alpha='60%'>Click: lazygit \xC2\xB7 Right-click: Open remote \xC2\xB7 Middle-click: Copy branch</span>");

    std::string tooltip;
    for (std::size_t i = 0; i < tt.size(); ++i) {
        if (i > 0) tooltip.push_back('\n');
        tooltip += tt[i];
    }

    nlohmann::json out = {
        {"text", text},
        {"alt", info->branch},
        {"tooltip", tooltip},
        {"class", classes},
    };
    return out.dump();
}

int run_git_hud_action(std::string_view action) {
    const std::string sp = git_hud_state_path();
    auto state = load_git_hud_state(sp);

    if (!state || state->path.empty()) {
        const auto win = query_hyprland_active_window();
        std::string repo = find_repo_from_pid(win.pid);
        if (repo.empty() && !win.title.empty()) {
            repo = check_title_for_workspace(win.title);
        }
        if (repo.empty()) {
            char cwd[4096];
            if (::getcwd(cwd, sizeof(cwd))) {
                repo = find_git_root(cwd);
            }
        }
        if (!repo.empty()) {
            state = query_git_info(repo);
        }
    }

    if (!state || state->path.empty()) {
        exec_capture({"notify-send", "-i", "dialog-warning", "Git HUD", "No active Git repository detected."}, 1500);
        return 0;
    }

    const std::string &path = state->path;
    const std::string branch = state->branch.empty() ? "main" : state->branch;
    std::string remote = state->remote_url;
    if (remote.empty()) {
        remote = query_remote_url(path, nullptr);
    }

    if (action == "terminal") {
        if (command_exists("lazygit")) {
            spawn_detached({"kitty", "--directory", path, "-e", "lazygit"});
        } else {
            spawn_detached({"kitty", "--directory", path, "--hold", "-e", "git", "status"});
        }
    } else if (action == "remote") {
        if (!remote.empty()) {
            spawn_detached({"xdg-open", remote});
            exec_capture({"notify-send", "-i", "git", "Git HUD", "Opening repository:\n" + remote}, 1500);
        } else {
            exec_capture(
                {"notify-send", "-i", "dialog-warning", "Git HUD", "No remote tracking URL found for this repository."},
                1500);
        }
    } else if (action == "copy") {
        bool copied = false;
        if (command_exists("wl-copy")) {
            const auto r = exec_capture({"wl-copy", branch}, 1000);
            copied = (r.exit_code == 0);
        }
        if (!copied && command_exists("xclip")) {
            exec_capture({"xclip", "-selection", "clipboard"}, 1000, branch);
        }
        exec_capture(
            {"notify-send", "-i", "vcs-branch", "Git HUD", "Branch '" + branch + "' copied to clipboard."},
            1500);
    } else if (action == "status") {
        nlohmann::json j = {
            {"repo", state->repo},
            {"path", state->path},
            {"branch", state->branch},
            {"ahead", state->ahead},
            {"behind", state->behind},
            {"staged", state->staged},
            {"modified", state->modified},
            {"untracked", state->untracked},
            {"conflicts", state->conflicts},
            {"last_commit", state->last_commit},
            {"remote_url", state->remote_url},
        };
        std::cout << j.dump(2) << '\n';
    }
    return 0;
}

} // namespace titan::bar

