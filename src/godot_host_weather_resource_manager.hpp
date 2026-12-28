#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_weather_resource_manager.hpp
 * @brief       GodotHostResourceManager weather - the keys of the weather, weather code and forecast records
 * @description The keys of the current weather record, the forecast records and the weather code record that
 *              ase-pl-sky files from ase-atmosphere. They stood in the anonymous namespace of
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) declares them
 *              here, private to the parts under src, read by GodotHostResourceManager::read_weather in
 *              godot_host_weather_resource_manager.cpp, every name, value and comment unchanged.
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
 *   read_weather()               Weather ports (ase-pl-sky)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ weather_       │ <─────── │ current, forecast records          │
 *   │ weather codes  │ <─────── │ code record, hold cases            │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

namespace ase::adp::godot {

/**
 * THE KEYS OF THE WEATHER PORTS (N0449, usecase:5606 observe the sky): the current record carries kind,
 * temperature, wind and the hold ase-atmosphere answered last; a forecast record kind, temperature, night and rain
 * of one coming period; the code record the seven kinds of ase-atmosphere. Only this unit reads them, so they stand
 * here and not in types.hpp.
 */
inline constexpr const char* kWeatherKeyKind = "kind";                // weather record: ATM_WEATHER_KIND (SKY_HOST_KEY_KIND of ase-pl-sky)
inline constexpr const char* kWeatherKeyTemperature = "temperature";  // weather record: degrees Celsius (SKY_HOST_KEY_TEMPERATURE of ase-pl-sky)
inline constexpr const char* kWeatherKeyWind = "wind";                // current record: ATM_WIND_MEAN_SPEED, the 10 min mean wind, m/s from 0 (SKY_HOST_KEY_WIND of ase-pl-sky)
inline constexpr const char* kWeatherKeyHeldSeq = "held_seq";         // current record: ATM_WTH_HOLD_HELD_SEQ, the hold request ase-atmosphere took last (SKY_HOST_KEY_HELD_SEQ, B2155)
inline constexpr const char* kWeatherKeyHeldKind = "held_kind";       // current record: ATM_WTH_HOLD_HELD_KIND, its ATM_CONST_WTH_HOLD_* code (SKY_HOST_KEY_HELD_KIND)
inline constexpr const char* kWeatherKeyNight = "night";              // forecast record: 1 when the middle of the period lies under the horizon
inline constexpr const char* kWeatherKeyRainMm = "rain_mm";           // forecast record: the millimetres that fall in the period, from 0
inline constexpr const char* kWeatherCodeClear = "clear";             // code record: ATM_CONST_WEATHER_KIND_CLEAR
inline constexpr const char* kWeatherCodePcloud = "pcloud";           // code record: ATM_CONST_WEATHER_KIND_PCLOUD
inline constexpr const char* kWeatherCodeCloudy = "cloudy";           // code record: ATM_CONST_WEATHER_KIND_CLOUDY
inline constexpr const char* kWeatherCodeDrizzle = "drizzle";         // code record: ATM_CONST_WEATHER_KIND_DRIZZLE
inline constexpr const char* kWeatherCodeRain = "rain";               // code record: ATM_CONST_WEATHER_KIND_RAIN
inline constexpr const char* kWeatherCodeSnow = "snow";               // code record: ATM_CONST_WEATHER_KIND_SNOW
inline constexpr const char* kWeatherCodeFog = "fog";                 // code record: ATM_CONST_WEATHER_KIND_FOG

}  // namespace ase::adp::godot
