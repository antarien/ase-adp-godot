/**
 * ASE ADAPTER TESTS - THE WINDOW STORE OF THE GROUND SKIN RASTER, WITHOUT GODOT
 *
 * @file        test_godot_grnd_rst_store.cpp
 * @design      DSGN_066
 * @brief       Holds GodotGrndRstResourceManager against the tiles of the raster port: layers, window, drops, heights
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 and 5. A tile
 *              of the port finds its layer by wrapping its chunk into the window of its level; a tile outside the
 *              window or before a centre is refused. The bytes of a tile land unchanged and the layer is listed once
 *              as changed. A centre that moves empties the layers whose chunk left; a head with side 0 removes its
 *              tile; a tile of another side lays the level anew. The height of a place is read on the south-west to
 *              north-east triangles from the finest level that holds the chunk, and an open cell answers no height.
 *              A batch of the host's thread keeps an earlier tick in front of a later one, and the store lays a batch
 *              down in that order, stopping at a head whose nodes are missing.
 *              The heights of the cases are quarters and halves a float holds exactly, so a copied height compares
 *              equal; a height read on a triangle is compared within kNear.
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

#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kSmallSide = 3u;     // nodes per side of a small tile: two cells per side
constexpr uint32_t kLargeSide = 5u;     // nodes per side of a tile of another side
constexpr double kChunkM = 4.0;         // metres per chunk edge in these cases: 2 m between two nodes of a small tile
constexpr double kNear = 1.0e-9;        // relative difference two heights may show and count as equal
constexpr float kSlopeEast = 0.5f;      // metres of rise per metre east of the plane case
constexpr float kSlopeNorth = 0.25f;    // metres of rise per metre north of the plane case
constexpr uint32_t kTakeCapacity = 16u; // layers one take may name in these cases

/** One tile as the port read gives it: head, heights, normal bytes, hole bytes. */
struct Tile {
    ase::kernel::KernelHostRasterTile head{};
    std::vector<float> heights;
    std::vector<uint8_t> normals;
    std::vector<uint8_t> holes;
};

uint32_t key_of(int32_t chunk) {
    return static_cast<uint32_t>(chunk) & GODOT_GRND_RST_KEY_MASK;
}

Tile make_tile(uint32_t level, int32_t chunk_x, int32_t chunk_z, uint32_t side, float base) {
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

/** A small tile whose nodes lie on the plane height = kSlopeEast x east + kSlopeNorth x north inside its chunk. */
Tile plane_tile(uint32_t level, int32_t chunk_x, int32_t chunk_z) {
    Tile tile = make_tile(level, chunk_x, chunk_z, kSmallSide, 0.0f);
    const auto spacing = static_cast<float>(kChunkM) / static_cast<float>(kSmallSide - 1u);
    for (uint32_t row = 0u; row < kSmallSide; ++row) {
        for (uint32_t column = 0u; column < kSmallSide; ++column) {
            tile.heights[row * kSmallSide + column] =
                kSlopeEast * static_cast<float>(column) * spacing + kSlopeNorth * static_cast<float>(row) * spacing;
        }
    }
    return tile;
}

uint32_t store(GodotGrndRstResourceManager& skin, const Tile& tile) {
    return skin.store_tile(tile.head, tile.heights.data(), tile.normals.data(), tile.holes.data());
}

uint32_t take_all(GodotGrndRstResourceManager& skin, uint32_t level, std::vector<uint32_t>& out) {
    out.assign(kTakeCapacity, GODOT_GRND_RST_LAYER_NONE);
    const uint32_t taken = skin.take_changed(level, out.data(), kTakeCapacity);
    out.resize(taken);
    return taken;
}

}  // namespace

