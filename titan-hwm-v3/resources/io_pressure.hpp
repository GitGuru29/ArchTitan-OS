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
// titan-hwm-v3/resources/io_pressure.hpp
// v3.11 — I/O pressure awareness
//
// I/O pressure changes bandwidth priority only. It never produces a signal and
// never feeds the memory plane. Protected / latency slices are never throttled.
// =============================================================================
#pragma once

#include "../core/types.hpp"

#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>

namespace thm {

// ─────────────────────────────────────────────────────────────────────────────
// /proc/pressure/io
// ─────────────────────────────────────────────────────────────────────────────
struct IoPsiStats {
    bool  valid          = false;
    float some_avg10     = 0.0f;
    float some_avg60     = 0.0f;
    float some_avg300    = 0.0f;
    float full_avg10     = 0.0f;
    float full_avg60     = 0.0f;
    float full_avg300    = 0.0f;
    uint64_t full_total_us = 0;
};

IoPsiStats read_io_psi();
IoPsiStats read_io_psi_from(const std::string& path);
IoPsiStats parse_io_psi(std::istream& in); // exposed for fixtures/tests

// ─────────────────────────────────────────────────────────────────────────────
// cgroup v2 io.stat accounting
// ─────────────────────────────────────────────────────────────────────────────
struct IoDeviceCounters {
    uint64_t rbytes = 0;
    uint64_t wbytes = 0;
    uint64_t rios   = 0;
    uint64_t wios   = 0;
};

using IoStatMap = std::map<std::string, IoDeviceCounters>;

bool parse_io_stat(std::istream& in, IoStatMap& out);
bool read_io_stat(const std::string& path, IoStatMap& out);

struct IoRate {
    double read_bps   = 0.0;
    double write_bps  = 0.0;
    double read_iops  = 0.0;
    double write_iops = 0.0;
};

using IoRateMap = std::map<std::string, IoRate>;

// Counter resets (cgroup recreation / device hotplug) are clamped to zero.
IoRateMap diff_io_stat(const IoStatMap& prev,
                       const IoStatMap& cur,
                       double elapsed_s);

// ─────────────────────────────────────────────────────────────────────────────
// Pressure classification + hysteresis
//
// I/O is a fully contended resource, so `full` is the primary signal:
//   MODERATE  full >= 5%  or some >= 20%
//   HIGH      full >= 15% or some >= 40%
//   CRITICAL  full >= 30% or some >= 60%
// Invalid PSI (no CONFIG_PSI) always yields NORMAL.
// ─────────────────────────────────────────────────────────────────────────────
PressureLevel compute_io_pressure_raw(const IoPsiStats& psi);

class IoPressureController {
public:
    explicit IoPressureController(int release_ticks_required = 5)
        : release_ticks_required_(release_ticks_required < 1 ? 1 : release_ticks_required) {}

    // Escalation is immediate; de-escalation needs a quiet streak so a single
    // burst cannot flap cgroup weights. Returns the level now in effect.
    PressureLevel update(const IoPsiStats& psi);
    PressureLevel level() const { return level_; }
    void reset();

private:
    int release_ticks_required_ = 5;
    int release_streak_ = 0;
    PressureLevel level_ = PressureLevel::NORMAL;
};

// ─────────────────────────────────────────────────────────────────────────────
// Slice policy
//
// io.weight is the default enforcement lever. io.max is opt-in and applies
// only to archtitan-throttled.slice, with hard per-device throughput floors.
// Active / protected / latency weights are always left at the kernel default.
// ─────────────────────────────────────────────────────────────────────────────
struct IoMaxLimit {
    uint64_t rbps  = 0; // bytes/s
    uint64_t wbps  = 0;
    uint64_t riops = 0;
    uint64_t wiops = 0;

    std::string serialize() const;      // cgroup io.max value
    std::string serialize_reset() const; // per-key "max" values remove limits
    bool operator==(const IoMaxLimit& o) const {
        return rbps == o.rbps && wbps == o.wbps &&
               riops == o.riops && wiops == o.wiops;
    }
    bool operator!=(const IoMaxLimit& o) const { return !(*this == o); }
};

struct IoSlicePolicy {
    int protected_weight = 100;
    int active_weight    = 100;
    int latency_weight   = 100;
    int background_weight = 100;
    int throttled_weight  = 100;
    bool io_max_enabled   = false;
    std::map<std::string, IoMaxLimit> throttled_max;

    std::string summary() const;
};

IoSlicePolicy compute_io_slice_policy(PressureLevel level,
                                      bool allow_io_max,
                                      const IoRateMap& throttled_rates);

} // namespace thm
