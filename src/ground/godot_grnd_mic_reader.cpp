/**
 * ASE GODOT ADAPTER - THE READER OF THE MICRO PARTS OF THE GROUND SKIN RASTER
 *
 * @file        godot_grnd_mic_reader.cpp
 * @brief       GodotGrndMicReader - lays the micro parts of a chunk into one tile of the finest level of the batch
 * @description The parts are read with a GodotGrndRstReader of their own into a batch of their own, laid into the tile
 *              of their chunk and that batch emptied again; then every chunk the pass touched goes onto the batch of
 *              the raster port once, as a whole tile or as its drop. A micro key carries the chunk times 4 plus the
 *              column or the row of the part, as 16 bits with their sign: the chunk is the key divided by 4 rounded
 *              down, the part the rest. See godot_grnd_mic_reader.hpp (PLAN_ASE_VIVARIUM_PHASE_11_TERR P.6 point 7).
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

#include <ase/adp/godot/ground/godot_grnd_mic_reader.hpp>

#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_micro/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster_tile.hpp>

#include <cstddef>
#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

namespace {

/** The chunk a micro coordinate lies in: the coordinate divided by the parts per edge, rounded down. */
int32_t chunk_of_micro(int32_t micro) {
    const auto parts = static_cast<int32_t>(GODOT_GRND_MIC_PARTS);
    return micro >= 0 ? micro / parts : -((-micro + parts - 1) / parts);
}

/** The 16-bit key of the raster port that carries a chunk coordinate. */
uint32_t port_key_of(int32_t chunk) {
    return static_cast<uint32_t>(chunk) & GODOT_GRND_RST_KEY_MASK;
}

}  // anonymous namespace

HostStatus GodotGrndMicReader::read(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                    GodotGrndRstBatch& batch, size_t macro_first) {
    const HostStatus status = reader_.read(host, port, parts_);
    // The parts read before a refusal are laid all the same: the reader keeps its revision, the next tick reads them
    // again, and laying a part twice writes the same nodes.
    (void)assemble(parts_, batch, macro_first);
    parts_ = GodotGrndRstBatch{};
    return status;
}

