/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE SKY'S MEASURED PARTS
 *
 * @file        godot_vivarium_hud_place_sky.cpp
 * @brief       sky_place_lines: the place lines of the SURA date, its fan, the ring ends and the calendar sheet
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2, see godot_vivarium_hud_place_sky.hpp; cut from
 *              VivariumView::note_hud_places (godot_vivarium_hud_place.cpp), which calls it after the sky band.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_sky.hpp>
#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_line.hpp>

#include <cstdint>

namespace ase::adp::godot {

void sky_place_lines(const VivariumHud& hud, const ::godot::Transform2D& frame, std::vector<std::string>& lines) {
    const std::string none;
    // The SURA date a finger lights the fan through, and the fan while it is lit (EXT_2 row 3a, T06): the fan comes
    // when a number of the date changes or a finger stands over it, goes after hold and fade; key=<change|finger>;
    // part datefan, because part rack and take are the chips of the action fan.
    ::godot::Rect2 date;
    ::godot::Rect2 date_fan;
    std::string date_fan_key;
    bool date_hidden = true;
    bool date_fan_hidden = true;
    VivariumHudPlaces::date_fan_place(hud, date, date_hidden, date_fan, date_fan_key, date_fan_hidden);
    if (!date_hidden && date.has_area()) {
        lines.push_back(place_line("date", UINT32_MAX, none, frame, date));  // a finger lights the fan
    }
    if (!date_fan_hidden) {
        lines.push_back(place_line("datefan", UINT32_MAX, date_fan_key, frame, date_fan));
    }
    // The ends of the three rings of the sky arc and the room kept round the frames per second (EXT_2 row 2a, T05):
    // key=<ring>_<kept|open>, kept where that room ended the ring, open where it left the picture.
    ::godot::Rect2 ring_ends[GODOT_ARC_RINGS];
    bool ring_kept[GODOT_ARC_RINGS] = {};
    ::godot::Rect2 rate_keep;
    bool ends_hidden = true;
    VivariumHudPlaces::ring_end_places(hud, ring_ends, ring_kept, rate_keep, ends_hidden);
    if (!ends_hidden) {
        for (uint32_t slot = 0u; slot < GODOT_ARC_RINGS; ++slot) {
            const std::string end_key = std::to_string(slot) + (ring_kept[slot] ? "_kept" : "_open");
            lines.push_back(place_line("ringend", UINT32_MAX, end_key, frame, ring_ends[slot]));
        }
        lines.push_back(place_line("ratekeep", UINT32_MAX, none, frame, rate_keep));
    }
    // The calendar sheet as drawn while the mode sky shows it: no tap target, the box List 1.4 row Z123 is judged on.
    ::godot::Rect2 sheet;
    if (VivariumHudPlaces::sheet_place(hud, sheet)) {
        lines.push_back(place_line("sheet", UINT32_MAX, none, frame, sheet));
    }
}

}  // namespace ase::adp::godot
