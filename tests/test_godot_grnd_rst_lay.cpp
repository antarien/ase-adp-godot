/**
 * ASE ADAPTER TESTS - THE SKIN UNDER THE WATER FROM THE GROUND SKIN RASTER, WITHOUT GODOT
 *
 * @file        test_godot_grnd_rst_lay.cpp
 * @design      DSGN_066
 * @brief       Holds lay_raster_ground and water_ground_boxes against the heights, normals and holes of the window store
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 4 and T.7a
 *              point 3. The water of brooks and pits, the ice of the glaciers and the line of the brook sign lie on
 *              the ground the skin draws, read from the window store as the arrays build_ground laid. A box over a
 *              whole chunk lays every node of its tile at the tile's height with the normal its bytes carry; a box
 *              of a point lays the one cell holding it; a chunk takes its finest level; an open cell lays no
 *              triangles; a box that ends on a chunk edge takes nothing beyond it; a store without a chunk edge lays
 *              nothing. water_ground_boxes gives a bed its reach, a wet pit its point and a glacier its chunk.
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

#include <ase/adp/godot/ground/godot_grnd_rst_lay.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_lay/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

using test_tiles::append_tile;
using test_tiles::kChunkM;
using test_tiles::kLargeSide;
using test_tiles::kSmallSide;
using test_tiles::make_tile;
using test_tiles::Tile;

namespace {

constexpr float kBase = 10.0f;  // the height of node 0 of the tiles of these cases, metres; node n stands at kBase + n

/** A store whose windows of level 0 and 1 reach one chunk around chunk 0,0, with `tiles` laid through one batch. */
void lay(GodotGrndRstResourceManager& skin, const std::vector<Tile>& tiles) {
    REQUIRE(skin.lay_level(0u, 1u));
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(0, 0);
    GodotGrndRstBatch batch;
    batch.chunk_m = static_cast<float>(kChunkM);
    for (const Tile& tile : tiles) {
        append_tile(batch, tile);
    }
    REQUIRE(skin.store_batch(batch) == static_cast<uint32_t>(tiles.size()));
}

/** The vertex of `arrays` at world `x`, `z`, or -1 without one. */
int32_t vertex_at(const PlantMeshArrays& arrays, float x, float z) {
    for (std::size_t v = 0u; v < arrays.positions.size() / GODOT_GRND_LAY_VERTEX_FLOATS; ++v) {
        if (arrays.positions[v * 3u] == doctest::Approx(x) && arrays.positions[v * 3u + 2u] == doctest::Approx(z)) {
            return static_cast<int32_t>(v);
        }
    }
    return -1;
}

}  // namespace

TEST_CASE("a box over a whole chunk lays every node of its tile at its height, with the normal its bytes carry") {
    GodotGrndRstResourceManager skin;
    lay(skin, {make_tile(0u, 0, 0, kSmallSide, kBase)});
    PlantMeshArrays arrays;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{0.0, 0.0, kChunkM, kChunkM}}, arrays) == 4u);
    REQUIRE(arrays.positions.size() == 9u * 3u);
    CHECK(arrays.normals.size() == 9u * 3u);
    CHECK(arrays.uvs.size() == 9u * 2u);
    CHECK(arrays.indices.size() == 4u * GODOT_GRND_LAY_CELL_INDICES);
    // node 4 of the tile, the middle, stands at x 2, z 2 at kBase + 4
    const int32_t middle = vertex_at(arrays, 2.0f, 2.0f);
    REQUIRE(middle >= 0);
    CHECK(arrays.positions[static_cast<std::size_t>(middle) * 3u + 1u] == doctest::Approx(kBase + 4.0f));
    // its normal bytes are 9 and 10 (make_tile counts the bytes from 1): east 9/127, north 10/127, up the rest
    const float east = 9.0f / GODOT_GRND_LAY_NORMAL_UNIT;
    const float north = 10.0f / GODOT_GRND_LAY_NORMAL_UNIT;
    CHECK(arrays.normals[static_cast<std::size_t>(middle) * 3u] == doctest::Approx(east));
    CHECK(arrays.normals[static_cast<std::size_t>(middle) * 3u + 1u] ==
          doctest::Approx(std::sqrt(1.0f - east * east - north * north)));
    CHECK(arrays.normals[static_cast<std::size_t>(middle) * 3u + 2u] == doctest::Approx(north));
    // the first cell names sw, se, ne and sw, ne, nw over the nodes at (0,0), (2,0), (2,2), (0,2)
    CHECK(arrays.indices[0] == vertex_at(arrays, 0.0f, 0.0f));
    CHECK(arrays.indices[1] == vertex_at(arrays, 2.0f, 0.0f));
    CHECK(arrays.indices[2] == middle);
    CHECK(arrays.indices[5] == vertex_at(arrays, 0.0f, 2.0f));
}

