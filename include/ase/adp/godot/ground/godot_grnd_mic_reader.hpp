#pragma once

/**
 * ASE GODOT ADAPTER - THE READER OF THE MICRO PARTS OF THE GROUND SKIN RASTER
 *
 * @file        godot_grnd_mic_reader.hpp
 * @brief       GodotGrndMicReader - lays the micro parts of a chunk into one tile of the finest level of the batch
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR P.6 point 7. At the finest level a chunk whose 16 micro tiles all
 *              landed is filed by ase-pl-ptg as 16 parts of 65 x 65 nodes on a raster port of its own
 *              (ptg.terrain.raster.mic.v1), keyed on the grid of the micro tiles, and the tile of the whole chunk at
 *              that level is dropped on the raster port in the same pass. The reader reads the changed parts of
 *              that port with a GodotGrndRstReader of its own, lays every part at its column and row into one tile
 *              of 4 x 64 + 1 nodes per side per chunk, and appends one tile per chunk a pass touched to the batch of
 *              the raster port. Neighbouring parts share their rim nodes at the same height; a hole byte names the
 *              cell to the north-east of its node, so a part gives the hole bytes of its own 64 x 64 cells only.
 *
 *              WHY ONE TILE PER CHUNK AND NOT 16: the window store keeps one layer per chunk and level, and the
 *              drawing, the picking and the water lay read that layer. A whole tile through the same batch keeps the
 *              store, the hand-over between the threads and every reader as they are.
 *
 *              WHO OWNS THE TILE OF A CHUNK. A chunk the reader holds parts of is the micro port's: a drop of the
 *              finest level the raster port lists for it is taken out of the batch, since the parts lay that layer.
 *              A dropped part gives the chunk up: the reader appends the drop of the chunk's tile, unless the raster
 *              port laid a tile of the chunk at that level in the same pass, which is the chunk going back to one
 *              tile.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-11-30
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/kernel/kernel_types.hpp>

#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/** The revision of the micro raster port and the tiles of the finest level its parts lay, per chunk. */
class GodotGrndMicReader {
public:
    /**
     * Read the parts of `port` changed since the held revision and lay them into `batch`, the batch the raster port
     * was read onto in the same pass; `macro_first` is the first head that pass appended. Returns the first status of
     * the host that is neither Ok nor NotFound; Ok also for a port that is not named or not offered.
     */
    ase::kernel::HostStatus read(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                 GodotGrndRstBatch& batch, size_t macro_first);

    /**
     * Lay `parts`, as the micro port read gives them, into `batch` (see the head of this file). Returns the parts
     * laid or dropped; a part of another level, of a side the tile cannot hold, or whose blocks end before its
     * head is left out, and the walk stops at the first head without its nodes.
     */
    uint32_t assemble(const GodotGrndRstBatch& parts, GodotGrndRstBatch& batch, size_t macro_first);

    /** Whether the reader holds parts of the chunk. */
    [[nodiscard]] bool holds_chunk(int32_t chunk_x, int32_t chunk_z) const;

    /** Forget the revision and every tile, as a host restart does: the next read takes every part anew. */
    void clear_all();

private:
    /** The tile of the finest level one chunk's parts lay. */
    struct Tile {
        uint32_t side = 0u;            // nodes per tile side: GODOT_GRND_MIC_PARTS x (part side - 1) + 1
        std::vector<float> heights;    // side x side heights, row by row
        std::vector<uint8_t> normals;  // side x side x HostRasterNormalBytes normal bytes
        std::vector<uint8_t> holes;    // side x side hole bytes
    };

    /** The key of a chunk in tiles_. */
    static uint64_t key_of(int32_t chunk_x, int32_t chunk_z);

    /** Note a chunk the pass touched, once, in the order of its first touch. */
    void touch(int32_t chunk_x, int32_t chunk_z);

    GodotGrndRstReader reader_;                    // the revision of the micro port and its read buffers
    GodotGrndRstBatch parts_;                      // the parts of one read, laid and emptied in the same pass
    std::unordered_map<uint64_t, Tile> tiles_;     // per chunk the tile its parts lay
    std::vector<int32_t> touched_x_;               // chunk x of every chunk the pass touched, in order
    std::vector<int32_t> touched_z_;               // chunk z of every chunk the pass touched, in order
};

}  // namespace ase::adp::godot
