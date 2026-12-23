/**
 * ASE GODOT ADAPTER - BUILD OF THE GROUND AROUND THE PLANT
 *
 * @file        godot_plant_ground_build.cpp
 * @brief       build_ground, ground_block_key, ground_blocks_of_cells - the vertices and triangles of the ground and its blocks
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8: one vertex per sample of the terrain port in its order, its
 *              place and height from ase-terrain, its normal and texture coordinates from ase-render-data, and per
 *              ground cell the triangles (sw, se, ne) and (sw, ne, nw) over the vertices its corners name.
 *
 *              THE BLOCKS OF THE BUILD (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28 points 2 and 3, usecase:101266 mesh the
 *              ground cells): a cell belongs to the block of GODOT_GROUND_BLOCK_M its south-west corner stands in,
 *              and a set of moved samples reaches the blocks of every cell one of whose four corners moved; only
 *              those blocks are built anew, every other block keeps its vertices bit for bit (T.28 point 6). The
 *              floor of a place over the block edge is taken in double: ase::math::floor takes a float, and a world
 *              place cut to a float lands a sample close below a block edge in the next block, so the count is cut
 *              towards zero and stepped down once where the place lies west or south of it.
 *
 *              WHY A FILE OF ITS OWN: the full build runs at every chunk crossing, where patch_ground cannot keep
 *              the mesh (PLAN_ASE_VIVARIUM_PHASE_12_PERF, P0760: run 1130za, build_usec 27256 to 33355 of a
 *              scene_usec up to 102623). It is the one step of the ground measured on its own, and the one the
 *              frame-time levers cut; the marks, the coding of Godot's bytes and the patch of
 *              godot_plant_ground.cpp change on their own.
 *
 *              THE SLOT OF AN ID STANDS IN A FLAT TABLE: over the span of the object ids, where that span is at
 *              most GODOT_GROUND_SLOT_SPAN_FACTOR times the samples - one load per corner of a cell instead of a
 *              hash lookup -, and in an open table at most half full where the ids lie too far apart, its
 *              places taken once (P0765). The arrays take their size once.
 *
 *              NO GODOT TYPE: plain numbers in, plain arrays out, like godot_plant_ground.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-11-30
 * @modified    2026-12-09
 * @version     00.00.02.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/godot_plant_ground_block.hpp>
#include <ase/adp/godot/ground_block/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The count of whole blocks west or south of the place `metres`, the floor of metres over the block edge. */
int32_t block_count_of(double metres) {
    const double blocks = metres / GODOT_GROUND_BLOCK_M;
    auto count = static_cast<int32_t>(blocks);
    if (static_cast<double>(count) > blocks) {
        count -= 1;
    }
    return count;
}

/** One place of the open slot table: the object id and its vertex, vertex -1 while the place is empty. */
struct SlotPlace {
    uint32_t id = 0u;
    int32_t vertex = -1;
};

/**
 * The place of `id` in the open slot table `places` (a power of two in size, `mask` one less): its own place or the
 * first empty one along the probe, Fibonacci hashing (the golden ratio of 2^32) spreading neighbouring ids.
 */
std::size_t place_of(const std::vector<SlotPlace>& places, std::size_t mask, uint32_t id) {
    constexpr uint32_t kGoldenRatio32 = 2654435769u;  // floor(2^32 / phi), Knuth's multiplicative hash
    std::size_t at = static_cast<std::size_t>(id * kGoldenRatio32) & mask;
    while (places[at].vertex >= 0 && places[at].id != id) {
        at = (at + 1u) & mask;
    }
    return at;
}

}  // namespace

