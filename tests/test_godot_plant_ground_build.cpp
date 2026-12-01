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
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-12-01
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <cstddef>
#include <cstdint>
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

}  // namespace ase::adp::godot
