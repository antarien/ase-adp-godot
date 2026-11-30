/**
 * ASE ADAPTER TESTS - THE FIXED RING GRID OF THE GROUND SKIN, WITHOUT GODOT
 *
 * @file        test_godot_grnd_clip_grid.cpp
 * @design      DSGN_066
 * @brief       Holds GodotGrndClipGrid against its window: full square, ring, diagonal, closed rim, origin
 * @description usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 2. The finest
 *              level is a full grid of (2 x reach + 1) x cells_per_chunk cells per side; every coarser level is a ring
 *              that leaves open the window of the next finer level and lays no vertex for a node strictly inside it.
 *              Every cell is the two triangles sw, se, ne and sw, ne, nw, the split of ase-render-data and of
 *              GodotGrndRstResourceManager::get_height. Every edge on the rim of a hole belongs to exactly one
 *              triangle of the ring, so the finer level meets it edge on edge. The origin of a window moves by whole
 *              chunks with the chunk of the figure. Every compared value is a whole number a float holds exactly.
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

#include <ase/adp/godot/ground/godot_grnd_clip_grid.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/math/math.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kFineCells = 64u;     // cells per chunk of the finest level in these cases
constexpr uint32_t kRingCells = 16u;     // cells per chunk of the ring cases
constexpr uint32_t kEdgeKinds = 4u;      // edge slots per lattice node: east, north, diagonal, spare
constexpr uint32_t kEdgeEast = 0u;       // slot of the edge from a node to its east neighbour
constexpr uint32_t kEdgeNorth = 1u;      // slot of the edge from a node to its north neighbour
constexpr uint32_t kEdgeDiagonal = 2u;   // slot of the edge from a node to its north-east neighbour
constexpr double kChunkM = 8.0;          // metres per chunk edge of the origin cases

/** The node east of a vertex. */
float east_of(const GodotGrndClipGrid& grid, int32_t vertex) {
    return grid.get_positions()[static_cast<size_t>(vertex) * GODOT_GRND_CLIP_POSITION_FLOATS];
}

/** The node north of a vertex. */
float north_of(const GodotGrndClipGrid& grid, int32_t vertex) {
    return grid.get_positions()[static_cast<size_t>(vertex) * GODOT_GRND_CLIP_POSITION_FLOATS + 2u];
}

/** The lattice number of the node of a vertex, row by row from the south-west. */
uint32_t node_of(const GodotGrndClipGrid& grid, int32_t vertex) {
    const uint32_t nodes = grid.get_cells_side() + 1u;
    return static_cast<uint32_t>(north_of(grid, vertex)) * nodes + static_cast<uint32_t>(east_of(grid, vertex));
}

/** How often every edge of the grid is used by a triangle, kEdgeKinds slots per node at its south-west end. */
std::vector<uint32_t> count_edges(const GodotGrndClipGrid& grid) {
    const uint32_t nodes = grid.get_cells_side() + 1u;
    std::vector<uint32_t> edges(static_cast<size_t>(nodes) * nodes * kEdgeKinds, 0u);
    const std::vector<int32_t>& indices = grid.get_indices();
    const auto count = [&](int32_t a, int32_t b) {
        const uint32_t low = ase::math::min(node_of(grid, a), node_of(grid, b));
        const uint32_t high = ase::math::max(node_of(grid, a), node_of(grid, b));
        const uint32_t step = high - low;
        const uint32_t kind = step == 1u ? kEdgeEast : (step == nodes ? kEdgeNorth : kEdgeDiagonal);
        edges[static_cast<size_t>(low) * kEdgeKinds + kind] += 1u;
    };
    for (size_t at = 0u; at + 2u < indices.size(); at += 3u) {
        count(indices[at], indices[at + 1u]);
        count(indices[at + 1u], indices[at + 2u]);
        count(indices[at + 2u], indices[at]);
    }
    return edges;
}

}  // namespace

TEST_CASE("the finest level is a full grid of its window") {
    GodotGrndClipGrid fine;
    REQUIRE(fine.build(0u, kFineCells, 0u, GODOT_GRND_CLIP_HOLE_NONE));
    CHECK(fine.get_cells_side() == kFineCells);
    CHECK(fine.get_cells() == kFineCells * kFineCells);
    CHECK(fine.get_positions().size() == (kFineCells + 1u) * (kFineCells + 1u) * GODOT_GRND_CLIP_POSITION_FLOATS);
    CHECK(fine.get_custom().size() == (kFineCells + 1u) * (kFineCells + 1u) * GODOT_GRND_CLIP_CUSTOM_FLOATS);
    CHECK(fine.get_indices().size() == kFineCells * kFineCells * GODOT_GRND_CLIP_CELL_INDICES);
}