uint32_t build_ground(const std::vector<VivariumTerrainView>& samples,
                      const std::vector<VivariumGroundCellView>& cells, PlantMeshArrays& out,
                      std::vector<PlantGroundSlot>& slots) {
    out.positions.reserve(out.positions.size() + samples.size() * 3u);
    out.normals.reserve(out.normals.size() + samples.size() * 3u);
    out.uvs.reserve(out.uvs.size() + samples.size() * 2u);
    out.indices.reserve(out.indices.size() + cells.size() * 6u);
    slots.reserve(slots.size() + samples.size());
    // the span of the object ids decides where the slot of an id stands
    uint32_t low_id = UINT32_MAX;
    uint32_t high_id = 0u;
    for (const VivariumTerrainView& sample : samples) {
        low_id = sample.object_id < low_id ? sample.object_id : low_id;
        high_id = sample.object_id > high_id ? sample.object_id : high_id;
    }
    const uint64_t span = samples.empty() ? 0u : static_cast<uint64_t>(high_id) - low_id + 1u;
    const bool flat = span <= static_cast<uint64_t>(samples.size()) * GODOT_GROUND_SLOT_SPAN_FACTOR;
    // ids too wide apart for the flat table stand in an open table at most half full: one probe per corner as a
    // rule and no allocation per id (run 1130zj: 86217 samples and 84393 cells of the ring of 0.125 m took
    // build_usec 117420 through a node map that allocated per sample)
    std::vector<int32_t> table;
    std::vector<SlotPlace> places;
    std::size_t mask = 0u;
    if (flat) {
        table.assign(static_cast<std::size_t>(span), -1);
    } else {
        std::size_t size = 1u;
        while (size < samples.size() + samples.size()) {
            size += size;
        }
        places.assign(size, SlotPlace{});
        mask = size - 1u;
    }
    // one vertex per sample, in the order of the port; a sample named twice keeps the vertex of its first naming.
    // The place, normal and coordinates are narrowed to float on purpose: Godot's vertex and attribute streams hold
    // them as floats, and a world place in metres keeps in float far more than the millimetres a vertex shows.
    for (const VivariumTerrainView& sample : samples) {
        const auto vertex = static_cast<int32_t>(out.positions.size() / 3u);
        bool fresh = false;
        if (flat) {
            int32_t& at = table[sample.object_id - low_id];
            fresh = at < 0;
            at = fresh ? vertex : at;
        } else {
            SlotPlace& place = places[place_of(places, mask, sample.object_id)];
            fresh = place.vertex < 0;
            place = fresh ? SlotPlace{sample.object_id, vertex} : place;
        }
        if (!fresh) {
            slots.push_back(PlantGroundSlot{sample.object_id, -1});
            continue;
        }
        slots.push_back(PlantGroundSlot{sample.object_id, vertex});
        append3(out.positions, static_cast<float>(sample.x), static_cast<float>(sample.height),
                static_cast<float>(sample.z));
        append3(out.normals, static_cast<float>(sample.nx), static_cast<float>(sample.ny), static_cast<float>(sample.nz));
        out.uvs.push_back(static_cast<float>(sample.u));
        out.uvs.push_back(static_cast<float>(sample.v));
    }
    // per cell the two triangles in the order the cell names its corners (ase-render-data); a corner the terrain port
    // did not carry leaves the cell undrawn
    uint32_t drawn = 0u;
    for (const VivariumGroundCellView& cell : cells) {
        int32_t sw = -1;
        int32_t se = -1;
        int32_t ne = -1;
        int32_t nw = -1;
        if (flat) {
            sw = cell.sw >= low_id && cell.sw <= high_id ? table[cell.sw - low_id] : -1;
            se = cell.se >= low_id && cell.se <= high_id ? table[cell.se - low_id] : -1;
            ne = cell.ne >= low_id && cell.ne <= high_id ? table[cell.ne - low_id] : -1;
            nw = cell.nw >= low_id && cell.nw <= high_id ? table[cell.nw - low_id] : -1;
        } else {
            // an empty place keeps vertex -1: a corner the port did not carry
            sw = places[place_of(places, mask, cell.sw)].vertex;
            se = places[place_of(places, mask, cell.se)].vertex;
            ne = places[place_of(places, mask, cell.ne)].vertex;
            nw = places[place_of(places, mask, cell.nw)].vertex;
        }
        if (sw < 0 || se < 0 || ne < 0 || nw < 0) {
            continue;
        }
        out.indices.insert(out.indices.end(), {sw, se, ne, sw, ne, nw});
        drawn += 1u;
    }
    return drawn;
}

uint64_t ground_block_key(double x, double z) {
    const int32_t east = block_count_of(x);
    const int32_t north = block_count_of(z);
    return (static_cast<uint64_t>(static_cast<uint32_t>(east)) << GODOT_GROUND_BLOCK_KEY_SHIFT) |
           (static_cast<uint64_t>(static_cast<uint32_t>(north)) & GODOT_GROUND_BLOCK_KEY_LOW);
}

uint32_t ground_blocks_of_cells(const std::vector<VivariumTerrainView>& samples,
                                const std::vector<VivariumGroundCellView>& cells,
                                const std::unordered_set<uint32_t>& moved, std::vector<uint64_t>& blocks) {
    blocks.clear();
    if (moved.empty() || cells.empty()) {
        return 0u;
    }
    std::unordered_map<uint32_t, uint32_t> slot_of;
    slot_of.reserve(samples.size());
    for (uint32_t i = 0u; i < static_cast<uint32_t>(samples.size()); ++i) {
        slot_of.emplace(samples[i].object_id, i);
    }
    std::unordered_set<uint64_t> seen;
    for (const VivariumGroundCellView& cell : cells) {
        if (moved.count(cell.sw) == 0u && moved.count(cell.se) == 0u && moved.count(cell.ne) == 0u &&
            moved.count(cell.nw) == 0u) {
            continue;
        }
        const auto corner = slot_of.find(cell.sw);
        if (corner == slot_of.end()) {
            continue;
        }
        const VivariumTerrainView& south_west = samples[corner->second];
        const uint64_t key = ground_block_key(south_west.x, south_west.z);
        if (seen.insert(key).second) {
            blocks.push_back(key);
        }
    }
    return static_cast<uint32_t>(blocks.size());
}

