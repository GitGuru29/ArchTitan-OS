#pragma once

#include <string>
#include <vector>

namespace titan::drivers::util {

/// Convert ASCII letters to lowercase.
std::string to_lower(std::string s);

/// Trim leading and trailing whitespace.
std::string trim(const std::string& s);

/// Normalize sysfs hex IDs such as "0x10EC\n" -> "10ec" (empty on invalid).
std::string normalize_hex4(const std::string& raw);

/// Normalize 2-byte class strings ("08\n" -> "08") or 6-hex PCI class ("0x028000" -> "028000").
std::string normalize_hex_class(const std::string& raw, size_t width);

/// Read first line or full small sysfs/config file safely without throwing.
std::string read_file_trimmed(const std::string& path);

/// Read all lines from a text file safely.
std::vector<std::string> read_lines(const std::string& path);

/// Join paths inside a target root prefix cleanly (handling root_prefix == "/").
std::string in_root(const std::string& root_prefix, const std::string& abs_path);

/// Escape a string for JSON emission.
std::string json_escape(const std::string& s);

/// Resolve running kernel release via uname(2) if override is empty.
std::string detect_kernel_release(const std::string& override_kver = "");

/// Map kernel release string (e.g. "-lts", "-zen", "-hardened") to its headers package.
std::string kernel_headers_package(const std::string& kver);

/// Resolve basename of symlink target if present.
std::string read_symlink_basename(const std::string& path);

/// Execute argv directly without shell interpolation.
struct CmdResult {
    int exit_code = -1;
    std::string output;
};

CmdResult run_argv(const std::vector<std::string>& argv);

/// Execute argv as a specific non-root user when dropping privileges for yay/makepkg.
CmdResult run_argv_as_user(const std::string& username, const std::vector<std::string>& argv);

/// Detect active desktop/sudo user suitable for running yay.
std::string detect_build_user(const std::string& root_prefix = "/");

/// True when running with effective UID 0.
bool is_root();

/// True when running inside the ArchTitan Live ISO environment.
bool is_live_iso();

}  // namespace titan::drivers::util