uint32_t GodotGrndMicReader::assemble(const GodotGrndRstBatch& parts, GodotGrndRstBatch& batch, size_t macro_first) {
    touched_x_.clear();
    touched_z_.clear();
    // A drop of the finest level the raster port lists for a chunk the parts lay is the micro port's layer: taken
    // out of the batch, so it never empties the tile the parts lay. A drop carries no nodes, so the blocks stay.
    size_t kept = macro_first;
    for (size_t at = macro_first; at < batch.heads.size(); ++at) {
        const ase::kernel::KernelHostRasterTile& head = batch.heads[at];
        const bool owned = head.side == 0u && head.level == GODOT_GRND_MIC_LEVEL &&
                           holds_chunk(GodotGrndRstResourceManager::get_chunk_of_key(head.chunk_hi),
                                       GodotGrndRstResourceManager::get_chunk_of_key(head.chunk_lo));
        if (!owned) {
            batch.heads[kept] = head;
            ++kept;
        }
    }
    batch.heads.resize(kept);

    uint32_t taken = 0u;
    size_t first = 0u;
    for (const ase::kernel::KernelHostRasterTile& head : parts.heads) {
        const int32_t micro_x = GodotGrndRstResourceManager::get_chunk_of_key(head.chunk_hi);
        const int32_t micro_z = GodotGrndRstResourceManager::get_chunk_of_key(head.chunk_lo);
        const int32_t chunk_x = chunk_of_micro(micro_x);
        const int32_t chunk_z = chunk_of_micro(micro_z);
        if (head.side == 0u) {
            // A dropped part gives the chunk up; the drop of its tile goes out once below.
            if (head.level == GODOT_GRND_MIC_LEVEL && tiles_.erase(key_of(chunk_x, chunk_z)) > 0u) {
                touch(chunk_x, chunk_z);
            }
            ++taken;
            continue;
        }
        const size_t nodes = static_cast<size_t>(head.side) * head.side;
        if (first + nodes > parts.heights.size() || first + nodes > parts.holes.size() ||
            (first + nodes) * ase::kernel::HostRasterNormalBytes > parts.normals.size()) {
            break;
        }
        const uint32_t side = GODOT_GRND_MIC_PARTS * (head.side - 1u) + 1u;
        if (head.level != GODOT_GRND_MIC_LEVEL || head.side < GODOT_GRND_RST_CELL_NODES_MIN ||
            side > ase::kernel::HostRasterSideMax) {
            first += nodes;
            continue;
        }
        Tile& tile = tiles_[key_of(chunk_x, chunk_z)];
        if (tile.side != side) {
            const size_t tile_nodes = static_cast<size_t>(side) * side;
            tile.side = side;
            tile.heights.assign(tile_nodes, 0.0f);
            tile.normals.assign(tile_nodes * ase::kernel::HostRasterNormalBytes, 0u);
            tile.holes.assign(tile_nodes, 0u);
        }
        const uint32_t cells = head.side - 1u;
        const auto parts_per_edge = static_cast<int32_t>(GODOT_GRND_MIC_PARTS);
        const auto column0 = static_cast<uint32_t>(micro_x - chunk_x * parts_per_edge) * cells;
        const auto row0 = static_cast<uint32_t>(micro_z - chunk_z * parts_per_edge) * cells;
        for (uint32_t row = 0u; row < head.side; ++row) {
            for (uint32_t column = 0u; column < head.side; ++column) {
                const size_t from = first + static_cast<size_t>(row) * head.side + column;
                const size_t to = static_cast<size_t>(row0 + row) * side + column0 + column;
                tile.heights[to] = parts.heights[from];
                for (uint32_t byte = 0u; byte < ase::kernel::HostRasterNormalBytes; ++byte) {
                    tile.normals[to * ase::kernel::HostRasterNormalBytes + byte] =
                        parts.normals[from * ase::kernel::HostRasterNormalBytes + byte];
                }
                // The hole byte of a node names its cell to the north-east: the rim row and column of a part name
                // cells of the next part, which that part gives.
                if (row < cells && column < cells) {
                    tile.holes[to] = parts.holes[from];
                }
            }
        }
        touch(chunk_x, chunk_z);
        ++taken;
        first += nodes;
    }

    // Every chunk the pass touched goes onto the batch once: its whole tile, or the drop of its tile.
    for (size_t at = 0u; at < touched_x_.size(); ++at) {
        const int32_t chunk_x = touched_x_[at];
        const int32_t chunk_z = touched_z_[at];
        ase::kernel::KernelHostRasterTile out{};
        out.chunk_hi = port_key_of(chunk_x);
        out.chunk_lo = port_key_of(chunk_z);
        out.level = GODOT_GRND_MIC_LEVEL;
        const auto held = tiles_.find(key_of(chunk_x, chunk_z));
        if (held == tiles_.end()) {
            // The raster port laid a tile of the chunk at this level in the same pass: the chunk went back to one
            // tile, and that tile stands; a drop would empty it.
            bool relaid = false;
            for (size_t head = macro_first; head < batch.heads.size(); ++head) {
                const ase::kernel::KernelHostRasterTile& laid = batch.heads[head];
                relaid = relaid || (laid.side != 0u && laid.level == GODOT_GRND_MIC_LEVEL &&
                                    laid.chunk_hi == out.chunk_hi && laid.chunk_lo == out.chunk_lo);
            }
            if (!relaid) {
                batch.heads.push_back(out);
            }
            continue;
        }
        const Tile& tile = held->second;
        out.side = tile.side;
        out.rgn_x1 = tile.side;
        out.rgn_z1 = tile.side;
        batch.heads.push_back(out);
        batch.heights.insert(batch.heights.end(), tile.heights.begin(), tile.heights.end());
        batch.normals.insert(batch.normals.end(), tile.normals.begin(), tile.normals.end());
        batch.holes.insert(batch.holes.end(), tile.holes.begin(), tile.holes.end());
    }
    return taken;
}

bool GodotGrndMicReader::holds_chunk(int32_t chunk_x, int32_t chunk_z) const {
    return tiles_.find(key_of(chunk_x, chunk_z)) != tiles_.end();
}

void GodotGrndMicReader::clear_all() {
    reader_.clear();
    parts_ = GodotGrndRstBatch{};
    tiles_.clear();
    touched_x_.clear();
    touched_z_.clear();
}

uint64_t GodotGrndMicReader::key_of(int32_t chunk_x, int32_t chunk_z) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(chunk_x)) << 32u) | static_cast<uint32_t>(chunk_z);
}

void GodotGrndMicReader::touch(int32_t chunk_x, int32_t chunk_z) {
    for (size_t at = 0u; at < touched_x_.size(); ++at) {
        if (touched_x_[at] == chunk_x && touched_z_[at] == chunk_z) {
            return;
        }
    }
    touched_x_.push_back(chunk_x);
    touched_z_.push_back(chunk_z);
}

}  // namespace ase::adp::godot
