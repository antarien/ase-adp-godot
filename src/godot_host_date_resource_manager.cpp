/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_date_resource_manager.cpp
 * @brief       GodotHostResourceManager clock reads - the clock, seek, date, day, phase, season and pace ports
 * @description read_clock_ports: the clock record and the real record of ase-time, the seek bounds, the SURA date of
 *              ase-calendar, the day, the day periods, the seasons and the pace, checked and laid into the clock
 *              view of the manager. The body stood in GodotHostResourceManager::read_snapshot in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays it here,
 *              every line and comment unchanged, opened by the count, the status and the port check the read
 *              carried and closed by the success it went on with. The return on an empty clock port leaves the view
 *              unknown, and read_snapshot ends there as it did.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_snapshot()              Clock ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ clock_         │ <─────── │ clock, real, seek, date            │
 *   │                │ <─────── │ day, phase, season, pace           │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include "godot_host_date_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>  // record_value, whole
#include <ase/adp/godot/patch/types.hpp>        // GODOT_PACE_NONE
#include <ase/adp/godot/port/clock/types.hpp>   // the keys of the clock, date, day, phase, season and pace records
#include <ase/adp/godot/port/real/types.hpp>    // GODOT_CLOCK_ID, GODOT_CLOCK_REAL_ID, the keys of the real record

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

