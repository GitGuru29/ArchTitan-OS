#include "titan_hwm/hwm_waybar.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "FAIL at line " << __LINE__ << ": " << #cond << "\n";                     \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (0)

int main() {
    const fs::path tmp = fs::temp_directory_path() / ("thm-test-" + std::to_string(::getpid()) + ".json");
    fs::remove(tmp);

    const auto missing = nlohmann::json::parse(titan::hwm::render_hwm_waybar_json(tmp.string()));
    CHECK(missing["class"] == "inactive");

    {
        std::ofstream f(tmp);
        f << R"({
            "governor": "performance",
            "workload_count": 5,
            "active_workloads": 2,
            "pressure": { "level": "HIGH", "psi_some_avg10": 18.4, "mem_used_pct": 79.2 },
            "last_action": { "decision": "throttle-bg" }
        })";
    }
    const auto active = nlohmann::json::parse(titan::hwm::render_hwm_waybar_json(tmp.string()));
    CHECK(active["text"] == "THM HIGH");
    CHECK(active["class"] == "high");
    CHECK(active["tooltip"].get<std::string>().find("performance") != std::string::npos);
    CHECK(active["tooltip"].get<std::string>().find("throttle-bg") != std::string::npos);

    fs::remove(tmp);
    std::cout << "All titan-hwm-waybar unit tests passed.\n";
    return 0;
}
