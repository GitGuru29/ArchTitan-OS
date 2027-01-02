#pragma once

#include <string>

namespace titan::hwm {

/// Parse THM v3 telemetry JSON at `telemetry_path` and render single-line Waybar JSON.
std::string render_hwm_waybar_json(const std::string &telemetry_path);

} // namespace titan::hwm
