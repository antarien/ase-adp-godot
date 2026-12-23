/**
 * ASE ADAPTER TESTS - BUILD OF THE GROUND OF THE PLANT VIEW WITHOUT GODOT
 *
 * @file        test_godot_plant_ground_build.cpp
 * @design      DSGN_066
 * @brief       Pins that build_ground lays the same mesh over its flat slot table and over its map
 * @description PLAN_ASE_VIVARIUM_PHASE_12_PERF, P0760: build_ground keeps the slot of every object id in a flat
 *              table over the span of the ids where that span is at most GODOT_GROUND_SLOT_SPAN_FACTOR times the
 *              samples, and in a map where the ids lie farther apart. Both must lay the same vertices and triangles,
 *              draw a twice named sample once and leave a cell with a missing corner undrawn - also a corner below
 *              the lowest id of the table. The mesh over dense ids, its winding and its marks stand in
 *              test_godot_plant_ground.cpp; this file holds the two places of a slot against each other. The
 *              area and the stride of the sparse ids are numbers of the test, on purpose: a stride far above the
 *              span factor sends the ids into the map, never a value of the adapter.
 *
 *              THE BLOCKS OF THE BUILD (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28 points 2, 3 and 6, usecase:101266 mesh
 *              the ground cells): ground_block_key floors a place over GODOT_GROUND_BLOCK_M on both sides of the
 *              origin and on the edge itself, and ground_blocks_of_cells names exactly the blocks of the cells a
 *              moved sample is a corner of, each once, and none for a move no cell names.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-12-09
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/godot_plant_ground_block.hpp>
#include <ase/adp/godot/ground_block/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

namespace ase::adp::godot {

namespace {

/** A 3 x 3 area whose object id is (row * 3 + column) times `stride`, one metre apart, flat, normal up. */
std::vector<VivariumTerrainView> area_samples(uint32_t stride) {
    std::vector<VivariumTerrainView> samples;
    for (uint32_t row = 0u; row < 3u; ++row) {
        for (uint32_t column = 0u; column < 3u; ++column) {
            VivariumTerrainView sample;
            sample.object_id = (row * 3u + column) * stride;
            sample.x = static_cast<double>(column);
            sample.z = static_cast<double>(row);
            sample.ny = 1.0;
            sample.u = sample.x;
            sample.v = sample.z;
            samples.push_back(sample);
        }
    }
    return samples;
}

/** The four cells of that area, their corners named by the same ids. */
std::vector<VivariumGroundCellView> area_cells(uint32_t stride) {
    std::vector<VivariumGroundCellView> cells;
    for (uint32_t row = 0u; row < 2u; ++row) {
        for (uint32_t column = 0u; column < 2u; ++column) {
            VivariumGroundCellView cell;
            cell.object_id = (row * 3u + column) * stride;
            cell.sw = (row * 3u + column) * stride;
            cell.se = (row * 3u + column + 1u) * stride;
            cell.ne = ((row + 1u) * 3u + column + 1u) * stride;
            cell.nw = ((row + 1u) * 3u + column) * stride;
            cells.push_back(cell);
        }
    }
    return cells;
}

}  // namespace

TEST_CASE("P0760: the flat slot table and the map lay the same ground") {
    const uint32_t dense = 1u;
    const uint32_t sparse = 1000u;
    REQUIRE(static_cast<uint64_t>(8u * sparse + 1u) > 9u * GODOT_GROUND_SLOT_SPAN_FACTOR);  // the sparse ids go to the map
    PlantMeshArrays flat_mesh;
    std::vector<PlantGroundSlot> flat_slots;
    REQUIRE(build_ground(area_samples(dense), area_cells(dense), flat_mesh, flat_slots) == 4u);
    PlantMeshArrays map_mesh;
    std::vector<PlantGroundSlot> map_slots;
    CHECK(build_ground(area_samples(sparse), area_cells(sparse), map_mesh, map_slots) == 4u);
    CHECK(map_mesh.positions == flat_mesh.positions);
    CHECK(map_mesh.normals == flat_mesh.normals);
    CHECK(map_mesh.uvs == flat_mesh.uvs);
    CHECK(map_mesh.indices == flat_mesh.indices);
    REQUIRE(map_slots.size() == flat_slots.size());
    for (std::size_t v = 0u; v < map_slots.size(); ++v) {
        CHECK(map_slots[v].vertex == flat_slots[v].vertex);
    }
}

