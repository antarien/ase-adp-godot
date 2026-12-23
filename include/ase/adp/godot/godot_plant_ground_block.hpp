#pragma once

/**
 * ASE GODOT ADAPTER - BLOCKS OF THE GROUND MESH
 *
 * @file        godot_plant_ground_block.hpp
 * @brief       ground_block_key, rebuild_ground_blocks, split_ground_blocks - the blocks of the ground mesh and their inputs
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28 points 2, 3 and 7: the gallery ground mesh is held in blocks of
 *              GODOT_GROUND_BLOCK_M, and a change of shape rebuilds only the blocks its reach touches. A cell
 *              belongs to the block of its south-west corner sample; the reach of a set of moved samples is every
 *              cell one of whose four corners moved, so the blocks of those cells are the blocks to build anew,
 *              and every other block keeps its vertices bit for bit (T.28 point 6).
 *
 *              EACH BLOCK IS A GROUND SURFACE OF ITS OWN: it holds a PlantGroundSurface, so a change of height
 *              alone is written into the block in place by patch_ground (P0690) and a change of shape lays the
 *              block anew. split_ground_blocks hands every block the samples in the order of its slots and the
 *              cells it draws, the two lists patch_ground and mix_ground pair with the block's surface.
 *
 *              WHERE THE BODIES STAND: in godot_plant_ground_build.cpp beside build_ground, which builds the ground
 *              per block; this header stands apart so the scene and the host test reach the keying without
 *              godot_plant_ground.hpp, which the whole adapter includes.
 *
 *              NO GODOT TYPE: plain numbers in, plain keys out, like godot_plant_ground.hpp, so the host test
 *              judges the keying without an engine.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_018
 * @category    render/pipeline/stage
 * @usecase     usecase:101266 - mesh the ground cells
 * @actor       Terrain Mesh Tessellator (TERRMESTES)
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.00.00003 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_plant_ground.hpp>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ase::adp::godot {

/**
 * The gallery ground mesh held per block (T.28 point 3): the surface of every block that draws a cell, keyed by
 * ground_block_key - its arrays, its slots, the cells it draws and, once Godot holds it, the bytes a patch writes -
 * the block each drawn cell stood in when it was last built, and the cells the blocks were last built from.
 * revision counts every write that built a block anew, dropped one or moved a vertex in place (P0692), so a reader
 * that derived a place from a block knows it moved. The proof that this side codes a surface format as Godot does
 * belongs to the format, not to a block: a block laid anew in a proven format reads nothing back from the GPU.
 */
struct PlantGroundBlocks {
    std::unordered_map<uint64_t, PlantGroundSurface> surfaces;
    std::unordered_map<uint32_t, uint64_t>           block_of_cell;
    std::vector<VivariumGroundCellView>              cells;
    uint64_t                                         revision = 0u;
    std::unordered_set<uint64_t>                     coded_formats;  // the surface formats code_ground_streams made byte for byte as Godot did, for every block (B1157)
};

/** What one partial write of the blocks did (T.28 point 7), the numbers its log line names. */
struct PlantGroundBlockWrite {
    uint32_t blocks = 0u;    // blocks built anew
    uint32_t dropped = 0u;   // blocks that draw no cell any more and left the mesh
    uint32_t patched = 0u;   // blocks whose moved vertices were written in place (P0690)
    uint32_t cells = 0u;     // cells the blocks built anew draw
    uint32_t vertices = 0u;  // vertices the blocks built anew hold
    std::vector<uint64_t> laid;  // the keys of the blocks built anew, in the order they were built
};

/**
 * The inputs of one block as its surface pairs them: the samples in the order of the block's slots, so samples[i]
 * is the sample of slots[i], and the cells the block draws in the order of the cell list.
 */
struct PlantGroundBlockInput {
    std::vector<VivariumTerrainView>    samples;
    std::vector<VivariumGroundCellView> cells;
};

/**
 * The corner samples of every cell whose shape changed from `before` to `after`, written to `moved` after clearing
 * it: a cell new in `after`, a cell gone from it, and a cell of the same object id whose corners or kind differ
 * (its corners of both lists). A cell the same in both adds nothing, so every block that holds only such cells
 * keeps its vertices bit for bit (T.28 point 6). Returns the number of samples in `moved`.
 */
