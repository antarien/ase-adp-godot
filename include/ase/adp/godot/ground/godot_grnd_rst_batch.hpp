#pragma once

/**
 * ASE GODOT ADAPTER - THE BATCH OF CHANGED TILES OF THE GROUND SKIN RASTER
 *
 * @file        godot_grnd_rst_batch.hpp
 * @brief       GodotGrndRstBatch - the tiles one or more ticks changed, as they travel from the host thread to a store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 1. The reader of the raster port (godot_grnd_rst_reader_class.hpp)
 *              reads every tile a tick changed into one batch; a store lays the batch down
 *              (GodotGrndRstResourceManager::store_batch).
 *
 *              WHY A BATCH AND NOT THE STORE: the host ticks on a thread of its own and hands its views to the main
 *              thread after every tick (GodotHostHandover). The window store of up to HostRasterSideMax squared nodes
 *              per chunk and level is never copied across: only the tiles a tick changed travel, as one batch, and the
 *              host thread lays them into the store buffer the front draws next (lay_back_store, a numbered log of the
 *              batches one of the two buffers lacks), so no tile is lost and the frame call only swaps the buffer in.
 *              append_grnd_rst_batch joins two batches in the order of their ticks.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-07
 * @modified    2026-12-07
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/kernel/kernel_host_raster_tile.hpp>

#include <ase/adp/godot/ground_raster/types.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/**
 * The tiles one or more ticks changed, in the order the port listed them: one head per tile, and for every head with
 * a side its side x side heights and hole bytes and HostRasterNormalBytes normal bytes per node, tile after tile.
 */
struct GodotGrndRstBatch {
    bool reset = false;                                    // the host restarted: every tile of the store goes first
    std::vector<ase::kernel::KernelHostRasterTile> heads;  // the changed tiles; side 0 = dropped, no nodes follow
    std::vector<float> heights;                            // the heights of every head with a side, row by row
    std::vector<uint8_t> normals;                          // the normal bytes of every head with a side
    std::vector<uint8_t> holes;                            // the hole bytes of every head with a side
    float morph_m = 0.0f;                                  // the blend band of the skin read since the last hand-over (ptg.ground.skin.v1), metres; 0 = none read
    float chunk_m = 0.0f;                                  // the edge of one chunk read beside it, metres; 0 = none read
    float tile_m = 0.0f;                                   // the edge of one levelling tile read beside it (TER_CONST_FLAT_TILE_M), metres; 0 = none read
    std::vector<uint32_t> reaches =                        // per drawing level the reach of its window read beside it, chunks
        std::vector<uint32_t>(ase::kernel::HostRasterLevelsMax, GODOT_GRND_RST_REACH_NONE);  // NONE = no record named the level
};

/**
 * Lay `newer` behind `older` and leave `newer` empty: the tiles of an earlier tick stay in front of a later one. A
 * `newer` with reset set replaces `older` whole, since its restart empties the store of every earlier tile anyway.
 */
void append_grnd_rst_batch(GodotGrndRstBatch& older, GodotGrndRstBatch& newer);

}  // namespace ase::adp::godot