TEST_CASE("P0760: both places of a slot draw a twice named sample once and leave a cell without its corner undrawn") {
    for (const uint32_t stride : {1u, 1000u}) {
        CAPTURE(stride);
        std::vector<VivariumTerrainView> samples = area_samples(stride);
        // the south-west corner of the first cell is gone - over the flat table it lies below the lowest id - and the
        // first remaining sample is named a second time at the end
        samples.erase(samples.begin());
        samples.push_back(samples.front());
        PlantMeshArrays mesh;
        std::vector<PlantGroundSlot> slots;
        CHECK(build_ground(samples, area_cells(stride), mesh, slots) == 3u);
        CHECK(mesh.positions.size() == 8u * 3u);
        CHECK(mesh.indices.size() == 3u * 6u);
        REQUIRE(slots.size() == 9u);
        CHECK(slots.back().object_id == samples.front().object_id);
        CHECK(slots.back().vertex == -1);
        CHECK(slots.front().vertex == 0);
    }
}

TEST_CASE("B1316: a gallery floor and a wall that share their south-west corner are both drawn") {
    // Four floor corners at -2 m and two ceiling corners at -0.5 m over the southern edge, ids as ase-pl-ptg files
    // them: the gallery samples on the terrain port, the floor cell and the southern wall on the cell port, each
    // cell under its own row (11 and 12), the wall naming the floor's south-west corner as its own.
    std::vector<VivariumTerrainView> samples;
    const auto corner = [&samples](uint32_t id, double x, double height, double z, double ny, double nz) {
        VivariumTerrainView sample;
        sample.object_id = id;
        sample.x = x;
        sample.height = height;
        sample.z = z;
        sample.ny = ny;
        sample.nz = nz;
        sample.u = x;
        sample.v = z;
        samples.push_back(sample);
    };
    corner(1u, 0.0, -2.0, 0.0, 0.6, 0.8);
    corner(2u, 1.0, -2.0, 0.0, 0.6, 0.8);
    corner(3u, 1.0, -2.0, 1.0, 1.0, 0.0);
    corner(4u, 0.0, -2.0, 1.0, 1.0, 0.0);
    corner(5u, 0.0, -0.5, 0.0, -0.6, 0.8);
    corner(6u, 1.0, -0.5, 0.0, -0.6, 0.8);
    std::vector<VivariumGroundCellView> cells;
    VivariumGroundCellView floor;
    floor.object_id = 11u;
    floor.sw = 1u;
    floor.se = 2u;
    floor.ne = 3u;
    floor.nw = 4u;
    cells.push_back(floor);
    VivariumGroundCellView wall;
    wall.object_id = 12u;
    wall.sw = 1u;
    wall.se = 2u;
    wall.ne = 6u;
    wall.nw = 5u;
    cells.push_back(wall);

    PlantMeshArrays mesh;
    std::vector<PlantGroundSlot> slots;
    CHECK(build_ground(samples, cells, mesh, slots) == 2u);
    CHECK(mesh.positions.size() == 6u * 3u);
    REQUIRE(mesh.indices.size() == 2u * 6u);
    // both cells start at the same vertex, the shared corner: one node, two cells
    CHECK(mesh.indices[0] == 0);
    CHECK(mesh.indices[6] == 0);
    // the wall's upper corners are the ceiling samples, its normal stands as ase-render-data filed it
    CHECK(mesh.indices[8] == 5);
    CHECK(mesh.normals[5u * 3u + 1u] == doctest::Approx(-0.6f));
}

