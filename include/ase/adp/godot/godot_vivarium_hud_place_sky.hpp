#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE SKY'S MEASURED PARTS
 *
 * @file        godot_vivarium_hud_place_sky.hpp
 * @brief       The place lines of the sky's measured parts: the SURA date and its fan, the ring ends, the sheet
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2: VivariumView::note_hud_places (godot_vivarium_hud_place.cpp)
 *              names every place the window acceptance taps; beside the taps it names the parts of the sky the
 *              acceptance measures and never taps: the SURA date a finger lights the fan through and the fan while it
 *              is lit (row 3a, T06), the ends of the three rings of the sky arc and the room kept round the frames per
 *              second (row 2a, T05), and the calendar sheet while the mode sky shows it (List 1.4 row Z123: a mode
 *              picture without debug_on writes no `debug drawn` set, so the sheet's box comes as a place line). These
 *              lines read only VivariumHudPlaces and write only `lines`, so they stand in a unit of their own; the
 *              weather group stays with the view, since its wind line is view state (hud_weather_).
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

#include <ase/adp/godot/godot_hud_compose.hpp>

#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** Appends to `lines` the place lines of the sky's measured parts of `hud` under `frame`: `date` and `datefan
 *  key=<change|finger>`, `ringend key=<ring>_<kept|open>` and `ratekeep`, and `sheet` while the mode sky shows the
 *  calendar sheet; a part that does not stand adds no line. */
void sky_place_lines(const VivariumHud& hud, const ::godot::Transform2D& frame, std::vector<std::string>& lines);

}  // namespace ase::adp::godot