TEST_CASE("a window lays 2 x reach + 1 chunks per side and refuses a level or reach beyond its bounds") {
    GodotGrndRstResourceManager skin;
    CHECK(skin.lay_level(0u, 0u));
    CHECK(skin.get_window(0u) == 1u);
    CHECK(skin.lay_level(1u, 1u));
    CHECK(skin.get_window(1u) == 3u);
    CHECK(skin.lay_level(2u, GODOT_GRND_RST_REACH_MAX));
    CHECK(skin.get_window(2u) == GODOT_GRND_RST_REACH_MAX * GODOT_GRND_RST_WINDOW_SIDES + 1u);
    CHECK_FALSE(skin.lay_level(ase::kernel::HostRasterLevelsMax, 1u));
    CHECK_FALSE(skin.lay_level(3u, GODOT_GRND_RST_REACH_MAX + 1u));
    CHECK(skin.get_window(3u) == 0u);
    CHECK(skin.get_window(ase::kernel::HostRasterLevelsMax) == 0u);
    CHECK(skin.get_side(1u) == 0u);
}

TEST_CASE("the 16-bit key of the port carries the chunk with its sign") {
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(5u) == 5);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(0xFFFFu) == -1);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(0x8000u) == -32768);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(0x7FFFu) == 32767);
    CHECK(GodotGrndRstResourceManager::get_chunk_of_key(key_of(-7)) == -7);
}

TEST_CASE("a chunk finds its layer by wrapping, inside the window only and only after a centre") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(1u, 1u));
    const Tile early = make_tile(1u, 0, 0, kSmallSide, 0.0f);
    CHECK(store(skin, early) == GODOT_GRND_RST_LAYER_NONE);
    CHECK(skin.get_layer(1u, 0, 0) == GODOT_GRND_RST_LAYER_NONE);

    skin.set_centre(0, 0);
    CHECK(skin.get_layer(1u, 0, 0) == 0u);
    CHECK(skin.get_layer(1u, 1, -1) == 1u + 2u * 3u);
    CHECK(skin.get_layer(1u, -1, 1) == 2u + 1u * 3u);
    CHECK(skin.get_layer(1u, 2, 0) == GODOT_GRND_RST_LAYER_NONE);
    CHECK(skin.get_layer(0u, 0, 0) == GODOT_GRND_RST_LAYER_NONE);

    // Nine chunks of the window take nine different layers.
    std::vector<uint8_t> seen(9u, 0u);
    for (int32_t z = -1; z <= 1; ++z) {
        for (int32_t x = -1; x <= 1; ++x) {
            const uint32_t layer = skin.get_layer(1u, x, z);
            REQUIRE(layer < 9u);
            CHECK(seen[layer] == 0u);
            seen[layer] = 1u;
        }
    }

    const Tile outside = make_tile(1u, 2, 0, kSmallSide, 0.0f);
    CHECK(store(skin, outside) == GODOT_GRND_RST_LAYER_NONE);
    CHECK_FALSE(skin.has_tile(1u, 2, 0));
}

TEST_CASE("a tile lands byte for byte and its layer is listed once until the drawing takes it") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(0, 0);
    const Tile tile = make_tile(1u, 1, -1, kSmallSide, 10.0f);
    const uint32_t layer = store(skin, tile);
    REQUIRE(layer == skin.get_layer(1u, 1, -1));
    CHECK(skin.has_tile(1u, 1, -1));
    CHECK(skin.get_side(1u) == kSmallSide);

    const float* heights = skin.get_heights(1u, layer);
    const uint8_t* normals = skin.get_normals(1u, layer);
    const uint8_t* holes = skin.get_holes(1u, layer);
    REQUIRE(heights != nullptr);
    REQUIRE(normals != nullptr);
    REQUIRE(holes != nullptr);
    for (uint32_t node = 0u; node < kSmallSide * kSmallSide; ++node) {
        CHECK(heights[node] == tile.heights[node]);
        CHECK(holes[node] == tile.holes[node]);
    }
    for (size_t part = 0u; part < tile.normals.size(); ++part) {
        CHECK(normals[part] == tile.normals[part]);
    }

    // The same tile again lists the layer no second time.
    CHECK(store(skin, tile) == layer);
    std::vector<uint32_t> taken;
    REQUIRE(take_all(skin, 1u, taken) == 1u);
    CHECK(taken[0] == layer);
    CHECK(take_all(skin, 1u, taken) == 0u);

    // A layer without a tile answers no bytes.
    const uint32_t empty = skin.get_layer(1u, 0, 0);
    CHECK(skin.get_heights(1u, empty) == nullptr);
    CHECK(skin.get_normals(1u, empty) == nullptr);
    CHECK(skin.get_holes(1u, empty) == nullptr);
}

