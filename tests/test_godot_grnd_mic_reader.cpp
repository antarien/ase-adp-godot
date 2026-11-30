/**
 * ASE ADAPTER TESTS - THE MICRO PARTS OF THE GROUND SKIN RASTER LAID INTO ONE TILE PER CHUNK, WITHOUT GODOT
 *
 * @file        test_godot_grnd_mic_reader.cpp
 * @design      DSGN_066
 * @brief       Holds GodotGrndMicReader::assemble against the parts of the micro raster port and the batch it lays
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR P.6 point 7. The 16 parts of
 *              a chunk at the finest level come keyed on the grid of the micro tiles; every part lays its nodes at
 *              its column and row of the chunk's tile, a negative key lays into the chunk west or south of 0, a part
 *              gives the hole bytes of its own cells only, and one tile per touched chunk goes onto the batch. A drop
 *              of the finest level the raster port lists for a chunk the parts lay is taken out of the batch; a
 *              dropped part drops the chunk's tile, unless the raster port laid the chunk's tile in the same pass.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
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

#include <doctest/doctest.h>

#include "test_godot_grnd_rst_tiles.hpp"

#include <ase/adp/godot/ground/godot_grnd_mic_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_micro/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster_tile.hpp>

#include <cstdint>

namespace ase::adp::godot {

using test_tiles::append_tile;
using test_tiles::kSmallSide;
using test_tiles::key_of;
using test_tiles::make_tile;
using test_tiles::Tile;

namespace {

constexpr uint32_t kTileSide = GODOT_GRND_MIC_PARTS * (kSmallSide - 1u) + 1u;  // nodes per side of the chunk's tile: 9

/** The batch of the micro port with every part of chunk `chunk_x`, `chunk_z`; part p stands at height 100 p + node. */
GodotGrndRstBatch all_parts(int32_t chunk_x, int32_t chunk_z) {
    GodotGrndRstBatch parts;
    const auto per_edge = static_cast<int32_t>(GODOT_GRND_MIC_PARTS);
    for (int32_t part = 0; part < per_edge * per_edge; ++part) {
        append_tile(parts, make_tile(GODOT_GRND_MIC_LEVEL, chunk_x * per_edge + part % per_edge,
                                     chunk_z * per_edge + part / per_edge, kSmallSide, 100.0f * static_cast<float>(part)));
    }
    return parts;
}

/** A drop of the finest level of a chunk, as the raster port lists it. */
ase::kernel::KernelHostRasterTile drop_of(int32_t chunk_x, int32_t chunk_z) {
    ase::kernel::KernelHostRasterTile head{};
    head.chunk_hi = key_of(chunk_x);
    head.chunk_lo = key_of(chunk_z);
    head.level = GODOT_GRND_MIC_LEVEL;
    return head;
}

}  // namespace

TEST_CASE("the 16 parts of a chunk lay one tile of the finest level, every part at its column and row") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch batch;
    CHECK(micro.assemble(all_parts(0, 0), batch, 0u) == GODOT_GRND_MIC_PARTS * GODOT_GRND_MIC_PARTS);
    REQUIRE(batch.heads.size() == 1u);
    CHECK(batch.heads[0].side == kTileSide);
    CHECK(batch.heads[0].level == GODOT_GRND_MIC_LEVEL);
    CHECK(batch.heads[0].chunk_hi == key_of(0));
    CHECK(batch.heads[0].chunk_lo == key_of(0));
    REQUIRE(batch.heights.size() == kTileSide * kTileSide);
    CHECK(batch.normals.size() == batch.heights.size() * ase::kernel::HostRasterNormalBytes);
    CHECK(micro.holds_chunk(0, 0));
    // part 6 is column 2, row 1: its node 0 stands at tile column 4, row 2; its node 4 (row 1, column 1) one further
    CHECK(batch.heights[2u * kTileSide + 4u] == 600.0f);
    CHECK(batch.heights[3u * kTileSide + 5u] == 604.0f);
    // the last node of the tile is the last node of part 15
    CHECK(batch.heights[kTileSide * kTileSide - 1u] == 1508.0f);

    // the store takes the tile as the finest level of chunk 0,0
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(GODOT_GRND_MIC_LEVEL, 1u));
    skin.set_centre(0, 0);
    CHECK(skin.store_batch(batch) == 1u);
    CHECK(skin.has_tile(GODOT_GRND_MIC_LEVEL, 0, 0));
    CHECK(skin.get_side(GODOT_GRND_MIC_LEVEL) == kTileSide);
}

TEST_CASE("a negative micro key lays into the chunk west and south of 0, at its last column and row") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch parts;
    append_tile(parts, make_tile(GODOT_GRND_MIC_LEVEL, -1, -1, kSmallSide, 7.0f));
    GodotGrndRstBatch batch;
    CHECK(micro.assemble(parts, batch, 0u) == 1u);
    REQUIRE(batch.heads.size() == 1u);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(batch.heads[0].chunk_hi) == -1);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(batch.heads[0].chunk_lo) == -1);
    CHECK(micro.holds_chunk(-1, -1));
    // part column 3, row 3: its node 0 stands at tile column 6, row 6
    CHECK(batch.heights[6u * kTileSide + 6u] == 7.0f);
}