uint32_t build_ground_block(const std::vector<VivariumTerrainView>& samples,
                            const std::vector<VivariumGroundCellView>& cells, uint64_t block, PlantMeshArrays& out,
                            std::vector<PlantGroundSlot>& slots) {
    std::unordered_map<uint32_t, uint32_t> sample_of;
    sample_of.reserve(samples.size());
    for (uint32_t i = 0u; i < static_cast<uint32_t>(samples.size()); ++i) {
        sample_of.emplace(samples[i].object_id, i);  // a sample named twice keeps its first naming, as build_ground
    }
    // the vertex of a sample in this block's own surface, laid when a cell of the block first names it
    std::unordered_map<uint32_t, int32_t> vertex_of;
    const auto vertex_for = [&](uint32_t sample_index) {
        const VivariumTerrainView& sample = samples[sample_index];
        const auto laid = vertex_of.find(sample.object_id);
        if (laid != vertex_of.end()) {
            return laid->second;
        }
        const auto vertex = static_cast<int32_t>(out.positions.size() / 3u);
        vertex_of.emplace(sample.object_id, vertex);
        slots.push_back(PlantGroundSlot{sample.object_id, vertex});
        append3(out.positions, static_cast<float>(sample.x), static_cast<float>(sample.height),
                static_cast<float>(sample.z));
        append3(out.normals, static_cast<float>(sample.nx), static_cast<float>(sample.ny), static_cast<float>(sample.nz));
        out.uvs.push_back(static_cast<float>(sample.u));
        out.uvs.push_back(static_cast<float>(sample.v));
        return vertex;
    };
    uint32_t drawn = 0u;
    for (const VivariumGroundCellView& cell : cells) {
        const auto sw = sample_of.find(cell.sw);
        const auto se = sample_of.find(cell.se);
        const auto ne = sample_of.find(cell.ne);
        const auto nw = sample_of.find(cell.nw);
        if (sw == sample_of.end() || se == sample_of.end() || ne == sample_of.end() || nw == sample_of.end()) {
            continue;  // a corner the terrain port did not carry leaves the cell undrawn
        }
        const VivariumTerrainView& corner = samples[sw->second];
        if (ground_block_key(corner.x, corner.z) != block) {
            continue;
        }
        const int32_t a = vertex_for(sw->second);
        const int32_t b = vertex_for(se->second);
        const int32_t c = vertex_for(ne->second);
        const int32_t d = vertex_for(nw->second);
        out.indices.insert(out.indices.end(), {a, b, c, a, c, d});
        drawn += 1u;
    }
    return drawn;
}

uint32_t ground_cells_moved(const std::vector<VivariumGroundCellView>& before,
                            const std::vector<VivariumGroundCellView>& after, std::unordered_set<uint32_t>& moved) {
    moved.clear();
    const auto corners_of = [&moved](const VivariumGroundCellView& cell) {
        moved.insert(cell.sw);
        moved.insert(cell.se);
        moved.insert(cell.ne);
        moved.insert(cell.nw);
    };
    std::unordered_map<uint32_t, const VivariumGroundCellView*> stood;
    stood.reserve(before.size());
    for (const VivariumGroundCellView& cell : before) {
        stood.emplace(cell.object_id, &cell);
    }
    std::unordered_set<uint32_t> kept;
    kept.reserve(after.size());
    for (const VivariumGroundCellView& cell : after) {
        kept.insert(cell.object_id);
        const auto was = stood.find(cell.object_id);
        if (was == stood.end()) {
            corners_of(cell);  // a cell new in `after`
            continue;
        }
        const VivariumGroundCellView& old = *was->second;
        if (old.sw != cell.sw || old.se != cell.se || old.ne != cell.ne || old.nw != cell.nw || old.kind != cell.kind) {
            corners_of(old);  // the same cell with another shape: the corners it left and the ones it took
            corners_of(cell);
        }
    }
    for (const VivariumGroundCellView& cell : before) {
        if (kept.count(cell.object_id) == 0u) {
            corners_of(cell);  // a cell gone from `after`
        }
    }
    return static_cast<uint32_t>(moved.size());
}

