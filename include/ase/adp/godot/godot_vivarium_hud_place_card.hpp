#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE MEASURED CARDS AND CHAINS
 *
 * @file        godot_vivarium_hud_place_card.hpp
 * @brief       The place lines of the pearl chains, the card Conforto, the skill rings, the plant card and CORPO's rows
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2: VivariumView::note_hud_places (godot_vivarium_hud_place.cpp)
 *              names every place the window acceptance taps; beside the taps it names the drawn parts the acceptance
 *              measures on the cards: every line piece and pearl of the pearl chains (rows 10, 11, 12, T03), the card
 *              Conforto with the scale's verdict (row 9, T08), the squares of the skill rings (row 204, T13), the boxes
 *              of the plant card with the leader's knee and both ring numbers (rows 12, 13d, T09) and every shown row
 *              of CORPO, which a tap opens alone (Anhang A R1). These lines read only VivariumHudPlaces and write only
 *              `lines`, so they stand in a unit of their own, as the sky's measured parts do
 *              (godot_vivarium_hud_place_sky.cpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-03
 * @modified    2026-12-03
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

/** Appends to `lines` the place lines of the measured cards and chains of `hud` under `frame`: `chainline` and
 *  `chainbead key=<chain>_<n>`, `warmth key=inside|outside`, `skillring index=<n>`, `focuscard index=<n>`,
 *  `focusknee` and `ringnum key=water|growth`, and `bodyrow index=<n>`; a part that does not stand adds no line. */
void card_place_lines(const VivariumHud& hud, const ::godot::Transform2D& frame, std::vector<std::string>& lines);

}  // namespace ase::adp::godot