TEST_CASE("a tile without its blocks or with a side out of bounds is refused") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    skin.set_centre(0, 0);
    Tile tile = make_tile(0u, 0, 0, kSmallSide, 0.0f);
    CHECK(skin.store_tile(tile.head, nullptr, tile.normals.data(), tile.holes.data()) == GODOT_GRND_RST_LAYER_NONE);
    CHECK(skin.store_tile(tile.head, tile.heights.data(), nullptr, tile.holes.data()) == GODOT_GRND_RST_LAYER_NONE);
    CHECK(skin.store_tile(tile.head, tile.heights.data(), tile.normals.data(), nullptr) == GODOT_GRND_RST_LAYER_NONE);
    tile.head.side = GODOT_GRND_RST_CELL_NODES_MIN - 1u;
    CHECK(store(skin, tile) == GODOT_GRND_RST_LAYER_NONE);
    tile.head.side = ase::kernel::HostRasterSideMax + 1u;
    CHECK(store(skin, tile) == GODOT_GRND_RST_LAYER_NONE);
    CHECK_FALSE(skin.has_tile(0u, 0, 0));
    std::vector<uint32_t> taken;
    CHECK(take_all(skin, 0u, taken) == 0u);
}

TEST_CASE("a centre that moves empties the layers whose chunk left the window, and only those") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(0, 0);
    const uint32_t west = store(skin, make_tile(1u, -1, 0, kSmallSide, 1.0f));
    const uint32_t middle = store(skin, make_tile(1u, 0, 0, kSmallSide, 2.0f));
    REQUIRE(west != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(middle != GODOT_GRND_RST_LAYER_NONE);
    std::vector<uint32_t> taken;
    REQUIRE(take_all(skin, 1u, taken) == 2u);

    CHECK(skin.set_centre(1, 0) == 1u);
    CHECK_FALSE(skin.has_tile(1u, -1, 0));
    CHECK(skin.has_tile(1u, 0, 0));
    CHECK(skin.get_heights(1u, west) == nullptr);
    REQUIRE(take_all(skin, 1u, taken) == 1u);
    CHECK(taken[0] == west);

    // The chunk that entered takes the freed layer: 2 wraps to the place of -1 in a window of 3.
    CHECK(skin.get_layer(1u, 2, 0) == west);
    CHECK_FALSE(skin.has_tile(1u, 2, 0));
    CHECK(store(skin, make_tile(1u, 2, 0, kSmallSide, 3.0f)) == west);
    CHECK(skin.has_tile(1u, 2, 0));

    // A centre that stays empties nothing.
    CHECK(skin.set_centre(1, 0) == 0u);
}

TEST_CASE("a head with side 0 removes its tile and lists the layer") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    skin.set_centre(4, -3);
    const uint32_t layer = store(skin, make_tile(0u, 4, -3, kSmallSide, 0.0f));
    REQUIRE(layer == 0u);
    std::vector<uint32_t> taken;
    REQUIRE(take_all(skin, 0u, taken) == 1u);

    Tile drop = make_tile(0u, 4, -3, kSmallSide, 0.0f);
    drop.head.side = 0u;
    CHECK(skin.store_tile(drop.head, nullptr, nullptr, nullptr) == layer);
    CHECK_FALSE(skin.has_tile(0u, 4, -3));
    REQUIRE(take_all(skin, 0u, taken) == 1u);
    CHECK(taken[0] == layer);

    // A second drop of the same chunk changes nothing.
    CHECK(skin.store_tile(drop.head, nullptr, nullptr, nullptr) == layer);
    CHECK(take_all(skin, 0u, taken) == 0u);
}