TEST_CASE("P0760: the arrays a build appends to keep what stood in them") {
    PlantMeshArrays mesh;
    std::vector<PlantGroundSlot> slots;
    REQUIRE(build_ground(area_samples(1u), area_cells(1u), mesh, slots) == 4u);
    // a second build appends behind the first: its vertices count on from the first build's nine
    CHECK(build_ground(area_samples(1u), area_cells(1u), mesh, slots) == 4u);
    CHECK(mesh.positions.size() == 18u * 3u);
    REQUIRE(slots.size() == 18u);
    CHECK(slots[9].vertex == 9);
    CHECK(mesh.indices[24] == 9);
}

TEST_CASE("T.28: the key of a block floors the place over the block edge on both sides of the origin") {
    const auto key_of = [](int32_t east, int32_t north) {
        return (static_cast<uint64_t>(static_cast<uint32_t>(east)) << GODOT_GROUND_BLOCK_KEY_SHIFT) |
               (static_cast<uint64_t>(static_cast<uint32_t>(north)) & GODOT_GROUND_BLOCK_KEY_LOW);
    };
    const double edge = GODOT_GROUND_BLOCK_M;
    CHECK(ground_block_key(0.0, 0.0) == key_of(0, 0));
    CHECK(ground_block_key(edge - 1.0e-9, 0.0) == key_of(0, 0));  // a place a hair west of the edge stays in its block
    CHECK(ground_block_key(edge, 0.0) == key_of(1, 0));            // the edge itself opens the next block
    CHECK(ground_block_key(-0.5, 0.0) == key_of(-1, 0));           // west of the origin counts down, never towards zero
    CHECK(ground_block_key(-edge, 0.0) == key_of(-1, 0));
    CHECK(ground_block_key(-edge - 1.0e-9, 0.0) == key_of(-2, 0));
    CHECK(ground_block_key(3.0 * edge + 0.5, -2.0 * edge - 0.5) == key_of(3, -3));
    CHECK(ground_block_key(0.0, edge) != ground_block_key(edge, 0.0));  // east and north never fold into one key
}

