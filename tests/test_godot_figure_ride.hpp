#pragma once

/**
 * ASE ADAPTER TESTS - THE FOLLOW CAMERA RIDES THE DRAWN FIGURE WITHOUT GODOT
 *
 * @file        test_godot_figure_ride.hpp
 * @brief       The eye of the follow camera keeps its distance to the drawn figure in every frame of a walk, and
 *              never leaps at a correction
 * @description B0943, CAUSA_ASE_CAMERA chain step 8, PLAN_ASE_TICK T.5: the follow camera files its eye from the
 *              newest fixed state of the body, and figure_step_ride (godot_figure_ride.hpp) moves it by the offset
 *              of the drawn place, the interpolation between the two fixed states around the draw time. Held here:
 *              through a walk with a correction on all three axes the eye stands at its distance behind the drawn
 *              figure in every frame and no frame moves it by the larger half of the correction. The eye distance,
 *              the pace and the correction are numbers of the test, on purpose: a running figure with the eye four
 *              metres behind it and a correction of a metre, never a value of the adapter. ONE TARGET, ONE SOURCE
 *              (tests/CMakeLists.txt): test_godot_figure_step.cpp, the unit of ase-adp-godot-step-test, includes
 *              this header beside the cases of the drawn figure it rides.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-07
 * @modified    2026-12-07
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_figure_ride.hpp>
#include <ase/adp/godot/godot_figure_step.hpp>

namespace {

constexpr double kRideStep = 1.0 / 30.0;    // one fixed step of Dynamics
constexpr double kRideFrame = 1.0 / 120.0;  // a frame of 120 Hz
constexpr double kRidePace = 6.0;           // m/s - the pace of a running figure
constexpr double kEyeBehind = -4.0;         // m - the eye behind the figure along x, as the follow camera holds it
constexpr double kRideCorrection = 1.0;     // m - a correction of the port that sets the body anew
constexpr int kRideFrames = 120;            // frames of the walk: a second at 120 Hz
constexpr int kRideFramesPerStep = 4;       // frames of 120 Hz per fixed step of 30 Hz: the port is renewed in every fourth

}  // namespace

TEST_CASE("usecase:101588: the camera keeps its distance to the drawn figure in every frame of a walk") {
    // RED-WHEN: figure_step_ride leaves the offset of the drawn place out (the eye then stands at the newest state):
    // at a correction the eye leaps the whole jump in one frame while the figure is drawn over the step, so the
    // distance check and the leap check fall in that frame. The port corrects the body on all three axes, so the
    // eye of each axis falls the same way when its offset is left out.
    ase::adp::godot::FigureStepRing ring;
    ase::adp::godot::FigureDrawClock clock;
    ase::adp::godot::figure_draw_clock_start(clock, 0.0);
    double place = 0.0;
    double place_y = 0.0;
    double place_z = 0.0;
    ase::adp::godot::figure_ring_push(ring, 0.0, place, place_y, place_z);
    ase::adp::godot::FigureStepWay way;
    double last_eye = kEyeBehind;
    double last_eye_y = 0.0;
    double last_eye_z = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int frames = 0;
    for (int frame = 1; frame <= kRideFrames; ++frame) {
        if (frame % kRideFramesPerStep == 0) {
            place += kRidePace * kRideStep;
            if (frame == kRideFrames / 2) {
                place += kRideCorrection;  // the port corrects the body midway, on every axis
                place_y += kRideCorrection;
                place_z += kRideCorrection;
            }
            const double step_s = static_cast<double>(frame / kRideFramesPerStep) * kRideStep;
            ase::adp::godot::figure_ring_push(ring, step_s, place, place_y, place_z);
        }
        ase::adp::godot::figure_draw_clock_advance(clock, kRideFrame);
        (void)ase::adp::godot::figure_step_take(way, ring, ase::adp::godot::figure_draw_time(clock));
        ase::adp::godot::figure_step_drawn(way, x, y, z);
        // the eye is filed from the newest state, as the follow camera files it, and rides the drawn offset
        double drawn_eye = way.to_x + kEyeBehind;
        double eye_y = way.to_y;
        double eye_z = way.to_z;
        ase::adp::godot::figure_step_ride(way, drawn_eye, eye_y, eye_z);
        CHECK(drawn_eye - x == doctest::Approx(kEyeBehind));
        CHECK(eye_y == doctest::Approx(y));
        CHECK(eye_z == doctest::Approx(z));
        // the eye never leaps: no frame moves it by the larger half of the correction, on any axis
        CHECK(drawn_eye - last_eye < 0.5 * kRideCorrection);
        CHECK(eye_y - last_eye_y < 0.5 * kRideCorrection);
        CHECK(eye_z - last_eye_z < 0.5 * kRideCorrection);
        last_eye = drawn_eye;
        last_eye_y = eye_y;
        last_eye_z = eye_z;
        ++frames;
    }
    CHECK(frames == kRideFrames);
}
