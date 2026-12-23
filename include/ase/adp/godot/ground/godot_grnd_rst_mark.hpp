#pragma once

/**
 * ASE GODOT ADAPTER - THE MARKS OF THE GROUND STATE ON THE GROUND SKIN
 *
 * @file        godot_grnd_rst_mark.hpp
 * @brief       mark_raster - the levelled discs and the brook beds the skin shader paints, judged on the window store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. The marks of the ground state (bare soil where ase-terrain
 *              levelled the disc of a patch, wet gravel in a brook's bed) read the height of the ground from the bytes
 *              the window store holds for the skin texture (GodotGrndRstResourceManager::get_height), never from a
 *              vertex of a mesh. A block of whole levelling tiles is levelled when the ground at its centre lies
 *              within GODOT_GROUND_LEVEL_TOLERANCE_M of its levelled height, so a block ase-terrain has not levelled
 *              yet stays grass; a bed is marked wherever it is laid. The shader of the skin (ground_clip.gdshader)
 *              receives the blocks and beds that hold as uniform arrays of GODOT_GRND_MARK_BLOCKS_MAX and
 *              GODOT_GRND_MARK_BEDS_MAX entries and paints every fragment inside a block or a bed; what lies past an array is counted in
 *              `beyond`, so the caller names it. The unit carries no Godot type, so the tests hold it without an
 *              engine.
 *
 *              THE STAB AT A CORNER (T.25 point 5, T.29): the same unit judges the two marks of a stab verb. The
 *              corner of the levelling raster nearest the finger (ground_flat_corner) is the snap ase-terrain lays a
 *              stab on, so the arrow of the GroundReticle points where the stab lands; a grey tile of the class store
 *              (ground_flat_grey) is the one the arrow turns DOMAIN_ALERT over and a tap there sends nothing.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-09
 * @version     00.00.01.00003 [init]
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

constexpr float GODOT_GROUND_FLAT_CLASS_MAX = 255.0f;  // the highest class a byte holds, RNDR_GRND_FLAT_GREY

/** The marks one frame hands the skin shader: the levelled blocks and the beds, packed as its arrays take them. */
struct GodotGrndRstMarks {
    std::vector<float> discs;   // per levelled block GODOT_GRND_MARK_BLOCK_FLOATS floats: centre east, centre north, half side
    std::vector<float> beds;    // per bed GODOT_GRND_MARK_BED_FLOATS floats: one end east and north, the other end
    std::vector<float> halves;  // per bed half its width, metres
    uint32_t beyond = 0u;       // levelled discs and beds past the arrays of the shader, drawn without their mark
};

/**
 * The marks of `discs` and `beds` on the ground of `store` into `out`: every block whose centre the store holds within
 * GODOT_GROUND_LEVEL_TOLERANCE_M of its levelled height, and every bed, up to the arrays of the shader. Replaces what
 * `out` held.
 *
 * @return the blocks marked levelled
 */
uint32_t mark_raster(const GodotGrndRstResourceManager& store, const std::vector<PlantGroundBlock>& discs,
                     const std::vector<PlantGroundBed>& beds, GodotGrndRstMarks& out);

/** Whether two sets of marks paint the same ground: the shader is handed new arrays only when they differ. */
bool same_marks(const GodotGrndRstMarks& one, const GodotGrndRstMarks& other);

/**
 * Whether the levelling tile under (x, z) is grey in the class store `flats`: its class, read at the south-west node
 * of the cell without blending, stands at GODOT_GROUND_FLAT_CLASS_MAX (RNDR_GRND_FLAT_GREY of ase-render-data: rock
 * under a thin earth, a mouth, a stem, roots or a building; T.25 point 3). A place whose chunk carried no classes yet
 * is not grey: ase-terrain judges the stab itself. The GroundReticle draws its arrow in DOMAIN_ALERT there, and a tap
 * of a stab verb there sends nothing (T.25 point 5).
 */
bool ground_flat_grey(const GodotGrndRstResourceManager& flats, double x, double z);

/**
 * The corner of the levelling raster of edge `tile_m` nearest (x, z), world metres, into (corner_x, corner_z); false
 * without an edge. The same snap ase-terrain lays a stab on (TerrainMutVtxSystem), so the arrow points where the stab
 * lands.
 */
bool ground_flat_corner(double x, double z, double tile_m, double& corner_x, double& corner_z);

}  // namespace ase::adp::godot
