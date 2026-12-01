#pragma once

/**
 * ASE GODOT ADAPTER - HUD WATER MARK PLACES, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_water_places_pure.hpp
 * @brief       Where the water marks stand in the world: along every brook and at every vessel that holds water,
 *              callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 13f and 133 (Jan 27.11. 19:11): water marks never stand on a
 *              fixed point of the screen but in the world near water, at the vessel and at the brook, along a brook
 *              about every 3 to 4 m. They name where a figure fills or draws water. brook_spots lays the places of one
 *              bed evenly about its middle, one spacing apart, so a short brook still carries one at its middle;
 *              vessel_spots lays one place at every vessel of the gear port that holds water, at the body of the
 *              figure that carries it, lifted to the height the vessel hangs at. VivariumView::bridge_water projects
 *              both through the HUD's anchor; a place the camera does not see has no mark.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-01
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_figure_view.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One place of a water mark in world metres, Godot's order (east, up, north). */
struct WaterSpot {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

/**
 * Appends to `out` the places along the bed from (`x`, `z`) to (`end_x`, `end_z`): the whole spacings the bed holds
 * and one place more, spread evenly about the bed's middle. y stays 0: the caller lays the water's face. A bed
 * without length or a spacing not above 0 appends nothing. Returns the places appended.
 */
uint32_t brook_spots(double x, double z, double end_x, double end_z, double spacing, std::vector<WaterSpot>& out);

/**
 * Appends to `out` one place per vessel of `gear` that holds water (vessel and water_l above 0), at the body of
 * the figure of `figures` that bears it, `lift` metres above that body. A vessel whose bearer has no body record
 * has no place. Returns the places appended.
 */
uint32_t vessel_spots(const std::vector<VivariumFigureGearView>& gear, const std::vector<VivariumFigureView>& figures,
                      double lift, std::vector<WaterSpot>& out);

/**
 * The share of a drop filled for perception stage `level` (PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8, EXT_2 13f): `shares`
 * holds SHA's hud_survival_water_known_<stage> from stage 1 on; the stage ase-skill files on flora.skill.v1 picks its
 * row, a stage above the last takes the last. Stage 0 or no row fills nothing. The share stays within 0 and 1.
 */
double water_known_share(const std::vector<double>& shares, uint32_t level);

}  // namespace ase::adp::godot