TEST_CASE("a tile of another side lays the level anew and empties the tiles of the old side") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(0, 0);
    REQUIRE(store(skin, make_tile(1u, 0, 0, kSmallSide, 0.0f)) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(skin.get_side(1u) == kSmallSide);
    const uint32_t layer = store(skin, make_tile(1u, 1, 1, kLargeSide, 7.0f));
    REQUIRE(layer != GODOT_GRND_RST_LAYER_NONE);
    CHECK(skin.get_side(1u) == kLargeSide);
    CHECK_FALSE(skin.has_tile(1u, 0, 0));
    CHECK(skin.has_tile(1u, 1, 1));
    const float* heights = skin.get_heights(1u, layer);
    REQUIRE(heights != nullptr);
    CHECK(heights[kLargeSide * kLargeSide - 1u] == 7.0f + static_cast<float>(kLargeSide * kLargeSide - 1u));
}

TEST_CASE("the height of a place lies on the triangles of the split grid the shader draws") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);

    // On a plane every triangle gives the plane, also in a chunk west of node 0.
    REQUIRE(store(skin, plane_tile(0u, 0, 0)) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(store(skin, plane_tile(0u, -1, 0)) != GODOT_GRND_RST_LAYER_NONE);
    double height = 0.0;
    REQUIRE(skin.get_height(1.25, 2.75, kChunkM, height));
    CHECK(height == doctest::Approx(0.5 * 1.25 + 0.25 * 2.75).epsilon(kNear));
    REQUIRE(skin.get_height(-1.0, 0.5, kChunkM, height));
    CHECK(height == doctest::Approx(0.5 * 3.0 + 0.25 * 0.5).epsilon(kNear));

    // One raised north-east corner: both triangles of the cell read it through the diagonal only.
    Tile peak = make_tile(0u, 1, 0, kSmallSide, 0.0f);
    for (float& value : peak.heights) {
        value = 0.0f;
    }
    peak.heights[kSmallSide + 1u] = 1.0f;
    REQUIRE(store(skin, peak) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(skin.get_height(4.0 + 1.0, 0.5, kChunkM, height));   // east 0.5, north 0.25: the south-east triangle
    CHECK(height == doctest::Approx(0.25).epsilon(kNear));
    REQUIRE(skin.get_height(4.0 + 0.5, 1.0, kChunkM, height));   // east 0.25, north 0.5: the north-west triangle
    CHECK(height == doctest::Approx(0.25).epsilon(kNear));
    REQUIRE(skin.get_height(4.0 + 1.0, 1.0, kChunkM, height));   // on the diagonal
    CHECK(height == doctest::Approx(0.5).epsilon(kNear));

    // No level holds the chunk, or the edge is no edge: no height.
    CHECK_FALSE(skin.get_height(0.5, -0.5, kChunkM, height));
    CHECK_FALSE(skin.get_height(0.5, 0.5, 0.0, height));
}

TEST_CASE("an open cell answers no height, its neighbour does") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    skin.set_centre(0, 0);
    Tile tile = plane_tile(0u, 0, 0);
    tile.holes[0] = GODOT_GRND_RST_HOLE_OPEN;
    REQUIRE(store(skin, tile) != GODOT_GRND_RST_LAYER_NONE);
    double height = 0.0;
    CHECK_FALSE(skin.get_height(0.5, 0.5, kChunkM, height));
    REQUIRE(skin.get_height(2.5, 0.5, kChunkM, height));
    CHECK(height == doctest::Approx(0.5 * 2.5 + 0.25 * 0.5).epsilon(kNear));
}

