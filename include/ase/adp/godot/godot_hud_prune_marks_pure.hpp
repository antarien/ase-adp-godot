#pragma once

/**
 * ASE GODOT ADAPTER - HUD PRUNE MARKS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_prune_marks_pure.hpp
 * @brief       Which cut mark a tap takes when the hit circles of two marks overlap, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 135 (Jan 27.11. 19:43): the cut marks at the internodes have a
 *              radius of 14 lg and a hit circle of 30 lg, so two marks of near internodes overlap; where a tap lies in
 *              both, the mark nearer to the finger's centre wins. The first mark in drawing order no longer takes the
 *              tap because it was drawn first. PruneMarks::hit asks this function with the marks it drew last.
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

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One cut mark as drawn last: its internode and its centre in mockup units. */
struct PruneMarkSpot {
    uint32_t internode = 0;
    double x = 0.0;
    double y = 0.0;
};

/**
 * The internode of the mark nearest to (`x`, `y`) among `spots` whose centre lies within `radius`; false where no
 * centre lies within it. Of two marks at the same distance the one drawn first keeps the tap.
 */
bool prune_nearest(const std::vector<PruneMarkSpot>& spots, double x, double y, double radius, uint32_t& internode);

}  // namespace ase::adp::godot