uint32_t ground_cells_moved(const std::vector<VivariumGroundCellView>& before,
                            const std::vector<VivariumGroundCellView>& after, std::unordered_set<uint32_t>& moved);

/**
 * Builds anew only the blocks the moved samples reach (T.28 point 3): the blocks of the cells of `cells` with a
 * moved corner, and the blocks the cells of the last build with a moved corner stood in, so a cell that left takes
 * its block along. Each such block is laid anew by lay_ground_block; a block that draws no cell any more leaves
 * `blocks`. Every other block keeps its surface untouched. The cells and the block of every cell are then those of
 * `cells`, and revision rises once when a block was built or dropped. `write` is set to what the call did; returns
 * the blocks built anew.
 */
uint32_t rebuild_ground_blocks(const std::vector<VivariumTerrainView>& samples,
                               const std::vector<VivariumGroundCellView>& cells,
                               const std::unordered_set<uint32_t>& moved, PlantGroundBlocks& blocks,
                               PlantGroundBlockWrite& write);

/**
 * Lays the one block `block` anew from `samples` and `cells` into a fresh surface of `blocks` (build_ground_block)
 * and adds what it did to `write`: a block that draws a cell counts as built with its cells and vertices and its key
 * in `laid`; a block that draws none leaves `blocks` and counts as dropped. The surface holds arrays and slots only;
 * marks, shares, cells and Godot's bytes are laid by the scene.
 *
 * @return the cells drawn
 */
uint32_t lay_ground_block(const std::vector<VivariumTerrainView>& samples,
                          const std::vector<VivariumGroundCellView>& cells, uint64_t block,
                          PlantGroundBlocks& blocks, PlantGroundBlockWrite& write);

/**
 * The inputs of every block `blocks` holds, written to `inputs` after clearing it: the samples of `samples` in the
 * order of the block's slots and the cells of `cells` it draws - every cell whose four corners the terrain port
 * carries, under the block of its south-west corner. A slot whose sample the port no longer carries adds none, so
 * the block's list stands shorter than its slots and patch_ground refuses it: the block is then laid anew.
 *
 * @return the blocks written to `inputs`
 */
uint32_t split_ground_blocks(const std::vector<VivariumTerrainView>& samples,
                             const std::vector<VivariumGroundCellView>& cells, const PlantGroundBlocks& blocks,
                             std::unordered_map<uint64_t, PlantGroundBlockInput>& inputs);

/**
 * The line one write of the ground blocks logs (T.28 point 7): built, dropped and patched blocks, cells, vertices,
 * and the microseconds the write took.
 */
std::string ground_block_line(const PlantGroundBlockWrite& write, uint64_t usec);

/**
 * Appends the surface of the one ground block `block` to `out` (T.28 points 3 and 4): every cell whose south-west
 * corner sample stands in that block, as build_ground lays it - the triangles (sw, se, ne) and (sw, ne, nw) - over
 * vertices of its own surface, one per sample its cells name, in the order the cells first name them. A sample on
 * the rim of the block stands as a vertex in each block whose cells name it, from the same sample, so the two
 * surfaces meet at bit-equal places, normals and coordinates. A cell whose corner the terrain port did not carry is
 * not drawn. Every vertex appends its slot to `slots`.
 *
 * @return the cells drawn
 */
uint32_t build_ground_block(const std::vector<VivariumTerrainView>& samples,
                            const std::vector<VivariumGroundCellView>& cells, uint64_t block, PlantMeshArrays& out,
                            std::vector<PlantGroundSlot>& slots);

/** The key of the ground block that holds the place (x, z), world metres: block column east, block row north. */
uint64_t ground_block_key(double x, double z);

/**
 * The keys of the blocks the moved samples reach, each once, in the order the cells name them: the block of every
 * cell one of whose four corner samples is in `moved`. A cell whose south-west corner names no sample of `samples`
 * keys no block. Returns the number of keys written to `blocks`, which is cleared first.
 */
uint32_t ground_blocks_of_cells(const std::vector<VivariumTerrainView>& samples,
                                const std::vector<VivariumGroundCellView>& cells,
                                const std::unordered_set<uint32_t>& moved, std::vector<uint64_t>& blocks);

}  // namespace ase::adp::godot
