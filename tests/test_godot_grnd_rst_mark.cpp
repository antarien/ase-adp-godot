/**
 * ASE ADAPTER TESTS - THE MARKS OF THE GROUND STATE ON THE GROUND SKIN, WITHOUT GODOT
 *
 * @file        test_godot_grnd_rst_mark.cpp
 * @design      DSGN_066
 * @brief       Holds mark_raster against the heights of the window store: which discs and beds the skin shader paints
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. The marks of
 *              the ground state read the height of the ground from the window store (get_height), never from a mesh.
 *              A disc whose centre stands at its levelled height is marked, packed as centre and radius; a disc
 *              ase-terrain has not levelled yet, or one over a chunk the store does not hold, marks nothing; every bed
 *              is marked with both ends and its half width; a disc or bed past the arrays of the shader is counted in
 *              beyond; same_marks tells two equal sets from two that differ. The two marks of a stab (T.25 point 5):
 *              ground_flat_grey names a tile grey only where the class at its south-west node stands at
 *              GODOT_GROUND_FLAT_CLASS_MAX, never by a blend and never over a chunk without classes, and
 *              ground_flat_corner snaps a ground point to the nearest corner of the levelling raster, nothing without
 *              an edge.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-09
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_grnd_rst_tiles.hpp"

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_batch.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_mark/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>

#include <vector>

namespace ase::adp::godot {

using test_tiles::append_tile;
using test_tiles::kChunkM;
using test_tiles::kSmallSide;
using test_tiles::make_tile;
using test_tiles::Tile;

namespace {

constexpr float kFlatM = 1.0f;      // the height of the flat tile in these cases, metres
constexpr float kUnlevelM = 1.5f;   // a levelled height the ground does not stand at, metres

/** Chunk 0,0 of level 0 at kFlatM everywhere, laid through a batch that carries the chunk edge kChunkM. */
void lay_flat(GodotGrndRstResourceManager& skin) {
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);
    Tile tile = make_tile(0u, 0, 0, kSmallSide, 0.0f);
    tile.heights.assign(tile.heights.size(), kFlatM);
    GodotGrndRstBatch batch;
    batch.chunk_m = static_cast<float>(kChunkM);
    append_tile(batch, tile);
    REQUIRE(skin.store_batch(batch) == 1u);
}

}  // namespace

TEST_CASE("a disc whose centre stands at its levelled height is marked, one not levelled or without ground is not") {
    GodotGrndRstResourceManager skin;
    lay_flat(skin);
    const std::vector<PlantGroundBlock> discs = {
        PlantGroundBlock{1.0f, 1.5f, 0.5f, kFlatM},     // levelled: the ground stands at its height
        PlantGroundBlock{2.0f, 2.0f, 0.5f, kUnlevelM},  // not levelled yet
        PlantGroundBlock{9.0f, 9.0f, 0.5f, kFlatM},     // over chunk 2,2, which the store does not hold
    };
    GodotGrndRstMarks marks;
    CHECK(mark_raster(skin, discs, {}, marks) == 1u);
    REQUIRE(marks.discs.size() == GODOT_GRND_MARK_BLOCK_FLOATS);
    CHECK(marks.discs[0] == 1.0f);
    CHECK(marks.discs[1] == 1.5f);
    CHECK(marks.discs[2] == 0.5f);
    CHECK(marks.beds.empty());
    CHECK(marks.beyond == 0u);
}

TEST_CASE("every bed is marked with both ends and its half width, wherever it is laid") {
    GodotGrndRstResourceManager skin;
    lay_flat(skin);
    const std::vector<PlantGroundBed> beds = {
        PlantGroundBed{0.5f, 0.5f, 3.5f, 0.5f, 0.25f},
        PlantGroundBed{20.0f, 20.0f, 24.0f, 22.0f, 0.75f},
    };
    GodotGrndRstMarks marks;
    CHECK(mark_raster(skin, {}, beds, marks) == 0u);
    REQUIRE(marks.beds.size() == 2u * GODOT_GRND_MARK_BED_FLOATS);
    REQUIRE(marks.halves.size() == 2u);
    CHECK(marks.beds[0] == 0.5f);
    CHECK(marks.beds[2] == 3.5f);
    CHECK(marks.beds[4] == 20.0f);
    CHECK(marks.beds[7] == 22.0f);
    CHECK(marks.halves[0] == 0.25f);
    CHECK(marks.halves[1] == 0.75f);
}

TEST_CASE("discs and beds past the arrays of the shader are counted in beyond, the ones within stay marked") {
    GodotGrndRstResourceManager skin;
    lay_flat(skin);
    const std::vector<PlantGroundBlock> discs(GODOT_GRND_MARK_BLOCKS_MAX + 2u, PlantGroundBlock{1.0f, 1.0f, 0.5f, kFlatM});
    const std::vector<PlantGroundBed> beds(GODOT_GRND_MARK_BEDS_MAX + 3u, PlantGroundBed{0.5f, 0.5f, 1.5f, 0.5f, 0.25f});
    GodotGrndRstMarks marks;
    CHECK(mark_raster(skin, discs, beds, marks) == GODOT_GRND_MARK_BLOCKS_MAX);
    CHECK(marks.discs.size() == GODOT_GRND_MARK_BLOCKS_MAX * GODOT_GRND_MARK_BLOCK_FLOATS);
    CHECK(marks.halves.size() == GODOT_GRND_MARK_BEDS_MAX);
    CHECK(marks.beyond == 5u);
}