uint32_t rebuild_ground_blocks(const std::vector<VivariumTerrainView>& samples,
                               const std::vector<VivariumGroundCellView>& cells,
                               const std::unordered_set<uint32_t>& moved, PlantGroundBlocks& blocks,
                               PlantGroundBlockWrite& write) {
    write = PlantGroundBlockWrite{};
    // the blocks the moved samples reach now, and the blocks the cells of the last build with a moved corner stood in
    std::vector<uint64_t> reached;
    (void)ground_blocks_of_cells(samples, cells, moved, reached);
    std::unordered_set<uint64_t> seen(reached.begin(), reached.end());
    for (const VivariumGroundCellView& cell : blocks.cells) {
        if (moved.count(cell.sw) == 0u && moved.count(cell.se) == 0u && moved.count(cell.ne) == 0u &&
            moved.count(cell.nw) == 0u) {
            continue;
        }
        const auto stood = blocks.block_of_cell.find(cell.object_id);
        if (stood != blocks.block_of_cell.end() && seen.insert(stood->second).second) {
            reached.push_back(stood->second);
        }
    }
    for (const uint64_t key : reached) {
        (void)lay_ground_block(samples, cells, key, blocks, write);
    }
    // the block of every cell as this build lays it, the key a later removal of the cell finds its block by
    std::unordered_map<uint32_t, uint32_t> slot_of;
    slot_of.reserve(samples.size());
    for (uint32_t i = 0u; i < static_cast<uint32_t>(samples.size()); ++i) {
        slot_of.emplace(samples[i].object_id, i);
    }
    blocks.block_of_cell.clear();
    for (const VivariumGroundCellView& cell : cells) {
        const auto corner = slot_of.find(cell.sw);
        if (corner != slot_of.end()) {
            const VivariumTerrainView& south_west = samples[corner->second];
            blocks.block_of_cell[cell.object_id] = ground_block_key(south_west.x, south_west.z);
        }
    }
    blocks.cells = cells;
    if (write.blocks + write.dropped > 0u) {
        blocks.revision += 1u;  // a block built anew or dropped moves the places a reader derived from it (P0692)
    }
    return write.blocks;
}

uint32_t lay_ground_block(const std::vector<VivariumTerrainView>& samples,
                          const std::vector<VivariumGroundCellView>& cells, uint64_t block,
                          PlantGroundBlocks& blocks, PlantGroundBlockWrite& write) {
    PlantGroundSurface& surface = blocks.surfaces[block];
    surface = PlantGroundSurface();  // a block laid anew holds nothing of its last surface, Godot's bytes included
    const uint32_t drawn = build_ground_block(samples, cells, block, surface.arrays, surface.slots);
    if (drawn == 0u) {
        blocks.surfaces.erase(block);  // the block draws no cell any more: it leaves the mesh
        write.dropped += 1u;
        return 0u;
    }
    write.blocks += 1u;
    write.laid.push_back(block);
    write.cells += drawn;
    write.vertices += static_cast<uint32_t>(surface.arrays.positions.size() / 3u);
    return drawn;
}

uint32_t split_ground_blocks(const std::vector<VivariumTerrainView>& samples,
                             const std::vector<VivariumGroundCellView>& cells, const PlantGroundBlocks& blocks,
                             std::unordered_map<uint64_t, PlantGroundBlockInput>& inputs) {
    inputs.clear();
    std::unordered_map<uint32_t, uint32_t> sample_of;
    sample_of.reserve(samples.size());
    for (uint32_t i = 0u; i < static_cast<uint32_t>(samples.size()); ++i) {
        sample_of.emplace(samples[i].object_id, i);  // a sample named twice keeps its first naming, as build_ground_block
    }
    for (const auto& held : blocks.surfaces) {
        PlantGroundBlockInput& input = inputs[held.first];
        input.samples.reserve(held.second.slots.size());
        for (const PlantGroundSlot& slot : held.second.slots) {
            const auto sample = sample_of.find(slot.object_id);
            if (sample != sample_of.end()) {
                input.samples.push_back(samples[sample->second]);
            }
        }
    }
    // every cell under the block of its south-west corner, as build_ground_block draws it
    for (const VivariumGroundCellView& cell : cells) {
        const auto sw = sample_of.find(cell.sw);
        if (sw == sample_of.end() || sample_of.count(cell.se) == 0u || sample_of.count(cell.ne) == 0u ||
            sample_of.count(cell.nw) == 0u) {
            continue;
        }
        const VivariumTerrainView& corner = samples[sw->second];
        const auto input = inputs.find(ground_block_key(corner.x, corner.z));
        if (input != inputs.end()) {
            input->second.cells.push_back(cell);
        }
    }
    return static_cast<uint32_t>(inputs.size());
}

std::string ground_block_line(const PlantGroundBlockWrite& write, uint64_t usec) {
    return "ground blocks built=" + std::to_string(write.blocks) + " dropped=" + std::to_string(write.dropped) +
           " patched=" + std::to_string(write.patched) + " cells=" + std::to_string(write.cells) +
           " vertices=" + std::to_string(write.vertices) + " usec=" + std::to_string(usec);
}

}  // namespace ase::adp::godot
