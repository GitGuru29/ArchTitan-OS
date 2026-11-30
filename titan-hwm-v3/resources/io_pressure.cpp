// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * ArchTitan OS — Titan Hardware Manager (THM) v3
 * Core Subsystem: High-Complexity Hardware & Process State Governor
 *
 * Copyright (C) 2024-2026 ArchTitan OS Authors & Contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// =============================================================================
// titan-hwm-v3/resources/io_pressure.cpp
// v3.11 — implementation
// =============================================================================
#include "io_pressure.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace thm {

namespace {

template <typename T>
T max_zero_sub(T cur, T prev) {
    return (cur > prev) ? static_cast<T>(cur - prev) : T{0};
}

int level_rank(PressureLevel level) {
    switch (level) {
        case PressureLevel::NORMAL:   return 0;
        case PressureLevel::MODERATE: return 1;
        case PressureLevel::HIGH:     return 2;
        case PressureLevel::CRITICAL: return 3;
    }
    return 0;
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// I/O PSI parsing
// ─────────────────────────────────────────────────────────────────────────────
IoPsiStats parse_io_psi(std::istream& in) {
    IoPsiStats p;
    bool saw_channel = false;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string kind;
        ss >> kind;
        if (kind != "some" && kind != "full") continue;
        saw_channel = true;

        std::string tok;
        while (ss >> tok) {
            auto grab = [&](const char* key, float& out) {
                const std::string k(key);
                if (tok.rfind(k + '=', 0) == 0) {
                    try { out = std::stof(tok.substr(k.size() + 1)); }
                    catch (...) {}
                }
            };
            grab("avg10",  kind == "some" ? p.some_avg10  : p.full_avg10);
            grab("avg60",  kind == "some" ? p.some_avg60  : p.full_avg60);
            grab("avg300", kind == "some" ? p.some_avg300 : p.full_avg300);

            if (tok.rfind("total=", 0) == 0) {
                try {
                    const auto value = std::stoull(tok.substr(6));
                    if (kind == "full") p.full_total_us = value;
                } catch (...) {}
            }
        }
    }
    p.valid = saw_channel;
    return p;
}

IoPsiStats read_io_psi_from(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return IoPsiStats{};
    return parse_io_psi(f);
}

IoPsiStats read_io_psi() {
    return read_io_psi_from("/proc/pressure/io");
}

// ─────────────────────────────────────────────────────────────────────────────
// cgroup v2 io.stat parsing
// Example: "8:0 rbytes=123 wbytes=456 rios=7 wios=9 dbytes=0 dios=0"
// ─────────────────────────────────────────────────────────────────────────────
bool parse_io_stat(std::istream& in, IoStatMap& out) {
    out.clear();
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string dev;
        if (!(ss >> dev)) continue;
        if (dev.find(':') == std::string::npos) continue;

        IoDeviceCounters c;
        std::string tok;
        while (ss >> tok) {
            auto grab = [&](const char* key, uint64_t& field) {
                const std::string k(key);
                if (tok.rfind(k + '=', 0) == 0) {
                    try { field = std::stoull(tok.substr(k.size() + 1)); }
                    catch (...) {}
                }
            };
            grab("rbytes", c.rbytes);
            grab("wbytes", c.wbytes);
            grab("rios",   c.rios);
            grab("wios",   c.wios);
        }
        out[dev] = c;
    }
    return !out.empty();
}

bool read_io_stat(const std::string& path, IoStatMap& out) {
    std::ifstream f(path);
    if (!f.is_open()) {
        out.clear();
        return false;
    }
    const bool any = parse_io_stat(f, out);
    return any;
}

IoRateMap diff_io_stat(const IoStatMap& prev,
                       const IoStatMap& cur,
                       double elapsed_s) {
    IoRateMap rates;
    if (elapsed_s <= 0.0) return rates;

    for (const auto& [dev, now] : cur) {
        auto it = prev.find(dev);
        const IoDeviceCounters before =
            (it == prev.end()) ? IoDeviceCounters{} : it->second;

        IoRate r;
        r.read_bps   = static_cast<double>(max_zero_sub(now.rbytes, before.rbytes)) / elapsed_s;
        r.write_bps  = static_cast<double>(max_zero_sub(now.wbytes, before.wbytes)) / elapsed_s;
        r.read_iops  = static_cast<double>(max_zero_sub(now.rios,   before.rios))   / elapsed_s;
        r.write_iops = static_cast<double>(max_zero_sub(now.wios,   before.wios))   / elapsed_s;
        rates[dev] = r;
    }
    return rates;
}

