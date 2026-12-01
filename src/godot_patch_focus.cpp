/**
 * ASE GODOT ADAPTER - THE SELECTED PATCH
 *
 * @file        godot_patch_focus.cpp
 * @brief       Which patch the care view looks at, and where the camera stands against its stem base
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 2 and V2, see godot_patch_focus.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:100386 - select a patch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-12
 * @modified    2026-12-01
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

namespace ase::adp::godot {

uint32_t patch_focus_place(uint32_t selected_place, uint32_t first_place) {
    return selected_place != GODOT_NO_PLACE ? selected_place : first_place;
}

uint32_t patch_focus_after_fill(uint32_t aimed, bool stood_moved) {
    return stood_moved ? GODOT_NO_PLACE : aimed;
}

PatchFocusAim patch_focus_aim(const PlantSceneCamera& camera, const PlantOrigin& origin) {
    // the direction the camera looks in, on the ground (x east, z north): heading 0 is +z, heading 90 is +x;
    // the camera stands distance_m behind the stem base against it
    const float heading = camera.heading_deg * ase::math::DEG_TO_RAD;
    const float ahead_x = ase::math::sin(heading);
    const float ahead_z = ase::math::cos(heading);
    PatchFocusAim aim;
    aim.eye_x = origin.x - camera.distance_m * ahead_x;
    aim.eye_y = origin.y + camera.height_m;
    aim.eye_z = origin.z - camera.distance_m * ahead_z;
    aim.target_x = origin.x;
    aim.target_y = origin.y + camera.look_m;
    aim.target_z = origin.z;
    return aim;
}

float patch_focus_zoom(float zoom, int32_t steps) {
    float next = zoom;
    for (int32_t s = 0; s < steps; ++s) {
        next *= GODOT_ZOOM_STEP;
    }
    for (int32_t s = 0; s > steps; --s) {
        next /= GODOT_ZOOM_STEP;
    }
    return next < GODOT_ZOOM_MIN ? GODOT_ZOOM_MIN : (next > GODOT_ZOOM_MAX ? GODOT_ZOOM_MAX : next);
}

PlantSceneCamera patch_focus_zoomed(const PlantSceneCamera& camera, float zoom) {
    PlantSceneCamera zoomed = camera;
    zoomed.distance_m = camera.distance_m * zoom;
    zoomed.height_m = camera.height_m * zoom;
    zoomed.look_m = camera.look_m * zoom;
    return zoomed;
}

float patch_focus_angle(float fov_deg, float wanted) {
    const float half = fov_deg * ase::math::PI / 360.0f;
    const float base = ase::math::tan(half);
    if (!(base > 0.0f) || !(wanted > 0.0f)) {
        return GODOT_VIEW_ANGLE_START;
    }
    const float narrowest = ase::math::tan(GODOT_VIEW_FOV_MIN_DEG * ase::math::PI / 360.0f) / base;
    const float widest = ase::math::tan(GODOT_VIEW_FOV_MAX_DEG * ase::math::PI / 360.0f) / base;
    return ase::math::clamp(wanted, narrowest, widest);
}

PlantSceneCamera patch_focus_widened(const PlantSceneCamera& camera, float angle) {
    PlantSceneCamera widened = camera;
    const float half = camera.fov_deg * ase::math::PI / 360.0f;
    widened.fov_deg = ase::math::atan2(ase::math::tan(half) * angle, 1.0f) * 360.0f / ase::math::PI;
    return widened;
}

}  // namespace ase::adp::godot
