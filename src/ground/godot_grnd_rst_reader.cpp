/**
 * ASE GODOT ADAPTER - THE READER OF THE GROUND SKIN RASTER PORT
 *
 * @file        godot_grnd_rst_reader.cpp
 * @brief       GodotGrndRstReader - reads the changed tiles of the raster port of the host into a batch of tiles
 * @description The list of heads is laid once at HostRasterTilesMax places. A tile is read straight onto the end of
 *              the batch: the blocks grow by HostRasterSideMax squared nodes, the host writes side x side of them, and
 *              the rest is cut off again. The revision moves forward only after every listed tile was taken; a status
 *              the reader cannot pass over leaves it where it was, so the next tick reads the same tiles again. See
 *              godot_grnd_rst_reader.hpp (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 1). A port without its first
 *              tile answers NotFound and reads as an empty skin; a list wider than its places answers Capacity and
 *              reads its places now and the rest in the next tick. Neither ends the run.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-07
 * @version     00.00.01.00004 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_reader_class.hpp>

#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

void append_grnd_rst_batch(GodotGrndRstBatch& older, GodotGrndRstBatch& newer) {
    if (newer.reset) {
        older.heads.clear();
        older.heights.clear();
        older.normals.clear();
        older.holes.clear();
        older.reset = true;
    }
    newer.reset = false;
    // The band of a later tick replaces an earlier one; a tick that read none keeps the earlier
    if (newer.morph_m > 0.0f) {
        older.morph_m = newer.morph_m;
    }
    newer.morph_m = 0.0f;
    // The chunk edge and the reach of every level the same: a later one replaces, a tick that read none keeps
    if (newer.chunk_m > 0.0f) {
        older.chunk_m = newer.chunk_m;
    }
    newer.chunk_m = 0.0f;
    if (newer.tile_m > 0.0f) {
        older.tile_m = newer.tile_m;
    }
    newer.tile_m = 0.0f;
    older.reaches.resize(ase::kernel::HostRasterLevelsMax, GODOT_GRND_RST_REACH_NONE);
    const auto named = static_cast<uint32_t>(newer.reaches.size());
    for (uint32_t level = 0u; level < named && level < ase::kernel::HostRasterLevelsMax; ++level) {
        if (newer.reaches[level] != GODOT_GRND_RST_REACH_NONE) {
            older.reaches[level] = newer.reaches[level];
        }
        newer.reaches[level] = GODOT_GRND_RST_REACH_NONE;
    }
    older.heads.insert(older.heads.end(), newer.heads.begin(), newer.heads.end());
    older.heights.insert(older.heights.end(), newer.heights.begin(), newer.heights.end());
    older.normals.insert(older.normals.end(), newer.normals.begin(), newer.normals.end());
    older.holes.insert(older.holes.end(), newer.holes.begin(), newer.holes.end());
    newer.heads.clear();
    newer.heights.clear();
    newer.normals.clear();
    newer.holes.clear();
}

GodotGrndRstReader::GodotGrndRstReader() : heads_(ase::kernel::HostRasterTilesMax) {}

HostStatus GodotGrndRstReader::read(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                    GodotGrndRstBatch& batch) {
    if (port.empty() || !host.has_port(port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t revision = 0u;
    const HostStatus asked = host.raster_revision(port.c_str(), &revision);
    if (asked == ase::kernel::HostStatusNotFound) {
        // The raster port opens with its first tile (kernel_host_raster.hpp): a port the manifest declares and no
        // tile reached yet is the empty skin of the first ticks, never a failed run (register B1106).
        return ase::kernel::HostStatusOk;
    }
    if (asked != ase::kernel::HostStatusOk) {
        return asked;
    }
    if (revision < revision_) {
        // A restarted host counts from 0 again: every tile it holds is new to the store.
        revision_ = 0u;
    }
    if (revision == revision_) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    uint32_t required = 0u;
    const HostStatus listed = host.raster_changes(port.c_str(), revision_, heads_.data(),
                                                  static_cast<uint32_t>(heads_.size()), &written, &required);
    // Capacity names more changed tiles than the list holds: the listed ones are read now, and the revision stays
    // for the next tick (required > written below), so no tile is lost and the run goes on.
    if (listed != ase::kernel::HostStatusOk && listed != ase::kernel::HostStatusCapacity) {
        return listed;
    }
    const uint32_t capacity = ase::kernel::HostRasterSideMax * ase::kernel::HostRasterSideMax;
    for (uint32_t at = 0u; at < written; ++at) {
        const ase::kernel::KernelHostRasterTile& head = heads_[at];
        if (head.side == 0u) {
            batch.heads.push_back(head);
            continue;
        }
        const size_t first = batch.holes.size();
        batch.heights.resize(first + capacity);
        batch.normals.resize((first + capacity) * ase::kernel::HostRasterNormalBytes);
        batch.holes.resize(first + capacity);
        uint32_t side = 0u;
        const HostStatus taken = host.raster_read(port.c_str(), head.chunk_hi, head.chunk_lo, head.level,
                                                  batch.heights.data() + first,
                                                  batch.normals.data() + first * ase::kernel::HostRasterNormalBytes,
                                                  batch.holes.data() + first, capacity, &side);
        const size_t kept = taken == ase::kernel::HostStatusOk ? static_cast<size_t>(side) * side : 0u;
        batch.heights.resize(first + kept);
        batch.normals.resize((first + kept) * ase::kernel::HostRasterNormalBytes);
        batch.holes.resize(first + kept);
        if (taken == ase::kernel::HostStatusNotFound) {
            // Dropped between the list and the read: the drop is listed with the next revision.
            continue;
        }
        if (taken != ase::kernel::HostStatusOk) {
            return taken;
        }
        ase::kernel::KernelHostRasterTile read_head = head;
        read_head.side = side;
        batch.heads.push_back(read_head);
    }
    // The list holds every tile the registry can carry; a larger answer leaves the revision for the next tick.
    if (required <= written) {
        revision_ = revision;
    }
    return ase::kernel::HostStatusOk;
}

uint32_t GodotGrndRstReader::get_revision() const {
    return revision_;
}

void GodotGrndRstReader::clear() {
    revision_ = 0u;
}

}  // namespace ase::adp::godot
