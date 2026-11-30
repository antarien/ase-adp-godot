/**
 * ASE ADAPTER TESTS - THE PLACE OF EVERY DRAWING LEVEL OF THE GROUND SKIN, WITHOUT GODOT
 *
 * @file        test_godot_grnd_clip_place.cpp
 * @design      DSGN_066
 * @brief       Holds clip_place_of against the window store: origin, cells, coarser neighbour and blend of a level
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. A level
 *              without a window or before its first tile has no place. A level with a place starts its window at the
 *              centre less its reach and counts the cells of its tiles; it blends into the next coarser level only
 *              when that level holds tiles and its cells divide its own, and otherwise reads itself as the coarse
 *              level. The window follows the centre the view sets.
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

#include <ase/adp/godot/ground/godot_grnd_clip_place.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kFineSide = 5u;    // nodes per side of a tile of the fine level: four cells
constexpr uint32_t kCoarseSide = 3u;  // nodes per side of a tile of the coarse level: two cells, every second fine node
constexpr uint32_t kOddSide = 4u;     // nodes per side of a fine tile whose three cells two coarse cells do not divide
constexpr int32_t kCentreX = 3;       // chunk east of the figure in these cases
constexpr int32_t kCentreZ = -2;      // chunk north of the figure in these cases

uint32_t key_of(int32_t chunk) {
    return static_cast<uint32_t>(chunk) & GODOT_GRND_RST_KEY_MASK;
}

/** Store one flat tile of `side` nodes for the chunk of the centre on `level`; the layer it took. */
uint32_t store_centre(GodotGrndRstResourceManager& skin, uint32_t level, uint32_t side) {
    ase::kernel::KernelHostRasterTile head{};
    head.chunk_hi = key_of(kCentreX);
    head.chunk_lo = key_of(kCentreZ);
    head.level = level;
    head.side = side;
    const uint32_t nodes = side * side;
    const std::vector<float> heights(nodes, 0.0f);
    const std::vector<uint8_t> normals(static_cast<size_t>(nodes) * ase::kernel::HostRasterNormalBytes, 0u);
    const std::vector<uint8_t> holes(nodes, 0u);
    return skin.store_tile(head, heights.data(), normals.data(), holes.data());
}

}  // namespace

TEST_CASE("a level without a window or before its first tile has no place") {
    GodotGrndRstResourceManager skin;
    GodotGrndClipPlace place;
    CHECK_FALSE(clip_place_of(skin, 0u, kCentreX, kCentreZ, place));
    REQUIRE(skin.lay_level(0u, 0u));
    skin.set_centre(kCentreX, kCentreZ);
    CHECK_FALSE(clip_place_of(skin, 0u, kCentreX, kCentreZ, place));
    CHECK(place.window == 0);
}

TEST_CASE("a level starts its window at the centre less its reach and blends into the coarser level") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(kCentreX, kCentreZ);
    REQUIRE(store_centre(skin, 0u, kFineSide) != GODOT_GRND_RST_LAYER_NONE);

    // the coarser level has no tile yet: the fine level reads itself and does not blend
    GodotGrndClipPlace place;
    REQUIRE(clip_place_of(skin, 0u, kCentreX, kCentreZ, place));
    CHECK(place.cells == static_cast<int32_t>(kFineSide - 1u));
    CHECK(place.window == 1);
    CHECK(place.first_x == kCentreX);
    CHECK(place.first_z == kCentreZ);
    CHECK(place.reach == 0u);
    CHECK(place.coarse == 0u);
    CHECK(place.coarse_cells == place.cells);
    CHECK(place.ratio == 1);
    CHECK(place.morph == 0);

    REQUIRE(store_centre(skin, 1u, kCoarseSide) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(clip_place_of(skin, 0u, kCentreX, kCentreZ, place));
    CHECK(place.coarse == 1u);
    CHECK(place.coarse_cells == static_cast<int32_t>(kCoarseSide - 1u));
    CHECK(place.coarse_window == 3);
    CHECK(place.coarse_first_x == kCentreX - 1);
    CHECK(place.coarse_first_z == kCentreZ - 1);
    CHECK(place.ratio == static_cast<int32_t>((kFineSide - 1u) / (kCoarseSide - 1u)));
    CHECK(place.morph == 1);

    // the coarse level is the last laid one: it has no coarser level and does not blend
    REQUIRE(clip_place_of(skin, 1u, kCentreX, kCentreZ, place));
    CHECK(place.window == 3);
    CHECK(place.first_x == kCentreX - 1);
    CHECK(place.first_z == kCentreZ - 1);
    CHECK(place.reach == 1u);
    CHECK(place.coarse == 1u);
    CHECK(place.morph == 0);

    // the window follows the centre the view sets
    REQUIRE(clip_place_of(skin, 1u, kCentreX + 2, kCentreZ, place));
    CHECK(place.first_x == kCentreX + 1);
}

TEST_CASE("a coarser level whose cells do not divide the fine cells is no blend partner") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(kCentreX, kCentreZ);
    REQUIRE(store_centre(skin, 0u, kOddSide) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(store_centre(skin, 1u, kCoarseSide) != GODOT_GRND_RST_LAYER_NONE);
    GodotGrndClipPlace place;
    REQUIRE(clip_place_of(skin, 0u, kCentreX, kCentreZ, place));
    CHECK(place.cells == static_cast<int32_t>(kOddSide - 1u));
    CHECK(place.coarse == 0u);
    CHECK(place.ratio == 1);
    CHECK(place.morph == 0);
}

}  // namespace ase::adp::godot
