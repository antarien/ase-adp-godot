/**
 * ASE ADAPTER TESTS - THE BATCH OF THE GROUND SKIN RASTER BETWEEN THE HOST'S THREAD AND THE STORE, WITHOUT GODOT
 *
 * @file        test_godot_grnd_rst_batch.cpp
 * @design      DSGN_066
 * @brief       Holds append_grnd_rst_batch and GodotGrndRstResourceManager::store_batch against the hand-over of a tick
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 and 3. The
 *              host ticks on a thread of its own; what a tick read off the raster port and the ground skin port goes
 *              to the main thread as one batch, and a batch the main thread did not take yet stays in front of the
 *              next one. Tiles keep their order; a restarted host replaces an earlier batch whole and empties the
 *              store. The blend band, the chunk edge, the levelling tile edge (T.25 point 5) and the reach of every
 *              level ride with the batch: a later value
 *              replaces an earlier one, a tick that read none keeps it. The store lays the window of a level from
 *              its reach before the tiles of the same batch land on it, keeps a window whose reach stays, and lays it
 *              anew when the reach moved. A batch whose blocks end before its heads stops at the first head without
 *              its nodes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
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

#include <doctest/doctest.h>

#include "test_godot_grnd_rst_tiles.hpp"

#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

namespace ase::adp::godot {

using test_tiles::append_tile;
using test_tiles::kChunkM;
using test_tiles::kSmallSide;
using test_tiles::make_tile;
using test_tiles::store;
using test_tiles::Tile;

TEST_CASE("a batch keeps the tiles of an earlier tick in front of a later one and the store lays them in that order") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);

    // The earlier tick writes chunk 0,0 and chunk 1,0; the later one drops 1,0 and writes 0,0 anew.
    GodotGrndRstBatch older;
    GodotGrndRstBatch newer;
    const Tile first = make_tile(0u, 0, 0, kSmallSide, 1.0f);
    const Tile east = make_tile(0u, 1, 0, kSmallSide, 20.0f);
    const Tile again = make_tile(0u, 0, 0, kSmallSide, 40.0f);
    append_tile(older, first);
    append_tile(older, east);
    ase::kernel::KernelHostRasterTile dropped = east.head;
    dropped.side = 0u;
    newer.heads.push_back(dropped);
    append_tile(newer, again);

    append_grnd_rst_batch(older, newer);
    CHECK(older.heads.size() == 4u);
    CHECK(older.holes.size() == 3u * kSmallSide * kSmallSide);
    CHECK(older.normals.size() == older.holes.size() * ase::kernel::HostRasterNormalBytes);
    CHECK(newer.heads.empty());
    CHECK(newer.heights.empty());

    CHECK(skin.store_batch(older) == 4u);
    CHECK_FALSE(skin.has_tile(0u, 1, 0));
    REQUIRE(skin.has_tile(0u, 0, 0));
    const float* heights = skin.get_heights(0u, skin.get_layer(0u, 0, 0));
    REQUIRE(heights != nullptr);
    CHECK(heights[0] == 40.0f);
    CHECK(heights[kSmallSide * kSmallSide - 1u] == 40.0f + static_cast<float>(kSmallSide * kSmallSide - 1u));
}

TEST_CASE("a batch whose blocks end before its heads stops at the first head without its nodes") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);
    GodotGrndRstBatch batch;
    append_tile(batch, make_tile(0u, 0, 0, kSmallSide, 0.0f));
    batch.heads.push_back(make_tile(0u, 1, 0, kSmallSide, 0.0f).head);
    CHECK(skin.store_batch(batch) == 1u);
    CHECK(skin.has_tile(0u, 0, 0));
    CHECK_FALSE(skin.has_tile(0u, 1, 0));
}

TEST_CASE("a batch of a restarted host empties the store first and replaces an earlier batch whole") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);
    REQUIRE(store(skin, make_tile(0u, 0, 0, kSmallSide, 0.0f)) != GODOT_GRND_RST_LAYER_NONE);

    GodotGrndRstBatch older;
    append_tile(older, make_tile(0u, -1, 0, kSmallSide, 5.0f));
    GodotGrndRstBatch restarted;
    restarted.reset = true;
    append_tile(restarted, make_tile(0u, 1, 0, kSmallSide, 9.0f));

    append_grnd_rst_batch(older, restarted);
    CHECK(older.reset);
    CHECK_FALSE(restarted.reset);
    REQUIRE(older.heads.size() == 1u);
    CHECK(older.heights.size() == kSmallSide * kSmallSide);

    CHECK(skin.store_batch(older) == 1u);
    CHECK_FALSE(skin.has_tile(0u, 0, 0));
    CHECK_FALSE(skin.has_tile(0u, -1, 0));
    CHECK(skin.has_tile(0u, 1, 0));
    CHECK(skin.get_window(0u) == 3u);
}

TEST_CASE("the blend band of the skin travels with the batch, stays without a new one and goes with a restart") {
    GodotGrndRstResourceManager skin;
    CHECK(skin.get_morph_band() == 0.0f);

    // a band read by an earlier tick survives a later tick that read none, a later band replaces it
    GodotGrndRstBatch older;
    GodotGrndRstBatch newer;
    newer.morph_m = 24.0f;
    append_grnd_rst_batch(older, newer);
    CHECK(older.morph_m == 24.0f);
    CHECK(newer.morph_m == 0.0f);
    append_grnd_rst_batch(older, newer);
    CHECK(older.morph_m == 24.0f);
    newer.morph_m = 32.0f;
    append_grnd_rst_batch(older, newer);
    CHECK(older.morph_m == 32.0f);

    // the store holds the band of the last batch that carried one, unchanged
    (void)skin.store_batch(older);
    CHECK(skin.get_morph_band() == 32.0f);
    (void)skin.store_batch(GodotGrndRstBatch{});
    CHECK(skin.get_morph_band() == 32.0f);

    // a restarted host files its band anew: until it comes the store holds none
    GodotGrndRstBatch restarted;
    restarted.reset = true;
    (void)skin.store_batch(restarted);
    CHECK(skin.get_morph_band() == 0.0f);
    restarted.morph_m = 16.0f;
    (void)skin.store_batch(restarted);
    CHECK(skin.get_morph_band() == 16.0f);

    skin.clear_all();
    CHECK(skin.get_morph_band() == 0.0f);
}

TEST_CASE("the chunk edge and the reach of every level travel with the batch; a later one replaces, none keeps") {
    GodotGrndRstBatch older;
    GodotGrndRstBatch newer;
    REQUIRE(older.reaches.size() == ase::kernel::HostRasterLevelsMax);
    CHECK(older.reaches[1] == GODOT_GRND_RST_REACH_NONE);

    newer.chunk_m = 4.0f;
    newer.reaches[1] = 2u;
    append_grnd_rst_batch(older, newer);
    CHECK(older.chunk_m == 4.0f);
    CHECK(older.reaches[1] == 2u);
    CHECK(older.reaches[0] == GODOT_GRND_RST_REACH_NONE);
    CHECK(newer.chunk_m == 0.0f);
    CHECK(newer.reaches[1] == GODOT_GRND_RST_REACH_NONE);

    // a tick that read none keeps the earlier values
    append_grnd_rst_batch(older, newer);
    CHECK(older.chunk_m == 4.0f);
    CHECK(older.reaches[1] == 2u);

    // a later tick replaces them, also with a reach of 0
    newer.chunk_m = 8.0f;
    newer.reaches[1] = 0u;
    append_grnd_rst_batch(older, newer);
    CHECK(older.chunk_m == 8.0f);
    CHECK(older.reaches[1] == 0u);
}

TEST_CASE("the levelling tile edge travels with the batch into the store and goes with a restart") {
    GodotGrndRstBatch older;
    GodotGrndRstBatch newer;
    newer.tile_m = 0.5f;
    append_grnd_rst_batch(older, newer);
    CHECK(older.tile_m == 0.5f);
    CHECK(newer.tile_m == 0.0f);

    // a tick that read none keeps it, a later one replaces it
    append_grnd_rst_batch(older, newer);
    CHECK(older.tile_m == 0.5f);
    newer.tile_m = 1.0f;
    append_grnd_rst_batch(older, newer);
    CHECK(older.tile_m == 1.0f);

    GodotGrndRstResourceManager skin;
    CHECK(skin.get_tile_m() == 0.0f);
    (void)skin.store_batch(older);
    CHECK(skin.get_tile_m() == 1.0f);
    (void)skin.store_batch(GodotGrndRstBatch{});
    CHECK(skin.get_tile_m() == 1.0f);

    // a restarted host forgets the edge until it files it anew, clear_all as well
    GodotGrndRstBatch restarted;
    restarted.reset = true;
    (void)skin.store_batch(restarted);
    CHECK(skin.get_tile_m() == 0.0f);
    GodotGrndRstBatch again;
    again.tile_m = 0.5f;
    (void)skin.store_batch(again);
    CHECK(skin.get_tile_m() == 0.5f);
    skin.clear_all();
    CHECK(skin.get_tile_m() == 0.0f);
}

TEST_CASE("a batch lays the window of a level from its reach before its tiles land and keeps a reach that stays") {
    GodotGrndRstResourceManager skin;
    CHECK(skin.get_window(0u) == 0u);

    // The first batch names both levels, the chunk edge and one tile each: the windows come before the tiles.
    GodotGrndRstBatch first;
    first.chunk_m = static_cast<float>(kChunkM);
    first.reaches[0] = 0u;
    first.reaches[1] = 1u;
    append_tile(first, make_tile(0u, 0, 0, kSmallSide, 1.0f));
    append_tile(first, make_tile(1u, 1, 0, kSmallSide, 2.0f));
    CHECK(skin.store_batch(first) == 2u);
    CHECK(skin.get_window(0u) == 1u);
    CHECK(skin.get_window(1u) == 3u);
    CHECK(skin.get_chunk_m() == static_cast<float>(kChunkM));
    skin.set_centre(0, 0);
    CHECK(skin.has_tile(0u, 0, 0));
    CHECK(skin.has_tile(1u, 1, 0));

    // A batch whose reach stays keeps the window and its tiles; one that names no level keeps them as well.
    GodotGrndRstBatch same;
    same.reaches[1] = 1u;
    CHECK(skin.store_batch(same) == 0u);
    CHECK(skin.has_tile(1u, 1, 0));
    CHECK(skin.store_batch(GodotGrndRstBatch{}) == 0u);
    CHECK(skin.has_tile(1u, 1, 0));
    CHECK(skin.get_chunk_m() == static_cast<float>(kChunkM));

    // A reach that moved lays the window anew: the tiles of the old window go, the port sends the new ring.
    GodotGrndRstBatch wider;
    wider.reaches[1] = 2u;
    (void)skin.store_batch(wider);
    CHECK(skin.get_window(1u) == 5u);
    CHECK_FALSE(skin.has_tile(1u, 1, 0));
    CHECK(skin.has_tile(0u, 0, 0));

    // A reach above the bound lays nothing; the window stays.
    GodotGrndRstBatch beyond;
    beyond.reaches[1] = GODOT_GRND_RST_REACH_MAX + 1u;
    (void)skin.store_batch(beyond);
    CHECK(skin.get_window(1u) == 5u);

    // A restarted host forgets the chunk edge until it files it anew; the windows stay laid, the tiles go.
    GodotGrndRstBatch restarted;
    restarted.reset = true;
    (void)skin.store_batch(restarted);
    CHECK(skin.get_chunk_m() == 0.0f);
    CHECK(skin.get_window(1u) == 5u);
    CHECK_FALSE(skin.has_tile(0u, 0, 0));
}

}  // namespace ase::adp::godot
