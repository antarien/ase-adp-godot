/**
 * ASE GODOT ADAPTER - THE GROUND OF THE SKIN UNDER THE WATER, FROM THE WINDOW STORE
 *
 * @file        godot_grnd_rst_lay.cpp
 * @brief       lay_raster_ground - per box and chunk the nodes of the finest tile as vertices, its closed cells as triangles
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 4 and T.7a point 3. See godot_grnd_rst_lay.hpp. The
 *              finest level that holds the tile of a chunk is the one the skin draws there (draw_ground_clip lays the
 *              rings of the coarser levels around it), so the water lies on the heights the eye sees. The node range
 *              of a box is clamped to the cells of the tile: the cell that holds the west edge to the cell that
 *              holds the east edge, likewise south to north, so a box of a point still takes its cell.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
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

#include <ase/adp/godot/ground/godot_grnd_rst_lay.hpp>

#include <ase/adp/godot/ground_lay/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>
#include <ase/math/math.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The chunk coordinate that holds the world place `at` along one axis, chunks of `chunk_m` metres. */
int32_t chunk_of(double at, double chunk_m) {
    return static_cast<int32_t>(ase::math::floor(static_cast<float>(at / chunk_m)));
}

/** The cell of a tile of `cells` cells per side that holds the place `offset` metres past the tile's edge. */
uint32_t cell_at(double offset, double spacing, uint32_t cells) {
    const float cell = ase::math::floor(static_cast<float>(offset / spacing));
    const auto last = static_cast<float>(cells - 1u);
    return static_cast<uint32_t>(cell < 0.0f ? 0.0f : (cell > last ? last : cell));
}

/** The unit share a signed byte of a node normal carries, as signed_byte of ground_clip.gdshader reads it. */
float normal_share(uint8_t stored) {
    return static_cast<float>(static_cast<int8_t>(stored)) / GODOT_GRND_LAY_NORMAL_UNIT;
}

}  // namespace

