#include "titan_bar/dbus_mpris.hpp"

#include <systemd/sd-bus.h>

#include <cerrno>
#include <cstring>
#include <string_view>
#include <vector>

namespace titan::bar {

SdBusHandle::~SdBusHandle() { reset(); }

void SdBusHandle::reset(sd_bus *b) {
    if (bus) {
        sd_bus_unref(bus);
    }
    bus = b;
}

static int on_dbus_signal(sd_bus_message *, void *userdata, sd_bus_error *) {
    if (userdata) {
        *static_cast<bool *>(userdata) = true;
    }
    return 0;
}

bool init_user_mpris_bus(SdBusHandle &out, void *userdata) {
    sd_bus *raw = nullptr;
    if (sd_bus_open_user(&raw) < 0 || !raw) {
        return false;
    }
    out.reset(raw);
    sd_bus_match_signal(
        out.bus, nullptr,
        "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
        "NameOwnerChanged", on_dbus_signal, userdata);
    sd_bus_match_signal(
        out.bus, nullptr,
        nullptr, "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
        "PropertiesChanged", on_dbus_signal, userdata);
    return true;
}

bool init_system_power_bus(SdBusHandle &out, void *userdata) {
    sd_bus *raw = nullptr;
    if (sd_bus_open_system(&raw) < 0 || !raw) {
        return false;
    }
    out.reset(raw);
    sd_bus_match_signal(
        out.bus, nullptr,
        nullptr, "/org/freedesktop/UPower/PowerProfiles", "org.freedesktop.DBus.Properties",
        "PropertiesChanged", on_dbus_signal, userdata);
    sd_bus_match_signal(
        out.bus, nullptr,
        nullptr, "/net/hadess/PowerProfiles", "org.freedesktop.DBus.Properties",
        "PropertiesChanged", on_dbus_signal, userdata);
    return true;
}

bool drain_dbus_events(sd_bus *bus) {
    if (!bus) {
        return false;
    }
    bool saw_activity = false;
    for (;;) {
        const int r = sd_bus_process(bus, nullptr);
        if (r > 0) {
            saw_activity = true;
            continue;
        }
        break;
    }
    return saw_activity;
}

static bool read_variant_int64(sd_bus_message *m, const char *contents, std::int64_t &out) {
    if (sd_bus_message_enter_container(m, 'v', contents) < 0) {
        return false;
    }
    int ok = 0;
    if (contents[0] == 'x') {
        ok = sd_bus_message_read_basic(m, 'x', &out);
    } else if (contents[0] == 't') {
        std::uint64_t u = 0;
        ok = sd_bus_message_read_basic(m, 't', &u);
        if (ok >= 0) {
            out = static_cast<std::int64_t>(u);
        }
    } else if (contents[0] == 'i') {
        std::int32_t v = 0;
        ok = sd_bus_message_read_basic(m, 'i', &v);
        if (ok >= 0) {
            out = v;
        }
    } else if (contents[0] == 'u') {
        std::uint32_t v = 0;
        ok = sd_bus_message_read_basic(m, 'u', &v);
        if (ok >= 0) {
            out = v;
        }
    }
    sd_bus_message_exit_container(m);
    return ok >= 0;
}

static void parse_mpris_metadata(sd_bus_message *m, MprisInfo &info) {
    if (sd_bus_message_enter_container(m, 'v', "a{sv}") < 0) {
        sd_bus_message_skip(m, nullptr);
        return;
    }
    if (sd_bus_message_enter_container(m, 'a', "{sv}") < 0) {
        sd_bus_message_exit_container(m);
        return;
    }
    while (sd_bus_message_enter_container(m, 'e', "sv") > 0) {
        const char *key = nullptr;
        if (sd_bus_message_read_basic(m, 's', &key) < 0 || !key) {
            sd_bus_message_exit_container(m);
            continue;
        }
        char type = 0;
        const char *contents = nullptr;
        if (sd_bus_message_peek_type(m, &type, &contents) < 0 || type != 'v' || !contents) {
            sd_bus_message_skip(m, nullptr);
            sd_bus_message_exit_container(m);
            continue;
        }
        const std::string_view k(key);
        if (k == "xesam:title" && std::strcmp(contents, "s") == 0) {
            const char *val = nullptr;
            if (sd_bus_message_enter_container(m, 'v', "s") >= 0) {
                if (sd_bus_message_read_basic(m, 's', &val) >= 0 && val) {
                    info.title = val;
                }
                sd_bus_message_exit_container(m);
            }
        } else if (k == "xesam:album" && std::strcmp(contents, "s") == 0) {
            const char *val = nullptr;
            if (sd_bus_message_enter_container(m, 'v', "s") >= 0) {
                if (sd_bus_message_read_basic(m, 's', &val) >= 0 && val) {
                    info.album = val;
                }
                sd_bus_message_exit_container(m);
            }
        } else if (k == "xesam:artist") {
            if (std::strcmp(contents, "as") == 0) {
                if (sd_bus_message_enter_container(m, 'v', "as") >= 0) {
                    if (sd_bus_message_enter_container(m, 'a', "s") >= 0) {
                        const char *val = nullptr;
                        while (sd_bus_message_read_basic(m, 's', &val) > 0) {
                            if (val && val[0] != '\0' && info.artist.empty()) {
                                info.artist = val;
                            }
                        }
                        sd_bus_message_exit_container(m);
                    }
                    sd_bus_message_exit_container(m);
                }
            } else if (std::strcmp(contents, "s") == 0) {
                const char *val = nullptr;
                if (sd_bus_message_enter_container(m, 'v', "s") >= 0) {
                    if (sd_bus_message_read_basic(m, 's', &val) >= 0 && val) {
                        info.artist = val;
                    }
                    sd_bus_message_exit_container(m);
                }
            } else {
                sd_bus_message_skip(m, nullptr);
            }
        } else if (k == "mpris:length" &&
                   (contents[0] == 'x' || contents[0] == 't' || contents[0] == 'i' || contents[0] == 'u')) {
            read_variant_int64(m, contents, info.length_us);
        } else {
            sd_bus_message_skip(m, nullptr);
        }
        sd_bus_message_exit_container(m);
    }
    sd_bus_message_exit_container(m);
    sd_bus_message_exit_container(m);
}

static std::optional<MprisInfo> query_single_player(sd_bus *bus, const std::string &service_name) {
    sd_bus_error err = SD_BUS_ERROR_NULL;
    sd_bus_message *reply = nullptr;
    const int r = sd_bus_call_method(
        bus,
        service_name.c_str(),
        "/org/mpris/MediaPlayer2",
        "org.freedesktop.DBus.Properties",
        "GetAll",
        &err,
        &reply,
        "s",
        "org.mpris.MediaPlayer2.Player");
    sd_bus_error_free(&err);
    if (r < 0 || !reply) {
        if (reply) {
            sd_bus_message_unref(reply);
        }
        return std::nullopt;
    }

    MprisInfo info;
    constexpr std::string_view prefix = "org.mpris.MediaPlayer2.";
    if (service_name.size() > prefix.size()) {
        info.player_name = service_name.substr(prefix.size());
    }

    if (sd_bus_message_enter_container(reply, 'a', "{sv}") >= 0) {
        while (sd_bus_message_enter_container(reply, 'e', "sv") > 0) {
            const char *prop = nullptr;
            if (sd_bus_message_read_basic(reply, 's', &prop) < 0 || !prop) {
                sd_bus_message_exit_container(reply);
                continue;
            }
            char type = 0;
            const char *contents = nullptr;
            if (sd_bus_message_peek_type(reply, &type, &contents) < 0 || type != 'v' || !contents) {
                sd_bus_message_skip(reply, nullptr);
                sd_bus_message_exit_container(reply);
                continue;
            }
            const std::string_view p(prop);
            if (p == "PlaybackStatus" && std::strcmp(contents, "s") == 0) {
                const char *val = nullptr;
                if (sd_bus_message_enter_container(reply, 'v', "s") >= 0) {
                    if (sd_bus_message_read_basic(reply, 's', &val) >= 0 && val) {
                        info.status = val;
                    }
                    sd_bus_message_exit_container(reply);
                }
            } else if (p == "Position" &&
                       (contents[0] == 'x' || contents[0] == 't' || contents[0] == 'i' || contents[0] == 'u')) {
                read_variant_int64(reply, contents, info.position_us);
            } else if (p == "Metadata" && std::strcmp(contents, "a{sv}") == 0) {
                parse_mpris_metadata(reply, info);
            } else {
                sd_bus_message_skip(reply, nullptr);
            }
            sd_bus_message_exit_container(reply);
        }
        sd_bus_message_exit_container(reply);
    }
    sd_bus_message_unref(reply);
    return info;
}

MprisInfo query_mpris_state(sd_bus *user_bus) {
    MprisInfo result;
    if (!user_bus) {
        return result;
    }

    sd_bus_error err = SD_BUS_ERROR_NULL;
    sd_bus_message *reply = nullptr;
    const int r = sd_bus_call_method(
        user_bus,
        "org.freedesktop.DBus",
        "/org/freedesktop/DBus",
        "org.freedesktop.DBus",
        "ListNames",
        &err,
        &reply,
        "");
    sd_bus_error_free(&err);
    if (r < 0 || !reply) {
        if (reply) {
            sd_bus_message_unref(reply);
        }
        return result;
    }

    std::vector<std::string> players;
    constexpr std::string_view prefix = "org.mpris.MediaPlayer2.";
    if (sd_bus_message_enter_container(reply, 'a', "s") >= 0) {
        const char *name = nullptr;
        while (sd_bus_message_read_basic(reply, 's', &name) > 0) {
            if (name && std::string_view(name).rfind(prefix, 0) == 0) {
                players.emplace_back(name);
            }
        }
        sd_bus_message_exit_container(reply);
    }
    sd_bus_message_unref(reply);

    std::optional<MprisInfo> chosen;
    for (const auto &svc : players) {
        auto info = query_single_player(user_bus, svc);
        if (!info) {
            continue;
        }
        if (!chosen) {
            chosen = *info;
        }
        if (info->status == "Playing") {
            return *info;
        }
    }
    if (chosen) {
        return *chosen;
    }
    return result;
}

std::string query_mpris_title_artist(sd_bus *user_bus) {
    const MprisInfo info = query_mpris_state(user_bus);
    if (info.title.empty() && info.artist.empty()) {
        return {};
    }
    return info.title + " \xE2\x80\x94 " + info.artist;
}

static std::optional<std::string> read_profile_on(sd_bus *sys_bus, const char *dest,
                                                  const char *path, const char *iface) {
    sd_bus_error err = SD_BUS_ERROR_NULL;
    char *val = nullptr;
    const int r = sd_bus_get_property_string(
        sys_bus, dest, path, iface, "ActiveProfile", &err, &val);
    sd_bus_error_free(&err);
    if (r < 0 || !val) {
        if (val) {
            std::free(val);
        }
        return std::nullopt;
    }
    std::string out(val);
    std::free(val);
    return out;
}

std::optional<std::string> query_power_profile(sd_bus *sys_bus) {
    if (!sys_bus) {
        return std::nullopt;
    }
    if (auto p = read_profile_on(
            sys_bus,
            "org.freedesktop.UPower.PowerProfiles",
            "/org/freedesktop/UPower/PowerProfiles",
            "org.freedesktop.UPower.PowerProfiles")) {
        return p;
    }
    return read_profile_on(
        sys_bus,
        "net.hadess.PowerProfiles",
        "/net/hadess/PowerProfiles",
        "net.hadess.PowerProfiles");
}

} // namespace titan::bar