TEST_CASE("T.28: a moved sample reaches only the blocks of the cells it is a corner of, each once") {
    // a strip of two rows, east from one metre west of a block edge to three metres east of it, one metre apart
    const double edge = GODOT_GROUND_BLOCK_M;
    std::vector<VivariumTerrainView> samples;
    for (uint32_t row = 0u; row < 2u; ++row) {
        for (uint32_t column = 0u; column < 5u; ++column) {
            VivariumTerrainView sample;
            sample.object_id = row * 5u + column + 1u;
            sample.x = edge - 2.0 + static_cast<double>(column);
            sample.z = static_cast<double>(row);
            sample.ny = 1.0;
            samples.push_back(sample);
        }
    }
    std::vector<VivariumGroundCellView> cells;
    for (uint32_t column = 0u; column < 4u; ++column) {
        VivariumGroundCellView cell;
        cell.sw = column + 1u;
        cell.se = column + 2u;
        cell.ne = column + 7u;
        cell.nw = column + 6u;
        cell.object_id = cell.sw;
        cells.push_back(cell);
    }
    std::vector<uint64_t> blocks;
    const uint64_t west = ground_block_key(edge - 1.0, 0.0);
    const uint64_t east = ground_block_key(edge, 0.0);
    REQUIRE(west != east);

    SUBCASE("a corner inside one block reaches that block alone") {
        // sample 5 stands at edge + 2, the east end of the strip: south-east corner of the one cell at edge + 1
        CHECK(ground_blocks_of_cells(samples, cells, {5u}, blocks) == 1u);
        REQUIRE(blocks.size() == 1u);
        CHECK(blocks[0] == east);
    }
    SUBCASE("a corner on the block edge reaches both blocks its cells stand in, each once") {
        // sample 3 stands on the edge: south-east corner of the cell at edge - 1, south-west corner of the cell at edge
        CHECK(ground_blocks_of_cells(samples, cells, {3u, 8u}, blocks) == 2u);
        REQUIRE(blocks.size() == 2u);
        CHECK(blocks[0] == west);
        CHECK(blocks[1] == east);
    }
    SUBCASE("no move, or a move no cell names, reaches no block and clears what stood") {
        blocks.push_back(west);
        CHECK(ground_blocks_of_cells(samples, cells, {}, blocks) == 0u);
        CHECK(blocks.empty());
        CHECK(ground_blocks_of_cells(samples, cells, {99u}, blocks) == 0u);
        CHECK(blocks.empty());
    }
    SUBCASE("each block builds only its own cells, and the rim samples stand bit-equal in both surfaces") {
        PlantMeshArrays west_mesh;
        std::vector<PlantGroundSlot> west_slots;
        PlantMeshArrays east_mesh;
        std::vector<PlantGroundSlot> east_slots;
        // west: the cells at edge - 2 and edge - 1 over samples 1, 2, 3 and 6, 7, 8; east: the cells at edge and
        // edge + 1 over samples 3, 4, 5 and 8, 9, 10; samples 3 and 8 stand on the edge and belong to both
        CHECK(build_ground_block(samples, cells, west, west_mesh, west_slots) == 2u);
        CHECK(build_ground_block(samples, cells, east, east_mesh, east_slots) == 2u);
        REQUIRE(west_slots.size() == 6u);
        REQUIRE(east_slots.size() == 6u);
        CHECK(west_mesh.positions.size() == 6u * 3u);
        CHECK(west_mesh.indices.size() == 12u);
        CHECK(east_mesh.indices.size() == 12u);
        uint32_t shared = 0u;
        for (const PlantGroundSlot& in_west : west_slots) {
            for (const PlantGroundSlot& in_east : east_slots) {
                if (in_west.object_id != in_east.object_id) {
                    continue;
                }
                shared += 1u;
                const auto w = static_cast<std::size_t>(in_west.vertex) * 3u;
                const auto e = static_cast<std::size_t>(in_east.vertex) * 3u;
                CHECK(west_mesh.positions[w] == east_mesh.positions[e]);
                CHECK(west_mesh.positions[w + 1u] == east_mesh.positions[e + 1u]);
                CHECK(west_mesh.positions[w + 2u] == east_mesh.positions[e + 2u]);
                CHECK(west_mesh.normals[w + 1u] == east_mesh.normals[e + 1u]);
            }
        }
        CHECK(shared == 2u);
        // a block no cell stands in builds nothing
        PlantMeshArrays empty_mesh;
        std::vector<PlantGroundSlot> empty_slots;
        CHECK(build_ground_block(samples, cells, ground_block_key(-edge, 0.0), empty_mesh, empty_slots) == 0u);
        CHECK(empty_mesh.positions.empty());
        CHECK(empty_slots.empty());
    }
    SUBCASE("a cell whose south-west corner the port did not carry keys no block") {
        std::vector<VivariumGroundCellView> orphan = cells;
        orphan[0].sw = 99u;
        // sample 2 is the south-east corner of the cell whose south-west corner is missing, and the south-west of the next
        CHECK(ground_blocks_of_cells(samples, orphan, {2u}, blocks) == 1u);
        REQUIRE(blocks.size() == 1u);
        CHECK(blocks[0] == west);
    }
}