TEST_CASE("a coarser level is a ring that lays no vertex inside the window of the finer level") {
    // 3 x 3 chunks of 16 cells, the middle chunk open: 15 x 15 nodes stand strictly inside the hole.
    GodotGrndClipGrid ring;
    REQUIRE(ring.build(1u, kRingCells, 1u, 0u));
    const uint32_t side = 3u * kRingCells;
    CHECK(ring.get_cells_side() == side);
    CHECK(ring.get_cells() == side * side - kRingCells * kRingCells);
    const uint32_t inner = kRingCells - 1u;
    CHECK(ring.get_positions().size() == ((side + 1u) * (side + 1u) - inner * inner) * GODOT_GRND_CLIP_POSITION_FLOATS);
    const std::vector<float>& custom = ring.get_custom();
    const auto low = static_cast<float>(kRingCells);
    const auto high = static_cast<float>(2u * kRingCells);
    uint32_t inside = 0u;
    for (size_t at = 0u; at < custom.size(); at += GODOT_GRND_CLIP_CUSTOM_FLOATS) {
        CHECK(custom[at + 2u] == 1.0f);
        CHECK(custom[at + 3u] == 0.0f);
        if (custom[at] > low && custom[at] < high && custom[at + 1u] > low && custom[at + 1u] < high) {
            ++inside;
        }
    }
    CHECK(inside == 0u);
}

TEST_CASE("a level without cells or with a hole as wide as its window lays no grid") {
    GodotGrndClipGrid refused;
    CHECK_FALSE(refused.build(2u, 4u, 1u, 1u));
    CHECK(refused.get_cells() == 0u);
    CHECK(refused.get_cells_side() == 0u);
    CHECK_FALSE(refused.build(2u, 4u, 1u, 2u));
    CHECK_FALSE(refused.build(0u, 0u, 1u, GODOT_GRND_CLIP_HOLE_NONE));
    CHECK(refused.get_indices().empty());
    CHECK(refused.get_positions().empty());
}

TEST_CASE("every cell is split along its south-west to north-east diagonal") {
    GodotGrndClipGrid ring;
    REQUIRE(ring.build(2u, 4u, 2u, 1u));
    const std::vector<int32_t>& indices = ring.get_indices();
    REQUIRE(indices.size() == static_cast<size_t>(ring.get_cells()) * GODOT_GRND_CLIP_CELL_INDICES);
    for (size_t at = 0u; at < indices.size(); at += GODOT_GRND_CLIP_CELL_INDICES) {
        const int32_t sw = indices[at];
        const int32_t se = indices[at + 1u];
        const int32_t ne = indices[at + 2u];
        const int32_t nw = indices[at + 5u];
        CHECK(indices[at + 3u] == sw);
        CHECK(indices[at + 4u] == ne);
        CHECK(east_of(ring, se) == east_of(ring, sw) + 1.0f);
        CHECK(north_of(ring, se) == north_of(ring, sw));
        CHECK(east_of(ring, ne) == east_of(ring, sw) + 1.0f);
        CHECK(north_of(ring, ne) == north_of(ring, sw) + 1.0f);
        CHECK(east_of(ring, nw) == east_of(ring, sw));
        CHECK(north_of(ring, nw) == north_of(ring, sw) + 1.0f);
    }
}

TEST_CASE("every edge on the rim of a hole belongs to exactly one triangle of the ring") {
    // 9 x 9 chunks of 2 cells, the 5 x 5 chunks around the centre open.
    GodotGrndClipGrid ring;
    REQUIRE(ring.build(3u, 2u, 4u, 2u));
    const uint32_t nodes = ring.get_cells_side() + 1u;
    const uint32_t first = (4u - 2u) * 2u;
    const uint32_t end = first + 5u * 2u;
    const std::vector<uint32_t> edges = count_edges(ring);
    const auto used = [&](uint32_t east, uint32_t north, uint32_t kind) {
        return edges[(static_cast<size_t>(north) * nodes + east) * kEdgeKinds + kind];
    };
    for (uint32_t t = first; t < end; ++t) {
        CHECK(used(t, first, kEdgeEast) == 1u);
        CHECK(used(t, end, kEdgeEast) == 1u);
        CHECK(used(first, t, kEdgeNorth) == 1u);
        CHECK(used(end, t, kEdgeNorth) == 1u);
    }
    // An edge inside the hole is used by no triangle; an edge inside the ring by two.
    CHECK(used(first + 1u, first + 1u, kEdgeEast) == 0u);
    CHECK(used(first + 1u, first + 1u, kEdgeDiagonal) == 0u);
    CHECK(used(0u, 1u, kEdgeEast) == 2u);
}

TEST_CASE("the origin of a window moves with the chunk of the figure by whole chunks") {
    CHECK(GodotGrndClipGrid::get_origin(0, 0u, kChunkM) == 0.0);
    CHECK(GodotGrndClipGrid::get_origin(0, 1u, kChunkM) == -kChunkM);
    CHECK(GodotGrndClipGrid::get_origin(3, 4u, kChunkM) == -kChunkM);
    CHECK(GodotGrndClipGrid::get_origin(-2, 2u, kChunkM) == -4.0 * kChunkM);
}

}  // namespace ase::adp::godot
