/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_weather_resource_manager.cpp
 * @brief       GodotHostResourceManager weather read - the weather code, hold case and weather ports
 * @description GodotHostResourceManager::read_weather reads the seven weather codes of ase-atmosphere, the hold
 *              cases of the debug mode and the current weather with the forecast of every coming day period, each
 *              snapshot. The member stood in godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291) lays it here, signature and body unchanged.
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
 *   read_snapshot()              Weather ports (ase-pl-sky)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ weather_       │ <─────── │ code record, hold cases            │
 *   │                │ <─────── │ current, forecast records          │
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

#include "godot_host_read_resource_manager.hpp"
#include "godot_host_weather_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>                 // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_weather_view.hpp>           // VivariumWeatherView, VivariumWeatherHoldView, VivariumWeatherPhaseView
#include <ase/adp/godot/port/clock/types.hpp>                  // GODOT_KEY_PERIOD, GODOT_PERIOD_FIRST, GODOT_PERIOD_LAST, GODOT_DAY_PHASES
#include <ase/utils/strops.hpp>                                // str_len

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

HostStatus GodotHostResourceManager::read_weather() {
    // THE WEATHER IS READ EVERY SNAPSHOT (N0449, usecase:5606 observe the sky): ase-atmosphere computes the kind
    // (ATM_WEATHER_KIND), the temperature and the wind (ATM_WIND_SPEED) and ase-pl-sky files them as the current
    // record of sky.weather.v1 (SkyHostWthrExptSystem); one forecast record per coming day period is read beside
    // it, a record no module computes yet (N0449, owed by ase-atmosphere); the record that carries a period is a
    // forecast, the one without is the current weather. The kinds are compared against ase-atmosphere's codes on
    // sky.weather.code.v1 (SkyHostWthrCodeExptSystem, ATM_CONST_WEATHER_KIND_*), as the condition and stage
    // codes of ase-plant, never against a number of this adapter. A port not offered or a record not yet filed
    // leaves the weather unknown and the HUD's bridge draws SHA's; a record that stands with a key missing, twice or
    // out of range is refused.
    weather_ = VivariumWeatherView{};
    uint32_t written = 0u;
    bool codes = false;
    if (!config_.weather_code_port.empty() && port_offered(config_.weather_code_port.c_str())) {
        const HostStatus status = snapshot_all(*host_, config_.weather_code_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written > 1u) {
            return refuse_record(*host_, config_.weather_code_port, organ_records_[1].object_id,
                                 "more than one weather code record");
        }
        if (written == 1u) {
            const KernelHostRecord& record = organ_records_[0];
            weather_.code_clear = record_value(record, kWeatherCodeClear);
            weather_.code_pcloud = record_value(record, kWeatherCodePcloud);
            weather_.code_cloudy = record_value(record, kWeatherCodeCloudy);
            weather_.code_drizzle = record_value(record, kWeatherCodeDrizzle);
            weather_.code_rain = record_value(record, kWeatherCodeRain);
            weather_.code_snow = record_value(record, kWeatherCodeSnow);
            weather_.code_fog = record_value(record, kWeatherCodeFog);
            const double read_codes[] = {weather_.code_clear,   weather_.code_pcloud, weather_.code_cloudy,
                                         weather_.code_drizzle, weather_.code_rain,   weather_.code_snow,
                                         weather_.code_fog};
            std::size_t whole_codes = 0u;
            for (const double code : read_codes) {
                whole_codes += whole(code) ? 1u : 0u;
            }
            if (whole_codes != std::size(read_codes)) {
                return refuse_record(*host_, config_.weather_code_port, record.object_id,
                                     "weather codes incomplete: the seven kinds come together as whole codes");
            }
            codes = true;
        }
    }
    // THE HOLD CASES OF THE DEBUG MODE (B2155): one record per case, its one key the name of the case and its value
    // the code ATM_CONST_WTH_HOLD_* the hold request carries. The view keeps no list of cases: what the port
    // offers is what a weather jump can name. A record without exactly one whole code is refused.
    if (!config_.weather_hold_port.empty() && port_offered(config_.weather_hold_port.c_str())) {
        uint32_t held = 0u;
        const HostStatus status = snapshot_all(*host_, config_.weather_hold_port, organ_records_, held);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        for (uint32_t at = 0u; at < held; ++at) {
            const KernelHostRecord& record = organ_records_[at];
            if (record.value_count != 1u || !whole(record.values[0].value)) {
                return refuse_record(*host_, config_.weather_hold_port, record.object_id,
                                     "weather hold case: one key, its whole code");
            }
            VivariumWeatherHoldView hold;
            hold.name.assign(record.values[0].key,
                             ase::utils::str_len(record.values[0].key, ase::kernel::HostKeyBytes));
            hold.code = record.values[0].value;
            weather_.holds.push_back(hold);
        }
    }
    if (config_.weather_port.empty() || !port_offered(config_.weather_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    const HostStatus status = snapshot_all(*host_, config_.weather_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    bool current = false;
    bool filed[GODOT_DAY_PHASES] = {};
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        const double period = record_value(record, GODOT_KEY_PERIOD);
        const double kind = record_value(record, kWeatherKeyKind);
        const double temperature = record_value(record, kWeatherKeyTemperature);
        if (std::isnan(period)) {
            const double wind = record_value(record, kWeatherKeyWind);
            if (current) {
                return refuse_record(*host_, config_.weather_port, record.object_id, "more than one current weather");
            }
            if (!whole(kind) || !std::isfinite(temperature) || !std::isfinite(wind) || wind < 0.0) {
                return refuse_record(*host_, config_.weather_port, record.object_id,
                                     "current weather incomplete: the kind, the temperature and the wind from 0 "
                                     "come together");
            }
            weather_.kind = kind;
            weather_.temperature = temperature;
            weather_.wind = wind;
            // the hold ase-atmosphere answered last (B2155): its request number and case code, NaN until one stands
            weather_.held_seq = record_value(record, kWeatherKeyHeldSeq);
            weather_.held_kind = record_value(record, kWeatherKeyHeldKind);
            current = true;
            continue;
        }
        if (!whole(period) || period < static_cast<double>(GODOT_PERIOD_FIRST) ||
            period > static_cast<double>(GODOT_PERIOD_LAST)) {
            return refuse_record(*host_, config_.weather_port, record.object_id, "forecast period out of range");
        }
        const double night = record_value(record, kWeatherKeyNight);
        const double rain_mm = record_value(record, kWeatherKeyRainMm);
        if (!whole(kind) || !std::isfinite(temperature) || !(night == 0.0 || night == 1.0) ||
            !std::isfinite(rain_mm) || rain_mm < 0.0) {
            return refuse_record(*host_, config_.weather_port, record.object_id,
                                 "forecast incomplete: the kind, the temperature, the night as 0 or 1 and the "
                                 "rain from 0 come together");
        }
        const std::size_t slot = static_cast<std::size_t>(period) - static_cast<std::size_t>(GODOT_PERIOD_FIRST);
        if (filed[slot]) {
            return refuse_record(*host_, config_.weather_port, record.object_id, "forecast period twice");
        }
        filed[slot] = true;
        // The coming periods stand in the order the weather port files them: which period comes next is the clock of
        // ase-time, never a rotation of this adapter.
        weather_.forecast.push_back(VivariumWeatherPhaseView{period, kind, night, temperature, rain_mm});
    }
    weather_.known = codes && current;
    weather_.forecast_known = codes && weather_.forecast.size() == GODOT_DAY_PHASES;
    if (!weather_.forecast_known) {
        weather_.forecast.clear();
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