TEST_CASE("T.28: a change of shape builds anew only the blocks it reaches, and every other block stays bit-equal") {
    // the strip of the case above: two rows of five samples across a block edge, four cells, two in each block
    const double edge = GODOT_GROUND_BLOCK_M;
    std::vector<VivariumTerrainView> samples;
    for (uint32_t row = 0u; row < 2u; ++row) {
        for (uint32_t column = 0u; column < 5u; ++column) {
            VivariumTerrainView sample;
            sample.object_id = row * 5u + column + 1u;
            sample.x = edge - 2.0 + static_cast<double>(column);
            sample.z = static_cast<double>(row);
            sample.height = 0.25 * static_cast<double>(column);
            sample.ny = 1.0;
            samples.push_back(sample);
        }
    }
    std::vector<VivariumGroundCellView> cells;
    for (uint32_t column = 0u; column < 4u; ++column) {
        VivariumGroundCellView cell;
        cell.sw = column + 1u;
        cell.se = column + 2u;
        cell.ne = column + 7u;
        cell.nw = column + 6u;
        cell.object_id = cell.sw;
        cells.push_back(cell);
    }
    const uint64_t west = ground_block_key(edge - 1.0, 0.0);
    const uint64_t east = ground_block_key(edge, 0.0);
    REQUIRE(west != east);

    // the first build: every sample counts as moved, so every block a cell stands in is laid
    std::unordered_set<uint32_t> every;
    for (const VivariumTerrainView& sample : samples) {
        every.insert(sample.object_id);
    }
    PlantGroundBlocks held;
    PlantGroundBlockWrite write;
    CHECK(rebuild_ground_blocks(samples, cells, every, held, write) == 2u);
    CHECK(write.cells == 4u);
    CHECK(write.vertices == 12u);
    CHECK(write.dropped == 0u);
    CHECK(held.revision == 1u);
    REQUIRE(held.surfaces.count(west) == 1u);
    REQUIRE(held.surfaces.count(east) == 1u);
    const std::vector<float> west_places = held.surfaces[west].arrays.positions;
    const std::vector<int32_t> west_triangles = held.surfaces[west].arrays.indices;

    SUBCASE("the same cells move no sample, and a write without a move builds nothing and keeps the revision") {
        std::unordered_set<uint32_t> moved;
        CHECK(ground_cells_moved(cells, cells, moved) == 0u);
        CHECK(rebuild_ground_blocks(samples, cells, moved, held, write) == 0u);
        CHECK(write.blocks == 0u);
        CHECK(write.dropped == 0u);
        CHECK(held.revision == 1u);
    }
    SUBCASE("a cell gone, new or of another kind moves its four corners") {
        std::unordered_set<uint32_t> moved;
        std::vector<VivariumGroundCellView> fewer(cells.begin(), cells.end() - 1);
        CHECK(ground_cells_moved(cells, fewer, moved) == 4u);
        CHECK(moved == std::unordered_set<uint32_t>{4u, 5u, 9u, 10u});
        CHECK(ground_cells_moved(fewer, cells, moved) == 4u);
        CHECK(moved == std::unordered_set<uint32_t>{4u, 5u, 9u, 10u});
        std::vector<VivariumGroundCellView> walled = cells;
        walled[0].kind += 1u;
        CHECK(ground_cells_moved(cells, walled, moved) == 4u);
        CHECK(moved == std::unordered_set<uint32_t>{1u, 2u, 6u, 7u});
    }
    SUBCASE("a cell gone from the east block builds that block alone, and the west block keeps its surface") {
        std::vector<VivariumGroundCellView> fewer(cells.begin(), cells.end() - 1);
        std::unordered_set<uint32_t> moved;
        (void)ground_cells_moved(cells, fewer, moved);
        CHECK(rebuild_ground_blocks(samples, fewer, moved, held, write) == 1u);
        CHECK(write.blocks == 1u);
        CHECK(write.cells == 1u);
        CHECK(write.vertices == 4u);
        CHECK(write.dropped == 0u);
        CHECK(held.revision == 2u);
        REQUIRE(held.surfaces.count(east) == 1u);
        CHECK(held.surfaces[east].arrays.indices.size() == 6u);
        CHECK(held.surfaces[west].arrays.positions == west_places);
        CHECK(held.surfaces[west].arrays.indices == west_triangles);
        CHECK(held.cells.size() == 3u);
    }
    SUBCASE("a block whose cells are all gone leaves the mesh, found by the block its cells stood in") {
        std::vector<VivariumGroundCellView> west_only(cells.begin(), cells.begin() + 2);
        std::unordered_set<uint32_t> moved;
        (void)ground_cells_moved(cells, west_only, moved);
        // samples 3 and 8 stand on the edge, corners of the west cell at edge - 1 too: the west block is laid again
        CHECK(rebuild_ground_blocks(samples, west_only, moved, held, write) == 1u);
        CHECK(write.dropped == 1u);
        CHECK(held.surfaces.count(east) == 0u);
        CHECK(held.surfaces[west].slots.size() == 6u);
        CHECK(held.surfaces[west].arrays.positions == west_places);
        CHECK(held.block_of_cell.count(3u) == 0u);
        CHECK(held.revision == 2u);
    }
    SUBCASE("the write names the blocks it laid, and its line names blocks, cells, vertices and duration") {
        std::vector<VivariumGroundCellView> fewer(cells.begin(), cells.end() - 1);
        std::unordered_set<uint32_t> moved;
        (void)ground_cells_moved(cells, fewer, moved);
        (void)rebuild_ground_blocks(samples, fewer, moved, held, write);
        REQUIRE(write.laid.size() == 1u);
        CHECK(write.laid[0] == east);
        CHECK(ground_block_line(write, 125u) ==
              "ground blocks built=1 dropped=0 patched=0 cells=1 vertices=4 usec=125");
    }
    SUBCASE("every block gets its samples in the order of its slots and the cells it draws") {
        std::unordered_map<uint64_t, PlantGroundBlockInput> inputs;
        // the port lists the samples in another order than the blocks were built from: the slots still name them
        std::vector<VivariumTerrainView> turned(samples.rbegin(), samples.rend());
        CHECK(split_ground_blocks(turned, cells, held, inputs) == 2u);
        for (const uint64_t key : {west, east}) {
            const PlantGroundSurface& surface = held.surfaces[key];
            const PlantGroundBlockInput& input = inputs[key];
            REQUIRE(input.samples.size() == surface.slots.size());
            for (std::size_t i = 0u; i < input.samples.size(); ++i) {
                CHECK(input.samples[i].object_id == surface.slots[i].object_id);
            }
            REQUIRE(input.cells.size() == 2u);
        }
        CHECK(inputs[west].cells[0].object_id == 1u);
        CHECK(inputs[west].cells[1].object_id == 2u);
        CHECK(inputs[east].cells[0].object_id == 3u);
        CHECK(inputs[east].cells[1].object_id == 4u);
        // a sample the port no longer carries leaves its block's list short of the slots, and drops its cells
        std::vector<VivariumTerrainView> without(samples.begin(), samples.end() - 1);
        (void)split_ground_blocks(without, cells, held, inputs);
        CHECK(inputs[east].samples.size() + 1u == held.surfaces[east].slots.size());
        CHECK(inputs[east].cells.size() == 1u);
        CHECK(inputs[west].samples.size() == held.surfaces[west].slots.size());
    }
    SUBCASE("a block laid anew holds a fresh surface, and a block without a cell leaves the record as dropped") {
        held.surfaces[west].patchable = true;
        PlantGroundBlockWrite laid;
        CHECK(lay_ground_block(samples, cells, west, held, laid) == 2u);
        CHECK_FALSE(held.surfaces[west].patchable);
        CHECK(held.surfaces[west].arrays.positions == west_places);
        CHECK(laid.blocks == 1u);
        CHECK(laid.laid == std::vector<uint64_t>{west});
        std::vector<VivariumGroundCellView> west_only(cells.begin(), cells.begin() + 2);
        CHECK(lay_ground_block(samples, west_only, east, held, laid) == 0u);
        CHECK(laid.dropped == 1u);
        CHECK(held.surfaces.count(east) == 0u);
    }
}

}  // namespace ase::adp::godot
