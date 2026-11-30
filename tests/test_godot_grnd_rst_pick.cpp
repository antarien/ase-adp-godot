/**
 * ASE ADAPTER TESTS - THE PICK OF THE GROUND SKIN RASTER, WITHOUT GODOT
 *
 * @file        test_godot_grnd_rst_pick.cpp
 * @design      DSGN_066
 * @brief       Holds pick_raster against the heights of the window store: the first place a ray meets the ground skin
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. A tap, the
 *              brook's place and every other pick read the height of the ground from the heights the window store
 *              holds on the CPU (GodotGrndRstResourceManager::get_height), never from a mesh. pick_raster walks the
 *              camera's ray from its origin and halves the step where it passes from above the ground to below it.
 *              A ray straight down and an oblique one land on flat ground where the plane says; on a slope the hit
 *              stands on the height get_height gives there; a ray upward, a ray too short, a store without a chunk
 *              edge and a chunk whose cells are all open land nowhere.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_grnd_rst_tiles.hpp"

#include <ase/adp/godot/ground/godot_grnd_rst_pick.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>

namespace ase::adp::godot {

using test_tiles::append_tile;
using test_tiles::kChunkM;
using test_tiles::kSmallSide;
using test_tiles::make_tile;
using test_tiles::Tile;

namespace {

constexpr double kFlatM = 1.0;         // the height of the flat tile in these cases, metres
constexpr double kNear = 1e-3;         // metres a hit may lie off the place the plane or get_height gives
constexpr double kLongReachM = 20.0;   // a reach that passes the ground of every case
constexpr double kShortReachM = 2.0;   // a reach that ends above the ground of the downward case

/** Chunk 0,0 of level 0 with `tile` laid through a batch that carries the chunk edge `chunk_m`. */
void lay(GodotGrndRstResourceManager& skin, const Tile& tile, float chunk_m) {
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);
    GodotGrndRstBatch batch;
    batch.chunk_m = chunk_m;
    append_tile(batch, tile);
    REQUIRE(skin.store_batch(batch) == 1u);
}

/** A tile of chunk 0,0 whose nodes all stand at kFlatM. */
Tile flat_tile() {
    Tile tile = make_tile(0u, 0, 0, kSmallSide, 0.0f);
    tile.heights.assign(tile.heights.size(), static_cast<float>(kFlatM));
    return tile;
}

/** A ray from `x`, `y`, `z` toward `tx`, `ty`, `tz` with reach `reach_m`. */
GodotGrndRstRay ray_of(double x, double y, double z, double tx, double ty, double tz, double reach_m) {
    GodotGrndRstRay ray;
    ray.origin_x = x;
    ray.origin_y = y;
    ray.origin_z = z;
    ray.toward_x = tx;
    ray.toward_y = ty;
    ray.toward_z = tz;
    ray.reach_m = reach_m;
    return ray;
}

}  // namespace

TEST_CASE("a ray straight down lands on flat ground under its origin") {
    GodotGrndRstResourceManager skin;
    lay(skin, flat_tile(), static_cast<float>(kChunkM));
    GodotGrndRstHit hit;
    REQUIRE(pick_raster(skin, ray_of(1.0, 5.0, 1.5, 0.0, -1.0, 0.0, kLongReachM), hit));
    CHECK(hit.x == doctest::Approx(1.0).epsilon(kNear));
    CHECK(hit.z == doctest::Approx(1.5).epsilon(kNear));
    CHECK(hit.y == doctest::Approx(kFlatM).epsilon(kNear));
    CHECK(hit.along_m == doctest::Approx(5.0 - kFlatM).epsilon(kNear));
}

TEST_CASE("an oblique ray lands on flat ground where its line meets the plane") {
    GodotGrndRstResourceManager skin;
    lay(skin, flat_tile(), static_cast<float>(kChunkM));
    GodotGrndRstHit hit;
    // Down 2 m from 3 m to the plane at 1 m, and 2 m east and 2 m north on the way: the hit stands at 2.5, 2.5.
    REQUIRE(pick_raster(skin, ray_of(0.5, 3.0, 0.5, 1.0, -1.0, 1.0, kLongReachM), hit));
    CHECK(hit.x == doctest::Approx(2.5).epsilon(kNear));
    CHECK(hit.z == doctest::Approx(2.5).epsilon(kNear));
    CHECK(hit.y == doctest::Approx(kFlatM).epsilon(kNear));
}

TEST_CASE("on a slope the hit stands on the height get_height gives at its place, on the ray's line") {
    GodotGrndRstResourceManager skin;
    // The heights count up by node from 0: a slope rising east by 1 m and north by 3 m per node.
    lay(skin, make_tile(0u, 0, 0, kSmallSide, 0.0f), static_cast<float>(kChunkM));
    GodotGrndRstHit hit;
    REQUIRE(pick_raster(skin, ray_of(0.5, 12.0, 0.5, 1.0, -2.0, 1.0, kLongReachM), hit));
    double ground = 0.0;
    REQUIRE(skin.get_height(hit.x, hit.z, kChunkM, ground));
    CHECK(hit.y == doctest::Approx(ground).epsilon(kNear));
    // The hit lies on the line of the ray: its drop from the origin is twice its run east.
    CHECK(12.0 - hit.y == doctest::Approx(2.0 * (hit.x - 0.5)).epsilon(kNear));
    CHECK(hit.x - 0.5 == doctest::Approx(hit.z - 0.5).epsilon(kNear));
}

TEST_CASE("a ray upward, a ray too short and a store without a chunk edge land nowhere") {
    GodotGrndRstResourceManager skin;
    lay(skin, flat_tile(), static_cast<float>(kChunkM));
    GodotGrndRstHit hit;
    CHECK_FALSE(pick_raster(skin, ray_of(1.0, 5.0, 1.0, 0.0, 1.0, 0.0, kLongReachM), hit));
    CHECK_FALSE(pick_raster(skin, ray_of(1.0, 5.0, 1.0, 0.0, -1.0, 0.0, kShortReachM), hit));
    CHECK_FALSE(pick_raster(skin, ray_of(1.0, 5.0, 1.0, 0.0, 0.0, 0.0, kLongReachM), hit));

    GodotGrndRstResourceManager bare;
    lay(bare, flat_tile(), 0.0f);
    CHECK(bare.get_chunk_m() == 0.0f);
    CHECK_FALSE(pick_raster(bare, ray_of(1.0, 5.0, 1.0, 0.0, -1.0, 0.0, kLongReachM), hit));
}

TEST_CASE("a chunk whose cells are all open holds no ground a ray could meet") {
    GodotGrndRstResourceManager skin;
    Tile open = flat_tile();
    open.holes.assign(open.holes.size(), GODOT_GRND_RST_HOLE_OPEN);
    lay(skin, open, static_cast<float>(kChunkM));
    GodotGrndRstHit hit;
    CHECK_FALSE(pick_raster(skin, ray_of(1.0, 5.0, 1.0, 0.0, -1.0, 0.0, kLongReachM), hit));
}

}  // namespace ase::adp::godot