TEST_CASE("same_marks tells an equal set from one whose disc turned levelled, and a new pass replaces the old") {
    GodotGrndRstResourceManager skin;
    lay_flat(skin);
    std::vector<PlantGroundBlock> discs = {PlantGroundBlock{1.0f, 1.0f, 0.5f, kUnlevelM}};
    GodotGrndRstMarks before;
    GodotGrndRstMarks again;
    CHECK(mark_raster(skin, discs, {}, before) == 0u);
    CHECK(mark_raster(skin, discs, {}, again) == 0u);
    CHECK(same_marks(before, again));
    discs[0].height = kFlatM;
    GodotGrndRstMarks after;
    CHECK(mark_raster(skin, discs, {}, after) == 1u);
    CHECK_FALSE(same_marks(before, after));
    CHECK(mark_raster(skin, {}, {}, after) == 0u);
    CHECK(after.discs.empty());
    CHECK(same_marks(before, after));
}

TEST_CASE("a levelling tile is grey only where the class of its south-west node stands at the grey bound") {
    // the class store of T.25: chunk 1,0 carries the classes, the cell east 1, north 1 starts at a grey node
    GodotGrndRstResourceManager flats;
    REQUIRE(flats.lay_level(0u, 1u));
    flats.set_centre(0, 0);
    Tile classes = make_tile(0u, 1, 0, kSmallSide, 0.0f);
    classes.heights.assign(classes.heights.size(), 0.0f);
    classes.heights[kSmallSide + 1u] = GODOT_GROUND_FLAT_CLASS_MAX;
    classes.heights[1u] = GODOT_GROUND_FLAT_CLASS_MAX - 1.0f;  // the cell east 1 of the first row: steep, not grey
    GodotGrndRstBatch batch;
    batch.chunk_m = static_cast<float>(kChunkM);
    append_tile(batch, classes);
    REQUIRE(flats.store_batch(batch) == 1u);

    // a small tile lays its nodes 2 m apart (kChunkM over two cells): the grey node stands 2 m east and 2 m north
    // of the chunk corner, the steep node 2 m east of it on the first row
    const double spacing = kChunkM / static_cast<double>(kSmallSide - 1u);
    CHECK(ground_flat_grey(flats, 4.0 + 1.25 * spacing, 1.25 * spacing));   // inside the cell of the grey node
    CHECK(ground_flat_grey(flats, 4.0 + spacing, spacing));                 // on the grey node itself
    CHECK_FALSE(ground_flat_grey(flats, 4.0 + 0.9 * spacing, 0.9 * spacing));  // the cell south-west of it reads its own node, no blend
    CHECK_FALSE(ground_flat_grey(flats, 4.0 + 1.25 * spacing, 0.5 * spacing));  // a class one under the bound is no grey tile
    CHECK_FALSE(ground_flat_grey(flats, 0.5, -0.5));  // a chunk without classes: ase-terrain judges the stab itself
}

TEST_CASE("a stab snaps to the nearest corner of the levelling raster, and nothing without an edge") {
    constexpr double kTileM = 0.5;  // TER_CONST_FLAT_TILE_M of these cases, metres
    double corner_x = -9.0;
    double corner_z = -9.0;
    REQUIRE(ground_flat_corner(0.74, 1.26, kTileM, corner_x, corner_z));
    CHECK(corner_x == doctest::Approx(0.5));
    CHECK(corner_z == doctest::Approx(1.5));
    REQUIRE(ground_flat_corner(-0.26, 0.24, kTileM, corner_x, corner_z));  // west of the origin, south of a corner
    CHECK(corner_x == doctest::Approx(-0.5));
    CHECK(corner_z == doctest::Approx(0.0));
    REQUIRE(ground_flat_corner(3.0, -2.5, kTileM, corner_x, corner_z));  // a finger on the corner stays there
    CHECK(corner_x == doctest::Approx(3.0));
    CHECK(corner_z == doctest::Approx(-2.5));

    corner_x = -9.0;
    corner_z = -9.0;
    CHECK_FALSE(ground_flat_corner(0.74, 1.26, 0.0, corner_x, corner_z));   // before the edge came
    CHECK_FALSE(ground_flat_corner(0.74, 1.26, -kTileM, corner_x, corner_z));  // an edge that is no edge
    CHECK(corner_x == -9.0);  // a refused snap leaves the corner as it was
    CHECK(corner_z == -9.0);
}

}  // namespace ase::adp::godot