uint32_t lay_raster_ground(const GodotGrndRstResourceManager& store, const std::vector<GodotGrndRstBox>& boxes,
                           PlantMeshArrays& out) {
    const auto chunk_m = static_cast<double>(store.get_chunk_m());
    if (!(chunk_m > 0.0)) {
        return 0u;
    }
    uint32_t laid = 0u;
    for (const GodotGrndRstBox& box : boxes) {
        if (!(box.west <= box.east) || !(box.south <= box.north)) {
            continue;  // a box without a place (NaN) or turned inside out holds no ground
        }
        // a box that ends on a chunk edge takes nothing of the chunk beyond it: the box of a whole chunk is that chunk
        const int32_t first_x = chunk_of(box.west, chunk_m);
        const int32_t first_z = chunk_of(box.south, chunk_m);
        int32_t last_x = chunk_of(box.east, chunk_m);
        int32_t last_z = chunk_of(box.north, chunk_m);
        last_x -= last_x > first_x && box.east <= static_cast<double>(last_x) * chunk_m ? 1 : 0;
        last_z -= last_z > first_z && box.north <= static_cast<double>(last_z) * chunk_m ? 1 : 0;
        for (int32_t chunk_z = first_z; chunk_z <= last_z; ++chunk_z) {
            for (int32_t chunk_x = first_x; chunk_x <= last_x; ++chunk_x) {
                // the finest level that holds the chunk's tile: the one the skin draws there
                uint32_t level = 0u;
                while (level < ase::kernel::HostRasterLevelsMax && !store.has_tile(level, chunk_x, chunk_z)) {
                    ++level;
                }
                if (level >= ase::kernel::HostRasterLevelsMax) {
                    continue;
                }
                const uint32_t side = store.get_side(level);
                const uint32_t layer = store.get_layer(level, chunk_x, chunk_z);
                const float* heights = store.get_heights(level, layer);
                const uint8_t* normals = store.get_normals(level, layer);
                const uint8_t* holes = store.get_holes(level, layer);
                if (side < GODOT_GRND_RST_CELL_NODES_MIN || heights == nullptr || normals == nullptr || holes == nullptr) {
                    continue;
                }
                const uint32_t cells = side - 1u;
                const double spacing = chunk_m / static_cast<double>(cells);
                const double origin_x = static_cast<double>(chunk_x) * chunk_m;
                const double origin_z = static_cast<double>(chunk_z) * chunk_m;
                const uint32_t col_lo = cell_at(box.west - origin_x, spacing, cells);
                const uint32_t col_hi = cell_at(box.east - origin_x, spacing, cells);
                const uint32_t row_lo = cell_at(box.south - origin_z, spacing, cells);
                const uint32_t row_hi = cell_at(box.north - origin_z, spacing, cells);
                // the nodes from the south-west corner of the first cell to the north-east corner of the last
                const uint32_t across = col_hi - col_lo + 2u;
                const auto base = static_cast<int32_t>(out.positions.size() / GODOT_GRND_LAY_VERTEX_FLOATS);
                for (uint32_t row = row_lo; row <= row_hi + 1u; ++row) {
                    for (uint32_t col = col_lo; col <= col_hi + 1u; ++col) {
                        const std::size_t node = static_cast<std::size_t>(row) * side + col;
                        const auto x = static_cast<float>(origin_x + static_cast<double>(col) * spacing);
                        const auto z = static_cast<float>(origin_z + static_cast<double>(row) * spacing);
                        append3(out.positions, x, heights[node], z);
                        const float east = normal_share(normals[node * ase::kernel::HostRasterNormalBytes]);
                        const float north = normal_share(normals[node * ase::kernel::HostRasterNormalBytes + 1u]);
                        const float up_squared = 1.0f - east * east - north * north;
                        append3(out.normals, east, ase::math::sqrt(up_squared > 0.0f ? up_squared : 0.0f), north);
                        out.uvs.push_back(x);
                        out.uvs.push_back(z);
                    }
                }
                for (uint32_t row = row_lo; row <= row_hi; ++row) {
                    for (uint32_t col = col_lo; col <= col_hi; ++col) {
                        if (holes[static_cast<std::size_t>(row) * side + col] == GODOT_GRND_RST_HOLE_OPEN) {
                            continue;  // a mouth: the skin draws no cell here, the water lays none on it
                        }
                        const int32_t sw = base + static_cast<int32_t>((row - row_lo) * across + (col - col_lo));
                        const int32_t se = sw + 1;
                        const int32_t nw = sw + static_cast<int32_t>(across);
                        const int32_t ne = nw + 1;
                        out.indices.insert(out.indices.end(), {sw, se, ne, sw, ne, nw});
                        laid += 1u;
                    }
                }
            }
        }
    }
    return laid;
}

std::vector<GodotGrndRstBox> water_ground_boxes(const std::vector<VivariumStreamView>& streams,
                                                const std::vector<VivariumPitView>& pits,
                                                const std::vector<VivariumGlacierView>& glaciers) {
    std::vector<GodotGrndRstBox> boxes;
    for (const VivariumStreamView& stream : streams) {
        const double reach = stream.half_m * (1.0 + static_cast<double>(GODOT_WATER_SWING_SHARE));
        const GodotGrndRstBox bed{stream.x < stream.end_x ? stream.x : stream.end_x,
                                  stream.z < stream.end_z ? stream.z : stream.end_z,
                                  stream.x < stream.end_x ? stream.end_x : stream.x,
                                  stream.z < stream.end_z ? stream.end_z : stream.z};
        if (reach >= 0.0) {
            boxes.push_back(GodotGrndRstBox{bed.west - reach, bed.south - reach, bed.east + reach, bed.north + reach});
        }
    }
    for (const VivariumPitView& pit : pits) {
        if (pit.depth_m > 0.0 && pit.x == pit.x && pit.z == pit.z) {
            boxes.push_back(GodotGrndRstBox{pit.x, pit.z, pit.x, pit.z});
        }
    }
    for (const VivariumGlacierView& glacier : glaciers) {
        if (glacier.chunk_m > 0.0 && glacier.chunk_x == glacier.chunk_x && glacier.chunk_z == glacier.chunk_z) {
            const double west = glacier.chunk_x * glacier.chunk_m;
            const double south = glacier.chunk_z * glacier.chunk_m;
            boxes.push_back(GodotGrndRstBox{west, south, west + glacier.chunk_m, south + glacier.chunk_m});
        }
    }
    return boxes;
}

}  // namespace ase::adp::godot