TEST_CASE("the height comes from the finest level that holds the chunk") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 0u));
    REQUIRE(skin.lay_level(1u, 1u));
    skin.set_centre(0, 0);
    Tile fine = make_tile(0u, 0, 0, kSmallSide, 0.0f);
    Tile coarse = make_tile(1u, 0, 0, kSmallSide, 0.0f);
    Tile ring = make_tile(1u, 1, 0, kSmallSide, 0.0f);
    for (uint32_t node = 0u; node < kSmallSide * kSmallSide; ++node) {
        fine.heights[node] = 1.0f;
        coarse.heights[node] = 2.0f;
        ring.heights[node] = 3.0f;
    }
    REQUIRE(store(skin, fine) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(store(skin, coarse) != GODOT_GRND_RST_LAYER_NONE);
    REQUIRE(store(skin, ring) != GODOT_GRND_RST_LAYER_NONE);
    double height = 0.0;
    REQUIRE(skin.get_height(1.0, 1.0, kChunkM, height));
    CHECK(height == doctest::Approx(1.0).epsilon(kNear));
    REQUIRE(skin.get_height(5.0, 1.0, kChunkM, height));
    CHECK(height == doctest::Approx(3.0).epsilon(kNear));
}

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
    for (const Tile* tile : {&first, &east}) {
        older.heads.push_back(tile->head);
        older.heights.insert(older.heights.end(), tile->heights.begin(), tile->heights.end());
        older.normals.insert(older.normals.end(), tile->normals.begin(), tile->normals.end());
        older.holes.insert(older.holes.end(), tile->holes.begin(), tile->holes.end());
    }
    ase::kernel::KernelHostRasterTile dropped = east.head;
    dropped.side = 0u;
    newer.heads.push_back(dropped);
    newer.heads.push_back(again.head);
    newer.heights = again.heights;
    newer.normals = again.normals;
    newer.holes = again.holes;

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
    const Tile whole = make_tile(0u, 0, 0, kSmallSide, 0.0f);
    GodotGrndRstBatch batch;
    batch.heads.push_back(whole.head);
    batch.heads.push_back(make_tile(0u, 1, 0, kSmallSide, 0.0f).head);
    batch.heights = whole.heights;
    batch.normals = whole.normals;
    batch.holes = whole.holes;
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
    const Tile stale = make_tile(0u, -1, 0, kSmallSide, 5.0f);
    older.heads.push_back(stale.head);
    older.heights = stale.heights;
    older.normals = stale.normals;
    older.holes = stale.holes;
    GodotGrndRstBatch restarted;
    restarted.reset = true;
    const Tile fresh = make_tile(0u, 1, 0, kSmallSide, 9.0f);
    restarted.heads.push_back(fresh.head);
    restarted.heights = fresh.heights;
    restarted.normals = fresh.normals;
    restarted.holes = fresh.holes;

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

TEST_CASE("clear_all empties every window and forgets the centre") {
    GodotGrndRstResourceManager skin;
    REQUIRE(skin.lay_level(0u, 1u));
    skin.set_centre(0, 0);
    REQUIRE(store(skin, make_tile(0u, 0, 0, kSmallSide, 0.0f)) != GODOT_GRND_RST_LAYER_NONE);
    skin.clear_all();
    CHECK(skin.get_window(0u) == 0u);
    CHECK(skin.get_side(0u) == 0u);
    CHECK_FALSE(skin.has_tile(0u, 0, 0));
    double height = 0.0;
    CHECK_FALSE(skin.get_height(1.0, 1.0, kChunkM, height));
    REQUIRE(skin.lay_level(0u, 1u));
    CHECK(store(skin, make_tile(0u, 0, 0, kSmallSide, 0.0f)) == GODOT_GRND_RST_LAYER_NONE);
}

}  // namespace ase::adp::godot
