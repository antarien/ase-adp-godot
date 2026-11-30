#pragma once

/**
 * ASE GODOT ADAPTER - THE MARKS OF THE GROUND STATE ON THE GROUND SKIN
 *
 * @file        godot_grnd_rst_mark.hpp
 * @brief       mark_raster - the levelled discs and the brook beds the skin shader paints, judged on the window store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. The marks of the ground state (bare soil where ase-terrain
 *              levelled the disc of a patch, wet gravel in a brook's bed) read the height of the ground from the bytes
 *              the window store holds for the skin texture (GodotGrndRstResourceManager::get_height), never from a
 *              vertex of a mesh. A disc is levelled when the ground at its centre lies within
 *              GODOT_GROUND_LEVEL_TOLERANCE_M of its levelled height, so a disc ase-terrain has not levelled yet stays
 *              grass; a bed is marked wherever it is laid. The shader of the skin (ground_clip.gdshader) receives the
 *              discs and beds that hold as uniform arrays of GODOT_GRND_MARK_DISCS_MAX and GODOT_GRND_MARK_BEDS_MAX
 *              entries and paints every fragment inside a disc or a bed; what lies past an array is counted in
 *              `beyond`, so the caller names it. The unit carries no Godot type, so the tests hold it without an
 *              engine.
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

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The marks one frame hands the skin shader: the levelled discs and the beds, packed as its arrays take them. */
struct GodotGrndRstMarks {
    std::vector<float> discs;   // per levelled disc GODOT_GRND_MARK_DISC_FLOATS floats: centre east, centre north, radius
    std::vector<float> beds;    // per bed GODOT_GRND_MARK_BED_FLOATS floats: one end east and north, the other end
    std::vector<float> halves;  // per bed half its width, metres
    uint32_t beyond = 0u;       // levelled discs and beds past the arrays of the shader, drawn without their mark
};

/**
 * The marks of `discs` and `beds` on the ground of `store` into `out`: every disc whose centre the store holds within
 * GODOT_GROUND_LEVEL_TOLERANCE_M of its levelled height, and every bed, up to the arrays of the shader. Replaces what
 * `out` held.
 *
 * @return the discs marked levelled
 */
uint32_t mark_raster(const GodotGrndRstResourceManager& store, const std::vector<PlantGroundDisc>& discs,
                     const std::vector<PlantGroundBed>& beds, GodotGrndRstMarks& out);

/** Whether two sets of marks paint the same ground: the shader is handed new arrays only when they differ. */
bool same_marks(const GodotGrndRstMarks& one, const GodotGrndRstMarks& other);

}  // namespace ase::adp::godot
