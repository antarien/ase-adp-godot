#pragma once

/**
 * ASE GODOT ADAPTER - THE WEATHER LINE OF THE PLACE SET, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_weather_pure.hpp
 * @brief       The kind the place set names the weather group by, and the line of the weather at each change
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1372: the sky band's weather group carries the key
 *              <kind>_<wind> (SkyBand::weather_place), the wind written to one decimal, which steps nearly every
 *              second. VivariumView::note_hud_places compares the place set as one joined text, so the wind in the
 *              key rewrote every place line at each step (run 12:22 to 12:29 of 2026-12-01: 411 sets, the weather
 *              line the only one that differed). The set names the group by its kind; the key with the wind stands
 *              in one line at each change, with the key it replaces and the frames that one held, so no step of the
 *              wind is lost and none rewrites the set. VivariumHudState::hud_weather_ keeps the key last written.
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

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/** The weather key last written and the frames it held since (B1372), kept in VivariumHudState::hud_weather_. */
struct WeatherSeen {
    std::string key;      // <kind>_<wind> last written, `out` while the group was gone, empty before the first
    uint32_t frames = 0;  // frames the key held since it was written
};

/** The kind of a weather key `<kind>_<wind>` (SkyBand::weather_place): the place set names the weather group by its
 *  kind only, so a step of the wind moves no place and rewrites no set. */
std::string weather_kind(const std::string& key);

/** The weather line, written at change: `shown` whether the sky band's group stands, `key` its `<kind>_<wind>`,
 *  `seen` the key last written with its frames. A frame with the same key counts and returns ""; a new key returns
 *  `debug weather key=<now> was=<before> held=<frames>`, the key `out` while the group is gone, and starts the count
 *  anew. */
std::string weather_line(bool shown, const std::string& key, WeatherSeen& seen);

}  // namespace ase::adp::godot
