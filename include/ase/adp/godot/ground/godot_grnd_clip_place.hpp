#pragma once

/**
 * ASE GODOT ADAPTER - THE PLACE OF EVERY DRAWING LEVEL OF THE GROUND SKIN IN THE FRAME
 *
 * @file        godot_grnd_clip_place.hpp
 * @brief       GodotGrndClipPlace - the window, origin, cells and coarser neighbour one level of the skin draws with
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. The vertex shader of the skin (ground_clip.gdshader)
 *              lays the world place of a node from its number in the window, the south-west chunk of the window and
 *              the cells per chunk, and blends at the outer edge of a ring into the next coarser level. This unit
 *              reads those numbers off the window store as it stands in the frame: the window and the side of every
 *              level as the port laid them, the centre the view set. It computes no height, no normal and no level;
 *              a level whose first tile has not come yet has no place, and a level without a coarser one that holds
 *              tiles does not blend. The unit carries no Godot type, so the tests hold it without an engine.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <cstdint>

namespace ase::adp::godot {

/** The numbers one level's material takes in a frame, as the uniforms of ground_clip.gdshader name them. */
struct GodotGrndClipPlace {
    int32_t cells = 0;          // clip_cells: cells per chunk side of the level, its tile side less one
    int32_t window = 0;         // clip_window: chunks per window side of the level
    int32_t first_x = 0;        // clip_first.x: chunk east of the south-west chunk of the window
    int32_t first_z = 0;        // clip_first.y: chunk north of the south-west chunk of the window
    uint32_t reach = 0u;        // chunks the window reaches from its centre, the hole of the next coarser ring
    uint32_t coarse = 0u;       // the level it blends into; itself while it does not blend
    int32_t coarse_cells = 0;   // coarse_cells
    int32_t coarse_window = 0;  // coarse_window
    int32_t coarse_first_x = 0; // coarse_first.x
    int32_t coarse_first_z = 0; // coarse_first.y
    int32_t ratio = 1;          // clip_ratio: cells of the level per cell of the coarser one
    int32_t morph = 0;          // morph_coarse: 1 while the ring blends into the coarser level
};

/**
 * The place of `level` in the frame around the centre chunk (centre_x, centre_z). False while the level has no window
 * or no tile came for it yet. The level blends into level + 1 only when that level has a window and a side and its
 * cells divide the cells of this level, so a node of the coarser level lies on a node of this one.
 */
bool clip_place_of(const GodotGrndRstResourceManager& store, uint32_t level, int32_t centre_x, int32_t centre_z,
                   GodotGrndClipPlace& out);

}  // namespace ase::adp::godot
