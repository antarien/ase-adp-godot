#pragma once

/**
 * ASE ADAPTER TESTS - THE TILES OF THE GROUND SKIN RASTER TESTS
 *
 * @file        test_godot_grnd_rst_tiles.hpp
 * @design      DSGN_066
 * @brief       Builds tiles as the raster port reads them, lays them into the window store and takes its changed layers
 * @description Shared by test_godot_grnd_rst_store.cpp and test_godot_grnd_rst_batch.cpp: one tile with its head,
 *              its heights, its normal bytes and its hole bytes, as GodotGrndRstReader reads it off the port; the
 *              lay of one tile into the store and onto the end of a batch; and the take of every changed layer of
 *              a level. The heights of a tile count up from a base by whole metres, so a copied height compares
 *              equal and two tiles of one case never carry the same bytes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-07
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/ground/godot_grnd_rst_reader_class.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot::test_tiles {

inline constexpr uint32_t kSmallSide = 3u;      // nodes per side of a small tile: two cells per side
inline constexpr uint32_t kLargeSide = 5u;      // nodes per side of a tile of another side
inline constexpr double kChunkM = 4.0;          // metres per chunk edge in these cases: 2 m between two nodes of a small tile
inline constexpr uint32_t kTakeCapacity = 16u;  // layers one take may name in these cases

/** One tile as the port read gives it: head, heights, normal bytes, hole bytes. */
struct Tile {
    ase::kernel::KernelHostRasterTile head{};
    std::vector<float> heights;
    std::vector<uint8_t> normals;
    std::vector<uint8_t> holes;
};

/** The 16-bit key of the port that carries a chunk coordinate. */
inline uint32_t key_of(int32_t chunk) {
    return static_cast<uint32_t>(chunk) & GODOT_GRND_RST_KEY_MASK;
}

/** A tile of `side` nodes per side whose heights count up from `base` and whose cells are all closed. */
inline Tile make_tile(uint32_t level, int32_t chunk_x, int32_t chunk_z, uint32_t side, float base) {
    Tile tile;
    tile.head.chunk_hi = key_of(chunk_x);
    tile.head.chunk_lo = key_of(chunk_z);
    tile.head.level = level;
    tile.head.side = side;
    const uint32_t nodes = side * side;
    tile.heights.resize(nodes);
    tile.normals.resize(static_cast<size_t>(nodes) * ase::kernel::HostRasterNormalBytes);
    tile.holes.assign(nodes, 0u);
    for (uint32_t node = 0u; node < nodes; ++node) {
        tile.heights[node] = base + static_cast<float>(node);
    }
    for (size_t part = 0u; part < tile.normals.size(); ++part) {
        tile.normals[part] = static_cast<uint8_t>(part + 1u);
    }
    return tile;
}

/** Lay one tile into the store, as store_batch does for a head with a side. */
inline uint32_t store(GodotGrndRstResourceManager& skin, const Tile& tile) {
    return skin.store_tile(tile.head, tile.heights.data(), tile.normals.data(), tile.holes.data());
}

/** Lay one tile onto the end of a batch, as the reader does: its head, then its nodes behind the earlier ones. */
inline void append_tile(GodotGrndRstBatch& batch, const Tile& tile) {
    batch.heads.push_back(tile.head);
    batch.heights.insert(batch.heights.end(), tile.heights.begin(), tile.heights.end());
    batch.normals.insert(batch.normals.end(), tile.normals.begin(), tile.normals.end());
    batch.holes.insert(batch.holes.end(), tile.holes.begin(), tile.holes.end());
}

/** Every changed layer of `level` into `out`, up to kTakeCapacity; returns how many were taken. */
inline uint32_t take_all(GodotGrndRstResourceManager& skin, uint32_t level, std::vector<uint32_t>& out) {
    out.assign(kTakeCapacity, GODOT_GRND_RST_LAYER_NONE);
    const uint32_t taken = skin.take_changed(level, out.data(), kTakeCapacity);
    out.resize(taken);
    return taken;
}

}  // namespace ase::adp::godot::test_tiles
