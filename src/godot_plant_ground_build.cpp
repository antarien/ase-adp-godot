/**
 * ASE GODOT ADAPTER - BUILD OF THE GROUND AROUND THE PLANT
 *
 * @file        godot_plant_ground_build.cpp
 * @brief       build_ground - the vertices of every terrain sample and the two triangles of every ground cell
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8: one vertex per sample of the terrain port in its order, its
 *              place and height from ase-terrain, its normal and texture coordinates from ase-render-data, and per
 *              ground cell the triangles (sw, se, ne) and (sw, ne, nw) over the vertices its corners name.
 *
 *              WHY A FILE OF ITS OWN: the full build runs at every chunk crossing, where patch_ground cannot keep
 *              the mesh (PLAN_ASE_VIVARIUM_PHASE_12_PERF, P0760: run 1130za, build_usec 27256 to 33355 of a
 *              scene_usec up to 102623). It is the one step of the ground measured on its own, and the one the
 *              frame-time levers cut; the marks, the coding of Godot's bytes and the patch of
 *              godot_plant_ground.cpp change on their own.
 *
 *              THE SLOT OF AN ID STANDS IN A FLAT TABLE: over the span of the object ids, where that span is at
 *              most GODOT_GROUND_SLOT_SPAN_FACTOR times the samples - one load per corner of a cell instead of a
 *              hash lookup -, and in a map where the ids lie too far apart. The arrays take their size once.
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
 * @modified    2026-11-30
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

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
    std::vector<int32_t> table;
    std::unordered_map<uint32_t, int32_t> slot;
    if (flat) {
        table.assign(static_cast<std::size_t>(span), -1);
    } else {
        slot.reserve(samples.size());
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
            fresh = slot.emplace(sample.object_id, vertex).second;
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
            const auto at_sw = slot.find(cell.sw);
            const auto at_se = slot.find(cell.se);
            const auto at_ne = slot.find(cell.ne);
            const auto at_nw = slot.find(cell.nw);
            sw = at_sw == slot.end() ? -1 : at_sw->second;
            se = at_se == slot.end() ? -1 : at_se->second;
            ne = at_ne == slot.end() ? -1 : at_ne->second;
            nw = at_nw == slot.end() ? -1 : at_nw->second;
        }
        if (sw < 0 || se < 0 || ne < 0 || nw < 0) {
            continue;
        }
        out.indices.insert(out.indices.end(), {sw, se, ne, sw, ne, nw});
        drawn += 1u;
    }
    return drawn;
}

}  // namespace ase::adp::godot
