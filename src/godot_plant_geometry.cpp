/**
 * ASE GODOT ADAPTER - PLANT GEOMETRY IMPLEMENTATION
 *
 * @file        godot_plant_geometry.cpp
 * @brief       The arrays of a mesh surface and where each plant stands, as plain numbers
 * @description See godot_plant_geometry.hpp. Every record arrives as its port reported it; the functions here
 *              change none of its numbers.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-09
 * @modified    2026-12-02
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_geometry.hpp>
#include <ase/adp/godot/godot_plant_origin_move.hpp>
#include <ase/adp/godot/types.hpp>

#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

void append3(std::vector<float>& out, float a, float b, float c) {
    out.push_back(a);
    out.push_back(b);
    out.push_back(c);
}

std::unordered_map<uint32_t, PlantOrigin> plant_origins(const std::vector<VivariumPatchView>& patches) {
    // the stem base as the patch record carried it; a value it did not carry is NaN (read_snapshot). The
    // height is the level of the patch plus the stem foot ase-physics holds (base_y from the stem port,
    // usecase:100708, N0487): a dug hole lowers it, a heap raises it, a patch without a record stands at 0.
    std::unordered_map<uint32_t, PlantOrigin> origins;
    for (const VivariumPatchView& patch : patches) {
        if (!std::isfinite(patch.x) || !std::isfinite(patch.y) || !std::isfinite(patch.z)) {
            continue;
        }
        origins[patch.object_id] = PlantOrigin{static_cast<float>(patch.x), static_cast<float>(patch.y + patch.base_y),
                                               static_cast<float>(patch.z)};
    }
    return origins;
}

PlantOriginMove origin_moves(const std::unordered_map<uint32_t, PlantOrigin>& now,
                             const std::unordered_map<uint32_t, PlantOrigin>& before) {
    // exact equality, as same_origins of the scene judges a placement: a stem base that stands where it stood
    // is no move, one that is new or stands elsewhere is
    PlantOriginMove move;
    for (const auto& [body, origin] : now) {
        const auto was = before.find(body);
        const bool known = was != before.end();
        if (known && was->second.x == origin.x && was->second.y == origin.y && was->second.z == origin.z) {
            continue;
        }
        move.moved += 1u;
        move.body = body;
        move.y = origin.y;
        move.was_y = known ? was->second.y : std::nanf("");
    }
    return move;
}

std::unordered_map<uint32_t, PlantStand> plant_stands(const std::vector<VivariumPatchView>& patches) {
    // soil water and condition as the patch record carried them; a soil value it did not carry is NaN, a
    // condition equal to none of the codes of flora.cond.v1 leaves cond_known false (read_snapshot), and both stay unknown
    std::unordered_map<uint32_t, PlantStand> stands;
    for (const VivariumPatchView& patch : patches) {
        PlantStand stand;
        stand.soil_known = std::isfinite(patch.soil_rel);
        stand.soil_rel = stand.soil_known ? static_cast<float>(patch.soil_rel) : 0.0f;
        stand.condition_known = patch.cond_known;
        stand.wilted = patch.cond_known && patch.wilted ? 1.0f : 0.0f;
        stand.dead = patch.cond_known && patch.dead ? 1.0f : 0.0f;
        // the autumn colour of the individual (usecase:101646 colour the leaves in autumn): NaN until its record is
        // read, then the share the autumn port carried
        stand.autumn_known = std::isfinite(patch.autumn);
        stand.autumn = stand.autumn_known ? static_cast<float>(patch.autumn) : 0.0f;
        stands[patch.object_id] = stand;
    }
    return stands;
}

}  // namespace ase::adp::godot
