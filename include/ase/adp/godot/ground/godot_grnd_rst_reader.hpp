#pragma once

/**
 * ASE GODOT ADAPTER - THE READER OF THE GROUND SKIN RASTER PORT
 *
 * @file        godot_grnd_rst_reader.hpp
 * @brief       GodotGrndRstReader - reads the changed tiles of the raster port of the host into a batch of tiles
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 1. ase-pl-ptg exports the height raster of the ground skin
 *              as a raster port of the host, one tile per chunk and drawing level; the host lists the tiles changed
 *              after a revision and reads one tile whole. The reader asks the revision of the port once per tick and
 *              reads only when it moved: the heads changed after the revision it holds, then every changed tile into a
 *              GodotGrndRstBatch, a dropped tile (side 0) as a head without nodes. A tile the host dropped between the
 *              list and the read is skipped, its drop comes with the next revision. A revision below the held one is a
 *              restarted host: the reader starts again at 0 and reads every tile anew. A port the configuration does
 *              not name or the plugin does not offer yet reads as nothing. The reader computes no height, no normal
 *              and no level; it carries no Godot type.
 *
 *              WHY A BATCH AND NOT THE STORE: the host ticks on a thread of its own and hands its views to the main
 *              thread after every tick (GodotHostHandover). The window store of up to HostRasterSideMax squared nodes
 *              per chunk and level is never copied across: only the tiles a tick changed travel, as one batch, and the
 *              store of the main thread lays them down (GodotGrndRstResourceManager::store_batch). A batch the main
 *              thread did not take yet is kept in front of the next one (append_grnd_rst_batch), so no tile is lost.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-02
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/kernel/kernel_host_raster.hpp>
#include <ase/kernel/kernel_types.hpp>

#include <ase/adp/godot/ground_raster/types.hpp>

#include <cstdint>
#include <string>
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

/** The held revision of the raster port and the list the changed heads are read into. */
class GodotGrndRstReader {
public:
    GodotGrndRstReader();

    /**
     * Read the tiles of `port` changed since the held revision onto the end of `batch`. Returns the first status of
     * the host that is neither Ok nor NotFound; Ok also for a port that is not named or not offered, or whose
     * revision did not move.
     */
    ase::kernel::HostStatus read(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                 GodotGrndRstBatch& batch);

    /** The revision of the port whose tiles were all read. */
    [[nodiscard]] uint32_t get_revision() const;

    /** Forget the revision, as a host restart does: the next read takes every tile anew. */
    void clear();

private:
    uint32_t revision_ = 0u;                                // revision of the port whose tiles were all read
    std::vector<ase::kernel::KernelHostRasterTile> heads_;  // heads of the changed tiles, HostRasterTilesMax places
};

}  // namespace ase::adp::godot