// ─────────────────────────────────────────────────────────────────────────────
// Classification + hysteresis
// ─────────────────────────────────────────────────────────────────────────────
PressureLevel compute_io_pressure_raw(const IoPsiStats& psi) {
    if (!psi.valid) return PressureLevel::NORMAL;

    if (psi.full_avg10 >= 30.0f || psi.some_avg10 >= 60.0f)
        return PressureLevel::CRITICAL;
    if (psi.full_avg10 >= 15.0f || psi.some_avg10 >= 40.0f)
        return PressureLevel::HIGH;
    if (psi.full_avg10 >= 5.0f || psi.some_avg10 >= 20.0f)
        return PressureLevel::MODERATE;
    return PressureLevel::NORMAL;
}

PressureLevel IoPressureController::update(const IoPsiStats& psi) {
    const PressureLevel raw = compute_io_pressure_raw(psi);

    if (level_ == PressureLevel::NORMAL || level_rank(raw) >= level_rank(level_)) {
        level_ = raw;
        release_streak_ = 0;
        return level_;
    }

    // raw < current: require a confirmed quiet streak before releasing.
    ++release_streak_;
    if (release_streak_ >= release_ticks_required_) {
        level_ = raw;
        release_streak_ = 0;
    }
    return level_;
}

void IoPressureController::reset() {
    level_ = PressureLevel::NORMAL;
    release_streak_ = 0;
}

// ─────────────────────────────────────────────────────────────────────────────
// Slice policy
// ─────────────────────────────────────────────────────────────────────────────
std::string IoMaxLimit::serialize() const {
    std::ostringstream o;
    o << "rbps="  << rbps
      << " wbps="  << wbps
      << " riops=" << riops
      << " wiops=" << wiops;
    return o.str();
}

std::string IoMaxLimit::serialize_reset() const {
    // cgroup v2 removes an io.max key by writing "max" for that key. A bare
    // "max" line is not a valid per-device io.max write.
    return "rbps=max wbps=max riops=max wiops=max";
}

std::string IoSlicePolicy::summary() const {
    std::ostringstream o;
    o << "I/O B" << background_weight << "/T" << throttled_weight;
    if (io_max_enabled)
        o << ", io.max on " << throttled_max.size() << " device(s)";
    else
        o << ", no io.max";
    return o.str();
}

IoSlicePolicy compute_io_slice_policy(PressureLevel level,
                                      bool allow_io_max,
                                      const IoRateMap& throttled_rates) {
    IoSlicePolicy p;

    // Protected, active and latency slices are deliberately not fields that
    // ever change: the I/O plane has no authority over foreground work.
    switch (level) {
        case PressureLevel::MODERATE:
            p.background_weight = 50;
            p.throttled_weight  = 20;
            break;
        case PressureLevel::HIGH:
            p.background_weight = 20;
            p.throttled_weight  = 10;
            break;
        case PressureLevel::CRITICAL:
            p.background_weight = 10;
            p.throttled_weight  = 10;
            break;
        case PressureLevel::NORMAL:
        default:
            break;
    }

    if (!allow_io_max || level_rank(level) < level_rank(PressureLevel::HIGH) ||
        throttled_rates.empty())
        return p;

    // Hard floors keep throttled bulk work progressing even under CRITICAL.
    constexpr uint64_t kFloorBps  = 8ULL * 1024ULL * 1024ULL; // 8 MiB/s
    constexpr uint64_t kFloorIops = 100ULL;
    const double fraction = (level == PressureLevel::CRITICAL) ? 0.25 : 0.50;

    for (const auto& [dev, rate] : throttled_rates) {
        IoMaxLimit limit;
        limit.rbps = std::max(kFloorBps,
            static_cast<uint64_t>(std::llround(rate.read_bps * fraction)));
        limit.wbps = std::max(kFloorBps,
            static_cast<uint64_t>(std::llround(rate.write_bps * fraction)));
        limit.riops = std::max(kFloorIops,
            static_cast<uint64_t>(std::llround(rate.read_iops * fraction)));
        limit.wiops = std::max(kFloorIops,
            static_cast<uint64_t>(std::llround(rate.write_iops * fraction)));
        p.throttled_max[dev] = limit;
    }
    p.io_max_enabled = !p.throttled_max.empty();
    return p;
}

} // namespace thm