HostStatus read_clock_ports(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                            const VivariumStartConfig& config_, PortOfferedFn offered, const void* manager,
                            VivariumClockView& clock_) {
    uint32_t written = 0u;
    HostStatus status = ase::kernel::HostStatusOk;
    auto port_offered = [offered, manager](const char* name) { return offered(manager, name); };
    std::vector<KernelHostRecord> clock_records(2u);
    status = snapshot_all(*host_, config_.clock_port, clock_records, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    // The clock port publishes an empty set until the clock row of the plugin stands
    // (FloraHostClkExptSystem): the clock is not known yet, and nothing is broken. Two clocks are.
    if (written == 0u) {
        clock_ = VivariumClockView{};
        return ase::kernel::HostStatusOk;
    }
    // The port carries the clock record and beside it the real record, filed in the same pass because the
    // clock record holds no more values under HUB_CONST_HOST_VALUES_MAX (B1233); the host finds each by its
    // object id, never by its place in the set. A set without both, or with more, is no clock.
    const KernelHostRecord* clock_at = record_of(clock_records, written, GODOT_CLOCK_ID);
    const KernelHostRecord* real_at = record_of(clock_records, written, GODOT_CLOCK_REAL_ID);
    if (written != 2u || clock_at == nullptr || real_at == nullptr) {
        return refuse_record(*host_, config_.clock_port, clock_records[0].object_id,
                             "not one clock record and one real record");
    }
    const KernelHostRecord& clock_rec = *clock_at;
    VivariumClockView clock;
    clock.elapsed_s = record_value(clock_rec, GODOT_KEY_ELAPSED);
    clock.day = record_value(clock_rec, GODOT_KEY_DAY);
    clock.hour = record_value(clock_rec, GODOT_KEY_HOUR);
    if (!std::isfinite(clock.elapsed_s) || !std::isfinite(clock.day) || !std::isfinite(clock.hour)) {
        return refuse_record(*host_, config_.clock_port, clock_rec.object_id, "elapsed, day or hour not finite");
    }
    // The length of the day and of the hour are ase-time's constants, filed by the plugin from the star;
    // the view turns the clock into game hours by them and measures nothing.
    clock.hours_per_day = record_value(clock_rec, GODOT_KEY_HOURS_PER_DAY);
    clock.seconds_per_hour = record_value(clock_rec, GODOT_KEY_SECONDS_PER_HOUR);
    if (!std::isfinite(clock.hours_per_day) || !std::isfinite(clock.seconds_per_hour) || clock.hours_per_day <= 0.0 ||
        clock.seconds_per_hour <= 0.0) {
        return refuse_record(*host_, config_.clock_port, clock_rec.object_id,
                             "hours per day or seconds per hour missing or not positive");
    }
    // The cycle end of ase-phytomer's growth clock rides on the clock record once that clock is ready
    // (FloraHostClkExptSystem, PHY_CLK_LAST_S); the host only shows it, nothing waits on it.
    clock.shoot_s = record_value(clock_rec, GODOT_KEY_SHOOT);
    clock.shoot_known = std::isfinite(clock.shoot_s);
    // The real position ase-time last laid its clock to (0 = never): the end of a return from the
    // background, read here instead of being counted in ticks. It comes on the real record as whole real
    // days (TIM_REAL_LAID_DAY) and the seconds of that day (TIM_REAL_LAID_S) with the length of the real
    // day (TIM_CONST_REAL_SECONDS_PER_DAY), because one float carries a second only up to 2^24 s (B1233).
    clock.real_day_s = record_value(*real_at, GODOT_KEY_REAL_DAY_S);
    if (!std::isfinite(clock.real_day_s) || clock.real_day_s <= 0.0) {
        return refuse_record(*host_, config_.clock_port, real_at->object_id,
                             "length of the real day missing or not positive");
    }
    clock.real_laid_s = record_value(*real_at, GODOT_KEY_REAL_LAID_DAY) * clock.real_day_s +
                        record_value(*real_at, GODOT_KEY_REAL_LAID);
    if (!std::isfinite(clock.real_laid_s) || clock.real_laid_s < 0.0) {
        return refuse_record(*host_, config_.clock_port, real_at->object_id, "real position laid missing or negative");
    }
    // ase-time's verdict on the last seek or date request rides on the clock record while it stands
    // (FloraHostClkExptSystem, TIM_SEEK_*); absent before the first request was judged. The view reads
    // it and compares no clock part of its own.
    clock.seek_seq = record_value(clock_rec, GODOT_KEY_SEEK_SEQ);
    clock.seek_order = record_value(clock_rec, GODOT_KEY_SEEK_ORDER);
    // The target comes as day and hour of the day: an absolute game hour outgrows the exact range of a float
    // slot (VECTUM 154 lies near 18.58 million hours, beyond 2^24), so ase-time splits it (TIM_SEEK_TARGET_DAY).
    clock.seek_target_day = record_value(clock_rec, GODOT_KEY_SEEK_TARGET_DAY);
    clock.seek_target_h = record_value(clock_rec, GODOT_KEY_SEEK_TARGET_H);
    clock.seek_known = std::isfinite(clock.seek_seq) && std::isfinite(clock.seek_order) &&
                       std::isfinite(clock.seek_target_day) && std::isfinite(clock.seek_target_h);
    // The bounds of a seek request are ase-time's constants (TIM_CONST_SEEK_SEQ_MAX, TIM_CONST_SEEK_ORDER_NONE,
    // TIM_CONST_SEEK_ORDER_REFUSED), filed by the plugin from the star on a record of the seek port, because the
    // clock record is full (HUB_CONST_HOST_VALUES_MAX). The view bounds the request number and the verdict by
    // them and holds no number of its own; without the record no jump is filed.
    if (!config_.seek_port.empty() && port_offered(config_.seek_port.c_str())) {
        std::vector<KernelHostRecord> seek_records(1u);
        status = snapshot_all(*host_, config_.seek_port, seek_records, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written > 1u) {
            return refuse_record(*host_, config_.seek_port, seek_records[0].object_id, "more than one seek bounds");
        }
        if (written == 1u) {
            clock.seek_seq_min = record_value(seek_records[0], GODOT_KEY_SEEK_SEQ_MIN);
            clock.seek_seq_max = record_value(seek_records[0], GODOT_KEY_SEEK_SEQ_MAX);
            clock.seek_order_none = record_value(seek_records[0], GODOT_KEY_SEEK_ORDER_NONE);
            clock.seek_order_refused = record_value(seek_records[0], GODOT_KEY_SEEK_ORDER_REFUSED);
            if (!std::isfinite(clock.seek_seq_min) || !std::isfinite(clock.seek_seq_max) ||
                !std::isfinite(clock.seek_order_none) || !std::isfinite(clock.seek_order_refused) ||
                clock.seek_seq_min <= 0.0 || clock.seek_seq_max < clock.seek_seq_min ||
                clock.seek_order_refused <= clock.seek_order_none) {
                return refuse_record(*host_, config_.seek_port, seek_records[0].object_id,
                                     "seek bounds incomplete or out of order: the largest number lies below the "
                                     "first, or the refused code does not lie above the none code");
            }
            clock.seek_bounds_known = true;
        }
    }
    if (clock.seek_known && clock.seek_bounds_known &&
        (clock.seek_order < clock.seek_order_none || clock.seek_order > clock.seek_order_refused)) {
        return refuse_record(*host_, config_.clock_port, clock_records[0].object_id,
                             "seek verdict outside ase-time's codes, none to refused");
    }
    // The day period rides on the clock record; the SURA date (ARCH_ASE_CALENDAR 2.9.1) stands on a record
    // of its own on the date port, because one record holds at most HUB_CONST_HOST_VALUES_MAX values and
    // the hour, its constants and the sun fill the clock record already (FloraHostClkExptSystem). The date
    // port publishes an empty set until ase-calendar measured CAL_YEAR (FloraHubCalSyncSystem); until then
    // the header keeps the day and hour line. A part that is missing alone is a broken record, not a date
    // still to come.
    clock.period = record_value(clock_records[0], GODOT_KEY_PERIOD);
    std::vector<KernelHostRecord> date_records(1u);
    status = snapshot_all(*host_, config_.date_port, date_records, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.date_port, date_records[0].object_id, "more than one date");
    }
    if (written == 1u) {
        clock.year = record_value(date_records[0], GODOT_KEY_YEAR);
        clock.epoch = record_value(date_records[0], GODOT_KEY_EPOCH);
        clock.cycle = record_value(date_records[0], GODOT_KEY_CYCLE);
        clock.month = record_value(date_records[0], GODOT_KEY_MONTH);
        clock.month_day = record_value(date_records[0], GODOT_KEY_MONTH_DAY);
        // ase-calendar's lengths of a LUNBREX and a VECTUM ride with the date: the debug date entry bounds
        // its fields by them, never by a number of the view.
        clock.days_per_month = record_value(date_records[0], GODOT_KEY_DAYS_PER_MONTH);
        clock.months_per_year = record_value(date_records[0], GODOT_KEY_MONTHS_PER_YEAR);
        // ase-calendar's codes of the four seasons ride with the date (CAL_CONST_SEASON_*): the signs compare the
        // day record's season against them, never against a number of the view.
        clock.season_glacix = record_value(date_records[0], GODOT_KEY_SEASON_GLACIX);
        clock.season_saltatrix = record_value(date_records[0], GODOT_KEY_SEASON_SALTATRIX);
        clock.season_ignix = record_value(date_records[0], GODOT_KEY_SEASON_IGNIX);
        clock.season_halitrix = record_value(date_records[0], GODOT_KEY_SEASON_HALITRIX);
        const double date_parts[] = {clock.year,          clock.epoch,           clock.cycle,
                                     clock.month,         clock.month_day,       clock.days_per_month,
                                     clock.months_per_year, clock.season_glacix,
                                     clock.season_saltatrix, clock.season_ignix, clock.season_halitrix};
        std::size_t finite_parts = 0u;
        for (const double part : date_parts) {
            finite_parts += std::isfinite(part) ? 1u : 0u;
        }
        if (finite_parts != std::size(date_parts)) {
            return refuse_record(*host_, config_.date_port, date_records[0].object_id,
                                 "SURA date incomplete: year, epoch, cycle, month, day, the calendar lengths and "
                                 "the season codes come together");
        }
        if (!std::isfinite(clock.period)) {
            return refuse_record(*host_, config_.clock_port, clock_records[0].object_id,
                                 "SURA date without its day period");
        }
    }
    clock.date_known = written == 1u;
    clock.season_codes_known = clock.date_known;  // a date record stands only complete, the four codes with it
    // N0460: the day record carries the day's sunrise, sunset and daylight, the season (CAL_SEASON,
    // CAL_DAYLIGHT_DURATION) and the shares the modules place the clock, the sun and today at (TIM_DAY_PROGRESS,
    // ase-calendar's share of the year) on a port of its own, because the clock and the date record are full
    // (HUB_CONST_HOST_VALUES_MAX). The adapter never turns an hour into a share: that is the clock logic of the
    // modules. Until ase-pl-flora offers the port or files the record the day is not known and the sheet draws no
    // light, sun or today (the units log the gap on their edge); a part that is missing alone is a broken record.
    if (!config_.day_port.empty() && port_offered(config_.day_port.c_str())) {
        std::vector<KernelHostRecord> day_records(1u);
        status = snapshot_all(*host_, config_.day_port, day_records, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written > 1u) {
            return refuse_record(*host_, config_.day_port, day_records[0].object_id, "more than one day");
        }
        if (written == 1u) {
            const KernelHostRecord& day = day_records[0];
            clock.sunrise_h = record_value(day, GODOT_KEY_SUNRISE_H);
            clock.sunset_h = record_value(day, GODOT_KEY_SUNSET_H);
            clock.daylight_h = record_value(day, GODOT_KEY_DAYLIGHT_H);
            clock.season = record_value(day, GODOT_KEY_SEASON);
            clock.day_share = record_value(day, GODOT_KEY_DAY_SHARE);
            clock.sunrise_share = record_value(day, GODOT_KEY_SUNRISE_SHARE);
            clock.sunset_share = record_value(day, GODOT_KEY_SUNSET_SHARE);
            clock.year_share = record_value(day, GODOT_KEY_YEAR_SHARE);
            clock.year_day = record_value(day, kDayKeyYearDay);
            // B0280: ase-calendar's share of a whole LUNBREX rides with today's share; the year ring places its LUN
            // marks and season arcs by it and never divides by the LUNBREX of a year (the last one is shorter)
            clock.lun_share = record_value(day, GODOT_KEY_LUN_SHARE);
            const double day_parts[] = {clock.sunrise_h,     clock.sunset_h,     clock.daylight_h,
                                        clock.season,        clock.day_share,    clock.sunrise_share,
                                        clock.sunset_share,  clock.year_share,   clock.year_day,
                                        clock.lun_share};
            std::size_t finite_day = 0u;
            for (const double part : day_parts) {
                finite_day += std::isfinite(part) ? 1u : 0u;
            }
            if (finite_day != std::size(day_parts)) {
                return refuse_record(*host_, config_.day_port, day.object_id,
                                     "day incomplete: sunrise, sunset, daylight, the season, the shares of the "
                                     "day, the sun and the year and the day of the year come together");
            }
            clock.day_known = true;
        }
    }
    // N0460: one record per day period (TIM_DAY_PERIOD ASO .. NOX) with the hour it begins (0 for ASO, else
    // ase-time's TIM_CONST_PERIOD_BND_*) and the share of the day ase-time places that hour at. Entity per item: a
    // phase is a record, never a slot of the day record. Every period comes exactly once; a set with a period
    // missing, twice or out of range, or a record without its hour or share, is refused.
    if (!config_.phase_port.empty() && port_offered(config_.phase_port.c_str())) {
        std::vector<KernelHostRecord> phase_records(GODOT_DAY_PHASES + 1u);
        status = snapshot_all(*host_, config_.phase_port, phase_records, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written != 0u && written != GODOT_DAY_PHASES) {
            return refuse_record(*host_, config_.phase_port, phase_records[0].object_id,
                                 "phase set incomplete: every day period comes exactly once");
        }
        if (written == GODOT_DAY_PHASES) {
            clock.phase_start_h.assign(GODOT_DAY_PHASES, std::nan(""));
            clock.phase_start_share.assign(GODOT_DAY_PHASES, std::nan(""));
            for (std::size_t r = 0u; r < written; ++r) {
                const KernelHostRecord& phase = phase_records[r];
                const double period = record_value(phase, GODOT_KEY_PERIOD);
                const double start_h = record_value(phase, GODOT_KEY_START_H);
                const double start_share = record_value(phase, GODOT_KEY_START_SHARE);
                if (!std::isfinite(period) || !std::isfinite(start_h) || !std::isfinite(start_share)) {
                    return refuse_record(*host_, config_.phase_port, phase.object_id,
                                         "phase incomplete: the period, its start hour and its share come together");
                }
                if (!whole(period) || period < static_cast<double>(GODOT_PERIOD_FIRST) ||
                    period > static_cast<double>(GODOT_PERIOD_LAST)) {
                    return refuse_record(*host_, config_.phase_port, phase.object_id, "period out of range");
                }
                const std::size_t slot = static_cast<std::size_t>(period) - static_cast<std::size_t>(GODOT_PERIOD_FIRST);
                if (std::isfinite(clock.phase_start_h[slot])) {
                    return refuse_record(*host_, config_.phase_port, phase.object_id, "period twice");
                }
                clock.phase_start_h[slot] = start_h;
                clock.phase_start_share[slot] = start_share;
            }
            clock.phases_known = true;
        }
    }
    // N0460: one record per season (CAL_CONST_SEASON_GLACIX .. HALITRIX) with its first LUN
    // (CAL_CONST_SEASON_*_START) and its hours of light (CAL_CONST_SSN_DAYLIGHT_*), ase-calendar's constants. Every
    // season comes exactly once, refused like the phase set.
    if (!config_.season_port.empty() && port_offered(config_.season_port.c_str())) {
        std::vector<KernelHostRecord> season_records(GODOT_YEAR_SEASONS + 1u);
        status = snapshot_all(*host_, config_.season_port, season_records, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written != 0u && written != GODOT_YEAR_SEASONS) {
            return refuse_record(*host_, config_.season_port, season_records[0].object_id,
                                 "season set incomplete: every season comes exactly once");
        }
        if (written == GODOT_YEAR_SEASONS) {
            clock.season_start_lun.assign(GODOT_YEAR_SEASONS, std::nan(""));
            clock.season_light_h.assign(GODOT_YEAR_SEASONS, std::nan(""));
            for (std::size_t r = 0u; r < written; ++r) {
                const KernelHostRecord& season = season_records[r];
                const double code = record_value(season, GODOT_KEY_SEASON);
                const double start_lun = record_value(season, GODOT_KEY_START_LUN);
                const double light_h = record_value(season, GODOT_KEY_LIGHT_H);
                if (!std::isfinite(code) || !std::isfinite(start_lun) || !std::isfinite(light_h)) {
                    return refuse_record(*host_, config_.season_port, season.object_id,
                                         "season incomplete: the season, its first LUN and its light come together");
                }
                if (!whole(code) || code >= static_cast<double>(GODOT_YEAR_SEASONS)) {
                    return refuse_record(*host_, config_.season_port, season.object_id, "season out of range");
                }
                const std::size_t slot = static_cast<std::size_t>(code);
                if (std::isfinite(clock.season_start_lun[slot])) {
                    return refuse_record(*host_, config_.season_port, season.object_id, "season twice");
                }
                clock.season_start_lun[slot] = start_lun;
                clock.season_light_h[slot] = light_h;
            }
            clock.seasons_known = true;
        }
    }
    // N0459: one pace record with the factor of ase-time's base pace the clock runs at, as ase-pl-flora divides it
    // (FloraPaceCalcSystem). The adapter never divides the scale itself. A record without a positive finite factor
    // is refused; without the record the pace is not known and the hourglass keeps the factor last asked.
    if (!config_.pace_port.empty() && port_offered(config_.pace_port.c_str())) {
        std::vector<KernelHostRecord> pace_records(1u);
        status = snapshot_all(*host_, config_.pace_port, pace_records, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written > 1u) {
            return refuse_record(*host_, config_.pace_port, pace_records[0].object_id, "more than one pace");
        }
        if (written == 1u) {
            const KernelHostRecord& pace = pace_records[0];
            const double factor = record_value(pace, GODOT_KEY_FACTOR);
            if (!std::isfinite(factor) || !(factor > GODOT_PACE_NONE)) {
                return refuse_record(*host_, config_.pace_port, pace.object_id,
                                     "pace without a positive factor of the base pace");
            }
            clock.pace_factor = factor;
            clock.pace_known = true;
        }
    }
    clock.known = true;
    clock_ = clock;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
