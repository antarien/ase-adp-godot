/**
 * ASE GODOT ADAPTER - WHERE A RAY OF THE CAMERA MEETS THE GROUND SKIN
 *
 * @file        godot_grnd_rst_pick.cpp
 * @brief       pick_raster - the walk of a ray over the heights of the window store, and the halving of its last step
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. The step starts at the knot spacing of the finest level
 *              that holds a tile, so near the eye no cell of the drawn ground is passed over, and grows with the
 *              distance by GODOT_GRND_PICK_STEP_SHARE, as a drawn cell shrinks on the screen with it. A place carries
 *              ground only where get_height answers; between two places with ground the ray crosses the skin when
 *              the first lies above it and the second below, and that step is halved until the crossing is known to
 *              a share of 2 to the power of -GODOT_GRND_PICK_REFINE of the step.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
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

#include <ase/adp/godot/ground/godot_grnd_rst_pick.hpp>

#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>
#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

bool pick_raster(const GodotGrndRstResourceManager& store, const GodotGrndRstRay& ray, GodotGrndRstHit& hit) {
    hit = GodotGrndRstHit{};
    const auto chunk_m = static_cast<double>(store.get_chunk_m());
    if (!(chunk_m > 0.0) || !(ray.reach_m > 0.0)) {
        return false;
    }
    const auto length = static_cast<double>(ase::math::sqrt(static_cast<float>(
        ray.toward_x * ray.toward_x + ray.toward_y * ray.toward_y + ray.toward_z * ray.toward_z)));
    if (!(length > 0.0)) {
        return false;
    }
    const double unit_x = ray.toward_x / length;
    const double unit_y = ray.toward_y / length;
    const double unit_z = ray.toward_z / length;

    // The knot spacing of the finest level that holds a tile: the first step, so near the eye no drawn cell is passed.
    double spacing = 0.0;
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax && !(spacing > 0.0); ++level) {
        const uint32_t side = store.get_side(level);
        if (side >= GODOT_GRND_RST_CELL_NODES_MIN) {
            spacing = chunk_m / static_cast<double>(side - 1u);
        }
    }
    if (!(spacing > 0.0)) {
        return false;
    }

    // The ground below a place of the ray, or false where no level holds it or its cell is open.
    const auto below = [&store, &ray, chunk_m, unit_x, unit_y, unit_z](double along, bool& under) {
        double ground = 0.0;
        if (!store.get_height(ray.origin_x + along * unit_x, ray.origin_z + along * unit_z, chunk_m, ground)) {
            return false;
        }
        under = ray.origin_y + along * unit_y < ground;
        return true;
    };

    bool held = false;   // the last place walked carried ground
    double above = 0.0;  // along of the last place walked, while it carried ground and lay above it
    for (double along = 0.0; along <= ray.reach_m;
         along += ase::math::max(spacing, along * GODOT_GRND_PICK_STEP_SHARE)) {
        bool under = false;
        if (!below(along, under)) {
            held = false;
            continue;
        }
        if (!under) {
            held = true;
            above = along;
            continue;
        }
        if (!held) {
            continue;  // below the ground from the start of a stretch: the ray left no surface behind it here
        }
        // The crossing lies between `above` and `along`: halve the step. A halving place without ground counts as
        // below, so the hit converges onto the rim of an open cell and never into it.
        double high = above;
        double low = along;
        for (uint32_t halving = 0u; halving < GODOT_GRND_PICK_REFINE; ++halving) {
            const double middle = 0.5 * (high + low);
            bool middle_under = true;
            if (below(middle, middle_under) && !middle_under) {
                high = middle;
            } else {
                low = middle;
            }
        }
        hit.along_m = high;
        hit.x = ray.origin_x + high * unit_x;
        hit.y = ray.origin_y + high * unit_y;
        hit.z = ray.origin_z + high * unit_z;
        double ground = 0.0;
        if (store.get_height(hit.x, hit.z, chunk_m, ground)) {
            hit.y = ground;
        }
        return true;
    }
    return false;
}

}  // namespace ase::adp::godot
