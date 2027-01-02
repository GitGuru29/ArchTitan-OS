#pragma once

#include <cstdint>
#include <optional>
#include <string>

struct sd_bus;

namespace titan::bar {

struct MprisInfo {
    std::string player_name;
    std::string title;
    std::string artist;
    std::string album;
    std::string status{"Stopped"};
    std::int64_t position_us{0};
    std::int64_t length_us{0};
};

/// RAII wrapper around `sd_bus*` using `sd_bus_unref`.
struct SdBusHandle {
    sd_bus *bus{nullptr};
    SdBusHandle() = default;
    ~SdBusHandle();
    SdBusHandle(const SdBusHandle &) = delete;
    SdBusHandle &operator=(const SdBusHandle &) = delete;
    void reset(sd_bus *b = nullptr);
    explicit operator bool() const { return bus != nullptr; }
};

/// Open user session D-Bus and install signal match rules for MPRIS updates.
bool init_user_mpris_bus(SdBusHandle &out, void *userdata = nullptr);

/// Open system D-Bus and install signal match rules for PowerProfiles updates.
bool init_system_power_bus(SdBusHandle &out, void *userdata = nullptr);

/// Drain pending events on an `sd_bus` connection. Returns true if any signal arrived.
bool drain_dbus_events(sd_bus *bus);

/// Query the prioritized / currently playing MPRIS player over `sd_bus` (zero forks).
MprisInfo query_mpris_state(sd_bus *user_bus);

/// Convenience query using an ephemeral or caller-supplied user bus: returns `"Title — Artist"` if found.
std::string query_mpris_title_artist(sd_bus *user_bus);

/// Query active power profile (`performance`, `balanced`, `power-saver`) over system `sd_bus`.
std::optional<std::string> query_power_profile(sd_bus *sys_bus);

} // namespace titan::bar

