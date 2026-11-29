/**
 * ASE GODOT ADAPTER - HUD PRUNE MARKS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_prune_marks_pure.cpp
 * @brief       Which cut mark a tap takes when the hit circles of two marks overlap
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 135, see godot_hud_prune_marks_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100365 - prune a branch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_prune_marks_pure.hpp>

namespace ase::adp::godot {

bool prune_nearest(const std::vector<PruneMarkSpot>& spots, double x, double y, double radius, uint32_t& internode) {
    // squared distances: the order of two distances is the order of their squares, no root is needed
    const double reach = radius * radius;
    bool found = false;
    double best = 0.0;
    for (const PruneMarkSpot& spot : spots) {
        const double dx = spot.x - x;
        const double dy = spot.y - y;
        const double away = dx * dx + dy * dy;
        if (away <= reach && (!found || away < best)) {
            found = true;
            best = away;
            internode = spot.internode;
        }
    }
    return found;
}

}  // namespace ase::adp::godot