TEST_CASE("a box of a point lays the one cell that holds it") {
    GodotGrndRstResourceManager skin;
    lay(skin, {make_tile(0u, 0, 0, kSmallSide, kBase)});
    PlantMeshArrays arrays;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{3.0, 1.0, 3.0, 1.0}}, arrays) == 1u);
    CHECK(arrays.positions.size() == 4u * 3u);
    CHECK(vertex_at(arrays, 2.0f, 0.0f) >= 0);
    CHECK(vertex_at(arrays, 4.0f, 2.0f) >= 0);
    CHECK(vertex_at(arrays, 0.0f, 0.0f) < 0);
}

TEST_CASE("an open cell lays no triangles, and a chunk takes its finest level") {
    GodotGrndRstResourceManager skin;
    Tile mouth = make_tile(0u, 0, 0, kSmallSide, kBase);
    mouth.holes[0] = GODOT_GRND_RST_HOLE_OPEN;  // the south-west cell is a mouth
    lay(skin, {mouth, make_tile(1u, 0, 0, kLargeSide, kBase), make_tile(1u, 1, 0, kLargeSide, kBase)});
    PlantMeshArrays arrays;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{0.0, 0.0, kChunkM, kChunkM}}, arrays) == 3u);
    CHECK(arrays.positions.size() == 9u * 3u);  // the nodes of level 0 still stand, only the cell is left out
    // chunk 1,0 holds only level 1: its 4 x 4 cells
    PlantMeshArrays coarse;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{kChunkM, 0.0, 2.0 * kChunkM, kChunkM}}, coarse) == 16u);
}

TEST_CASE("a box that ends on a chunk edge takes nothing beyond it; no chunk edge, no box lays nothing") {
    GodotGrndRstResourceManager skin;
    lay(skin, {make_tile(0u, 0, 0, kSmallSide, kBase), make_tile(0u, 1, 0, kSmallSide, kBase)});
    PlantMeshArrays arrays;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{0.0, 0.0, kChunkM, kChunkM}}, arrays) == 4u);
    CHECK(vertex_at(arrays, 6.0f, 0.0f) < 0);
    // a box into the next chunk lays the cells of both its tiles it touches: all four of chunk 0,0 and, up to x 6, the
    // two columns of chunk 1,0 over its two rows
    PlantMeshArrays both;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{0.0, 0.0, 1.5 * kChunkM, kChunkM}}, both) == 8u);
    // a box turned inside out, a box without a place and a store without a chunk edge lay nothing
    PlantMeshArrays none;
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{2.0, 0.0, 1.0, 1.0}}, none) == 0u);
    CHECK(lay_raster_ground(skin, {GodotGrndRstBox{std::nan(""), 0.0, 1.0, 1.0}}, none) == 0u);
    GodotGrndRstResourceManager empty;
    CHECK(lay_raster_ground(empty, {GodotGrndRstBox{0.0, 0.0, kChunkM, kChunkM}}, none) == 0u);
    CHECK(none.positions.empty());
}

TEST_CASE("water_ground_boxes: a bed with its reach, a wet pit its point, a glacier its chunk") {
    VivariumStreamView brook;
    brook.x = 3.0;
    brook.z = 1.0;
    brook.end_x = 1.0;
    brook.end_z = 1.0;
    brook.half_m = 0.5;
    VivariumPitView wet;
    wet.x = 2.5;
    wet.z = 3.5;
    wet.depth_m = 0.2;
    VivariumPitView dry = wet;
    dry.depth_m = 0.0;
    VivariumPitView unanswered = wet;
    unanswered.depth_m = std::nan("");
    VivariumGlacierView ice;
    ice.chunk_x = 1.0;
    ice.chunk_z = -1.0;
    ice.chunk_m = kChunkM;
    VivariumGlacierView placeless = ice;
    placeless.chunk_x = std::nan("");
    const std::vector<GodotGrndRstBox> boxes = water_ground_boxes({brook}, {wet, dry, unanswered}, {ice, placeless});
    REQUIRE(boxes.size() == 3u);
    // the bed from x 1 to 3 at z 1, half its width plus as much again of swing: 0.5 + 0.5
    CHECK(boxes[0].west == doctest::Approx(0.0));
    CHECK(boxes[0].east == doctest::Approx(4.0));
    CHECK(boxes[0].south == doctest::Approx(0.0));
    CHECK(boxes[0].north == doctest::Approx(2.0));
    CHECK(boxes[1].west == doctest::Approx(2.5));
    CHECK(boxes[1].north == doctest::Approx(3.5));
    CHECK(boxes[2].west == doctest::Approx(kChunkM));
    CHECK(boxes[2].south == doctest::Approx(-kChunkM));
    CHECK(boxes[2].east == doctest::Approx(2.0 * kChunkM));
    CHECK(boxes[2].north == doctest::Approx(0.0));
}

}  // namespace ase::adp::godot
