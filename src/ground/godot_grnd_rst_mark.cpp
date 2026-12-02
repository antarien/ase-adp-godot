/**
 * ASE GODOT ADAPTER - THE MARKS OF THE GROUND STATE ON THE GROUND SKIN
 *
 * @file        godot_grnd_rst_mark.cpp
 * @brief       mark_raster - the levelled discs and the brook beds the skin shader paints, judged on the window store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5, see godot_grnd_rst_mark.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-02
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>

#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

uint32_t mark_raster(const GodotGrndRstResourceManager& store, const std::vector<PlantGroundDisc>& discs,
                     const std::vector<PlantGroundBed>& beds, GodotGrndRstMarks& out) {
    out.discs.clear();
    out.beds.clear();
    out.halves.clear();
    out.beyond = 0u;
    const auto chunk_m = static_cast<double>(store.get_chunk_m());
    uint32_t levelled = 0u;
    for (const PlantGroundDisc& disc : discs) {
        // levelled: the ground the skin draws at the centre stands at the disc's height; no ground there marks nothing
        double ground = 0.0;
        if (!store.get_height(static_cast<double>(disc.x), static_cast<double>(disc.z), chunk_m, ground) ||
            ase::math::abs(static_cast<float>(ground) - disc.height) > GODOT_GROUND_LEVEL_TOLERANCE_M) {
            continue;
        }
        if (levelled >= GODOT_GRND_MARK_DISCS_MAX) {
            out.beyond += 1u;
            continue;
        }
        out.discs.insert(out.discs.end(), {disc.x, disc.z, disc.radius});
        levelled += 1u;
    }
    for (const PlantGroundBed& bed : beds) {
        if (out.halves.size() >= GODOT_GRND_MARK_BEDS_MAX) {
            out.beyond += 1u;
            continue;
        }
        out.beds.insert(out.beds.end(), {bed.x, bed.z, bed.end_x, bed.end_z});
        out.halves.push_back(bed.half_m);
    }
    return levelled;
}

bool same_marks(const GodotGrndRstMarks& one, const GodotGrndRstMarks& other) {
    return one.discs == other.discs && one.beds == other.beds && one.halves == other.halves;
}

bool ground_flat_grey(const GodotGrndRstResourceManager& flats, double x, double z) {
    double held = 0.0;
    if (!flats.get_cell(x, z, static_cast<double>(flats.get_chunk_m()), held)) {
        return false;
    }
    return ase::math::round(static_cast<float>(held)) >= GODOT_GROUND_FLAT_CLASS_MAX;
}

bool ground_flat_corner(double x, double z, double tile_m, double& corner_x, double& corner_z) {
    if (!(tile_m > 0.0)) {
        return false;
    }
    corner_x = static_cast<double>(ase::math::round(static_cast<float>(x / tile_m))) * tile_m;
    corner_z = static_cast<double>(ase::math::round(static_cast<float>(z / tile_m))) * tile_m;
    return true;
}

}  // namespace ase::adp::godot
