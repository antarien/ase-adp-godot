#pragma once

/**
 * ASE GODOT ADAPTER - THE GROUND BLOCKS IN THE SCENE
 *
 * @file        godot_ground_block_scene.hpp
 * @brief       fill_plant_ground_blocks, ground_block_line - the gallery ground drawn per block and the line of each write
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28 points 3, 7 and 8: the gallery ground mesh stands under
 *              GODOT_PLANT_GROUND as one child MeshInstance3D per block of GODOT_GROUND_BLOCK_M. A change of shape
 *              builds anew only the blocks rebuild_ground_blocks reaches; each block built anew carries the marks
 *              of mark_ground, the shares of mix_ground and the material the whole ground is drawn in, and a block
 *              that draws no cell any more leaves the scene. Every write names what it did in one line
 *              (ground_block_line): blocks built and dropped, cells, vertices and the microseconds it took.
 *
 *              WHERE THE BODY STANDS: in godot_plant_ground_mesh.cpp beside send_ground_patch. The line it logs is
 *              ground_block_line of godot_plant_ground_block.hpp, which needs no engine, so the host test judges it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_018
 * @category    render/pipeline/stage
 * @usecase     usecase:101266 - mesh the ground cells
 * @actor       Terrain Mesh Tessellator (TERRMESTES)
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.00.00002 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/godot_plant_ground_block.hpp>

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/node3d.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/**
 * Draws the gallery ground of `samples` and `cells` per block under GODOT_PLANT_GROUND of `scene` (T.28 point 3):
 * the cells whose shape changed since the cells `blocks` was last built from move their corners
 * (ground_cells_moved), every sample when `blocks` holds no block yet, and rebuild_ground_blocks builds anew only
 * the blocks they reach. Each block built anew gets the marks of `discs` and `beds`, the mix and gallery shares of
 * its samples and `material`, whose grid lines stand `step_m` apart, on its own child mesh; the child of a dropped
 * block leaves the scene, every other child keeps its mesh. `write` names what the call did, with its duration.
 */
void fill_plant_ground_blocks(::godot::Node3D* scene, const std::vector<VivariumTerrainView>& samples,
                              const std::vector<VivariumGroundCellView>& cells,
                              const std::vector<PlantGroundBlock>& discs, const std::vector<PlantGroundBed>& beds,
                              float step_m, const ::godot::Ref<::godot::Material>& material,
                              PlantGroundBlocks& blocks, PlantGroundBlockWrite& write, uint64_t& usec);

}  // namespace ase::adp::godot
