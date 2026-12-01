/**
 * ASE ADAPTER TESTS - THE SELECTED PATCH WITHOUT GODOT
 *
 * @file        test_godot_patch_focus.cpp
 * @design      DSGN_066
 * @brief       Pins which place the camera looks at, from where, and how far the zoom brings it
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 2 and V2, the part of the care flow of the Plant
 *              Keeper that carries no Godot type: the place the camera looks at (the tapped one, without a
 *              tap the first of the start configuration), the near view onto its stem base, and the zoom the
 *              mouse wheel or a pinch moves between the seedling and the whole ground (godot_patch_focus.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100386 - select a patch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-26
 * @modified    2026-12-01
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kFirstPlace = 0u;     // the first place of the start configuration
constexpr uint32_t kSelectedPlace = 2u;  // a place the keeper tapped

}  // namespace

TEST_CASE("select a patch: the view looks at the tapped place, without a tap at the first, from the near view of the configuration") {
    CHECK(patch_focus_place(kSelectedPlace, kFirstPlace) == kSelectedPlace);
    CHECK(patch_focus_place(GODOT_NO_PLACE, kFirstPlace) == kFirstPlace);

    PlantSceneCamera camera;
    camera.distance_m = 6.0f;
    camera.height_m = 1.6f;
    camera.look_m = 2.5f;
    PlantOrigin origin;
    origin.x = 16.0f;
    origin.y = 0.4f;
    origin.z = 16.0f;
    const PatchFocusAim aim = patch_focus_aim(camera, origin);
    // the camera stands south of the stem base (z smaller), above it, and looks at a point above the stem base
    CHECK(aim.eye_x == doctest::Approx(16.0f));
    CHECK(aim.eye_y == doctest::Approx(2.0f));
    CHECK(aim.eye_z == doctest::Approx(10.0f));
    CHECK(aim.target_x == doctest::Approx(16.0f));
    CHECK(aim.target_y == doctest::Approx(2.9f));
    CHECK(aim.target_z == doctest::Approx(16.0f));

    // the heading turns the eye around the stem base at the same distance and height; a quarter turn shows it
    // exactly (west of the stem base, x smaller), the configuration itself allows only a small pan
    camera.heading_deg = 90.0f;
    const PatchFocusAim east = patch_focus_aim(camera, origin);
    CHECK(east.eye_x == doctest::Approx(10.0f));
    CHECK(east.eye_y == doctest::Approx(2.0f));
    CHECK(east.eye_z == doctest::Approx(16.0f).epsilon(0.001));
    CHECK(east.target_x == doctest::Approx(16.0f));
    CHECK(east.target_z == doctest::Approx(16.0f));
}

TEST_CASE("select a patch: the zoom brings the camera to the seedling and back to the whole ground, held at its bounds") {
    // one step towards the birch scales by GODOT_ZOOM_STEP, one step away undoes it
    const float closer = patch_focus_zoom(GODOT_ZOOM_START, 1);
    CHECK(closer == doctest::Approx(GODOT_ZOOM_START * GODOT_ZOOM_STEP));
    CHECK(patch_focus_zoom(closer, -1) == doctest::Approx(GODOT_ZOOM_START));
    // held at both bounds, however far the wheel turns
    CHECK(patch_focus_zoom(GODOT_ZOOM_START, 100) == doctest::Approx(GODOT_ZOOM_MIN));
    CHECK(patch_focus_zoom(GODOT_ZOOM_START, -100) == doctest::Approx(GODOT_ZOOM_MAX));
    CHECK(patch_focus_zoom(GODOT_ZOOM_START, 0) == doctest::Approx(GODOT_ZOOM_START));
    // the zoomed camera keeps its angle and field of view: distance, height and look point scale together
    PlantSceneCamera camera;
    camera.distance_m = 10.0f;
    camera.height_m = 7.0f;
    camera.look_m = 0.5f;
    camera.fov_deg = 55.0f;
    camera.heading_deg = 70.0f;
    const PlantSceneCamera near_view = patch_focus_zoomed(camera, GODOT_ZOOM_MIN);
    CHECK(near_view.heading_deg == doctest::Approx(70.0f));
    CHECK(near_view.distance_m == doctest::Approx(10.0f * GODOT_ZOOM_MIN));
    CHECK(near_view.height_m == doctest::Approx(7.0f * GODOT_ZOOM_MIN));
    CHECK(near_view.look_m == doctest::Approx(0.5f * GODOT_ZOOM_MIN));
    CHECK(near_view.fov_deg == doctest::Approx(55.0f));
    CHECK(near_view.height_m / near_view.distance_m == doctest::Approx(camera.height_m / camera.distance_m));
}

TEST_CASE("select a patch: the zoom rail of the fixed view sets the field of view, held at its bounds (EXT_2 row 17)") {
    PlantSceneCamera camera;
    camera.distance_m = 5.0f;
    camera.height_m = 1.6f;
    camera.fov_deg = 55.0f;
    // the rail at the camera's own metres keeps the configured field
    CHECK(patch_focus_angle(camera.fov_deg, 1.0f) == doctest::Approx(1.0f));
    CHECK(patch_focus_widened(camera, 1.0f).fov_deg == doctest::Approx(55.0f));
    // twice the metres: the tangent of half the field doubles, place and aim stay
    const PlantSceneCamera wide = patch_focus_widened(camera, patch_focus_angle(camera.fov_deg, 2.0f));
    CHECK(ase::math::tan(wide.fov_deg * ase::math::PI / 360.0f) ==
          doctest::Approx(2.0f * ase::math::tan(55.0f * ase::math::PI / 360.0f)));
    CHECK(wide.distance_m == doctest::Approx(5.0f));
    CHECK(wide.height_m == doctest::Approx(1.6f));
    // far beyond either end the field stops at its bounds
    CHECK(patch_focus_widened(camera, patch_focus_angle(camera.fov_deg, 100.0f)).fov_deg ==
          doctest::Approx(GODOT_VIEW_FOV_MAX_DEG));
    CHECK(patch_focus_widened(camera, patch_focus_angle(camera.fov_deg, 0.001f)).fov_deg ==
          doctest::Approx(GODOT_VIEW_FOV_MIN_DEG));
    // no field configured asks for no widening
    CHECK(patch_focus_angle(0.0f, 2.0f) == doctest::Approx(GODOT_VIEW_ANGLE_START));
}

TEST_CASE("B1379: a refill of the plant scene keeps the aim while the stem bases stand, and aims again once one moved") {
    constexpr uint32_t kBirchPlace = 7u;   // a place of the start configuration, a number of the test
    constexpr uint32_t kStillRefills = 5u; // refills of the organ views whose stem bases stood still
    // Entry: nothing aimed yet - the refill keeps nothing to aim at, the next frame aims.
    CHECK(patch_focus_after_fill(GODOT_NO_PLACE, false) == GODOT_NO_PLACE);
    // Repeat: refills whose stem bases stood still keep the aim, so the camera is not aimed at the same eye again.
    uint32_t aimed = kBirchPlace;
    for (uint32_t refill = 0u; refill < kStillRefills; ++refill) {
        aimed = patch_focus_after_fill(aimed, false);
    }
    CHECK(aimed == kBirchPlace);
    // Change: a moved stem base drops the aim, and the next frame aims anew at the new height.
    CHECK(patch_focus_after_fill(aimed, true) == GODOT_NO_PLACE);
}

}  // namespace ase::adp::godot
