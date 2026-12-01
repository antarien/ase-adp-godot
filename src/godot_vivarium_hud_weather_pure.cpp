/**
 * ASE GODOT ADAPTER - THE WEATHER LINE OF THE PLACE SET, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_weather_pure.cpp
 * @brief       The kind of a weather key and the weather line at each change
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG and register B1372, see godot_vivarium_hud_weather_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B1372
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_weather_pure.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

std::string weather_kind(const std::string& key) {
    // The wind is written as a decimal with no underscore, so the last underscore parts the kind from the wind.
    const size_t cut = key.rfind('_');
    return cut == std::string::npos ? key : key.substr(0, cut);
}

std::string weather_line(bool shown, const std::string& key, WeatherSeen& seen) {
    const std::string now = shown ? key : std::string("out");
    if (now == seen.key) {
        seen.frames += 1u;
        return std::string();
    }
    const std::string line = "debug weather key=" + now + " was=" + (seen.key.empty() ? std::string("out") : seen.key) +
                             " held=" + std::to_string(seen.frames);
    seen.key = now;
    seen.frames = 1u;
    return line;
}

}  // namespace ase::adp::godot