TEST_CASE("a part gives the hole bytes of its own cells only, the rim row and column belong to the next part") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch parts;
    Tile east = make_tile(GODOT_GRND_MIC_LEVEL, 1, 0, kSmallSide, 0.0f);
    Tile west = make_tile(GODOT_GRND_MIC_LEVEL, 0, 0, kSmallSide, 0.0f);
    // the west part names its rim node open, a cell of the east part; the east part names its own first cell closed
    west.holes[kSmallSide - 1u] = GODOT_GRND_RST_HOLE_OPEN;
    west.holes[0] = GODOT_GRND_RST_HOLE_OPEN;
    append_tile(parts, east);
    append_tile(parts, west);
    GodotGrndRstBatch batch;
    REQUIRE(micro.assemble(parts, batch, 0u) == 2u);
    REQUIRE(batch.holes.size() == kTileSide * kTileSide);
    CHECK(batch.holes[0] == GODOT_GRND_RST_HOLE_OPEN);
    CHECK(batch.holes[kSmallSide - 1u] == 0u);
}

TEST_CASE("a drop of the finest level the raster port lists for a held chunk is taken out, others stay") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch first;
    REQUIRE(micro.assemble(all_parts(0, 0), first, 0u) > 0u);

    // A later pass: the raster port drops the finest tile of chunk 0,0 (held by the parts) and of chunk 2,0 (not)
    GodotGrndRstBatch batch;
    append_tile(batch, make_tile(1u, 0, 0, kSmallSide, 0.0f));
    batch.heads.push_back(drop_of(0, 0));
    batch.heads.push_back(drop_of(2, 0));
    CHECK(micro.assemble(GodotGrndRstBatch{}, batch, 0u) == 0u);
    REQUIRE(batch.heads.size() == 2u);
    CHECK(batch.heads[0].level == 1u);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(batch.heads[1].chunk_hi) == 2);
    CHECK(batch.heads[1].side == 0u);
    // the heads before macro_first are an earlier pass's and stay whatever they name
    GodotGrndRstBatch earlier;
    earlier.heads.push_back(drop_of(0, 0));
    CHECK(micro.assemble(GodotGrndRstBatch{}, earlier, 1u) == 0u);
    CHECK(earlier.heads.size() == 1u);
}

TEST_CASE("a dropped part drops the chunk's tile once, unless the raster port laid the chunk's tile in the pass") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch first;
    REQUIRE(micro.assemble(all_parts(0, 0), first, 0u) > 0u);
    REQUIRE(micro.assemble(all_parts(1, 0), first, 0u) > 0u);

    // chunk 0,0 leaves: two of its parts dropped, one drop of its tile
    GodotGrndRstBatch gone;
    gone.heads.push_back(drop_of(0, 0));
    gone.heads.push_back(drop_of(1, 0));
    GodotGrndRstBatch batch;
    CHECK(micro.assemble(gone, batch, 0u) == 2u);
    REQUIRE(batch.heads.size() == 1u);
    CHECK(batch.heads[0].side == 0u);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(batch.heads[0].chunk_hi) == 0);
    CHECK_FALSE(micro.holds_chunk(0, 0));

    // chunk 1,0 goes back to one tile: the raster port lays it in the same pass, so its parts drop nothing
    GodotGrndRstBatch back;
    append_tile(back, make_tile(GODOT_GRND_MIC_LEVEL, 1, 0, kTileSide, 0.0f));
    GodotGrndRstBatch dropped;
    dropped.heads.push_back(drop_of(GODOT_GRND_MIC_PARTS, 0));
    CHECK(micro.assemble(dropped, back, 0u) == 1u);
    REQUIRE(back.heads.size() == 1u);
    CHECK(back.heads[0].side == kTileSide);
    CHECK_FALSE(micro.holds_chunk(1, 0));
}

TEST_CASE("a part of another level is left out, and the walk stops at a head without its nodes") {
    GodotGrndMicReader micro;
    GodotGrndRstBatch parts;
    append_tile(parts, make_tile(1u, 0, 0, kSmallSide, 0.0f));
    parts.heads.push_back(make_tile(GODOT_GRND_MIC_LEVEL, 0, 0, kSmallSide, 0.0f).head);
    GodotGrndRstBatch batch;
    CHECK(micro.assemble(parts, batch, 0u) == 0u);
    CHECK(batch.heads.empty());
    CHECK_FALSE(micro.holds_chunk(0, 0));
    micro.clear_all();
    CHECK_FALSE(micro.holds_chunk(0, 0));
}

}  // namespace ase::adp::godot
