/**
 * ASE ADAPTER TESTS - THE DRAWN FIGURE AND ITS DECAYING MESH OFFSET WITHOUT GODOT
 *
 * @file        test_godot_figure_step.cpp
 * @design      DSGN_030
 * @brief       A figure walks at the pace of its body, a correction is taken up by the mesh offset, and it turns
 *              in the same time at every frame rate
 * @description B0943, CAUSA_ASE_CAMERA chain step 8: the body stands at the place its port gives now, the drawn
 *              mesh carries an offset from it that decays free of the frame rate (godot_figure_step.hpp). Held
 *              here: a new figure stands at its place at once, a correction sets the body at once while the mesh
 *              stays where it was drawn and follows over several frames, the decay of two half frames equals the
 *              decay of one whole frame, the drawn figure walks at the pace of its body under frames of changing
 *              length, the camera keeps its distance to the drawn figure through a correction, and the share of
 *              the turn is the same over two half frames as over one whole frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-06
 * @version     00.00.28.00040 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_figure_ride.hpp>

#include <cmath>
#include <limits>

namespace {

constexpr double kStep = 1.0 / 30.0;     // one fixed step of Dynamics
constexpr double kFrame = 1.0 / 120.0;   // a frame of 120 Hz
constexpr double kSlowFrame = 0.1;       // a frame of 10 Hz, twice the time constant of the offset
constexpr double kTurnRate = 8.0;        // a rate of the turn per second, as SHA's hud_figure_body_turn_rate gives one
constexpr double kLongFrame = 1.0 / 60.0;  // a frame of 60 Hz, twice the short one
constexpr double kPace = 6.0;              // m/s - the pace of a running figure
constexpr double kPaceShare = 0.1;         // the drawn pace may stray this share from the pace of the body in a frame
constexpr int kSettleFrames = 120;         // frames of a walk before the pace is judged: a second at 120 Hz
constexpr double kSlowShareLeft = 0.2;     // most share of a correction a frame of 10 Hz leaves: e^(-0.1 / 0.05) is 0.135
constexpr double kEyeBehind = -4.0;        // m - the eye behind the figure along x, as the follow camera holds it
constexpr double kCorrection = 1.0;        // m - a correction of the port that sets the body anew
constexpr int kUnmeasuredFrames = 5;       // frames in a row the port gives no measured place
constexpr double kHitchFrame = 0.5;        // s - a frame of a hitching window run, ten times the offset constant
constexpr double kHalfHitchFrame = 0.25;   // s - the frame after it, half as long
constexpr int kHitchFrames = 8;            // frames of a hitching walk, long and half long in turn
constexpr double kPortShare = 0.5;         // share of the frame's walk a lagging port advances in a renewed frame
constexpr double kSlope = 0.3;             // rise per metre of the plane the figure climbs, the slope near x 16.9 z 16.4 of the start
constexpr double kWalkPace = 1.4;          // m/s - the pace of a walking figure
constexpr int kFramesPerStep = 4;          // frames of 120 Hz per fixed step of 30 Hz: the port is renewed in every fourth
constexpr double kPlaneTolerance = 1.0e-9; // m - the drawn place may stand this far off the plane, double rounding

}  // namespace

using ase::adp::godot::figure_step_drawn;
using ase::adp::godot::figure_step_lag;
using ase::adp::godot::figure_step_ride;
using ase::adp::godot::figure_step_take;
using ase::adp::godot::figure_turn_closed;
using ase::adp::godot::FigureStepWay;

TEST_CASE("usecase:101588: a new figure stands at the place of its port at once") {
    // RED-WHEN: a fresh way keeps an offset (figure_step_take without its fresh branch): a new figure is then drawn
    // away from its port and slides to it
    FigureStepWay way;
    figure_step_take(way, 2.0, 0.0, 3.0, 0.0, 0.0, kFrame, true);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    CHECK(x == doctest::Approx(2.0));
    CHECK(z == doctest::Approx(3.0));
    CHECK(way.off_x == doctest::Approx(0.0));
    CHECK(way.off_z == doctest::Approx(0.0));
}

TEST_CASE("usecase:101588: a fresh way takes no unmeasured place, and its first measured place stands at once") {
    // RED-WHEN: the fresh branch of figure_step_take takes a NaN place (the finite check only after it): the way then
    // holds NaN as the place of the body, and the next frame's offset takes it up as its correction
    const double unmeasured = std::numeric_limits<double>::quiet_NaN();
    FigureStepWay way;
    figure_step_take(way, unmeasured, unmeasured, unmeasured, 0.0, 0.0, kFrame, true);
    CHECK(std::isfinite(way.to_x));
    CHECK(std::isfinite(way.to_y));
    CHECK(std::isfinite(way.to_z));
    CHECK(std::isfinite(way.off_x));
    figure_step_take(way, unmeasured, 0.0, kCorrection, 0.0, 0.0, kFrame, true);
    CHECK(std::isfinite(way.to_x));
    // the first measured place is taken fresh: the body stands there and the mesh carries no offset
    figure_step_take(way, kCorrection, 0.0, kCorrection, 0.0, 0.0, kFrame, true);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    CHECK(x == doctest::Approx(kCorrection));
    CHECK(z == doctest::Approx(kCorrection));
    CHECK(way.off_x == doctest::Approx(0.0));
    CHECK(way.off_z == doctest::Approx(0.0));
}

TEST_CASE("usecase:101588: a place the port has not measured never enters the way, and the next measured one is drawn") {
    // RED-WHEN: figure_step_take takes a NaN place into the offset (window walk 2026-12-02 11:55: the figure drawn at
    // NaN in every frame after it, blocks of 68 refused transforms per frame): the offset then stays NaN for good
    const double unmeasured = std::numeric_limits<double>::quiet_NaN();
    FigureStepWay way;
    figure_step_take(way, kCorrection, 0.0, kCorrection, 0.0, 0.0, kFrame, true);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    // ENTRY: the first unmeasured place leaves the way at the last measured one
    figure_step_take(way, unmeasured, unmeasured, unmeasured, 0.0, 0.0, kFrame, false);
    figure_step_drawn(way, x, y, z);
    CHECK(std::isfinite(x));
    CHECK(std::isfinite(y));
    CHECK(std::isfinite(z));
    CHECK(way.to_x == doctest::Approx(kCorrection));
    // REPEAT: frame after frame without a measured place, the way stays finite and where it was
    for (int frame = 0; frame < kUnmeasuredFrames; ++frame) {
        figure_step_take(way, kCorrection, unmeasured, kCorrection, 0.0, 0.0, kFrame, false);
    }
    figure_step_drawn(way, x, y, z);
    CHECK(std::isfinite(way.off_x));
    CHECK(std::isfinite(way.off_y));
    CHECK(std::isfinite(way.off_z));
    CHECK(x == doctest::Approx(kCorrection));
    CHECK(z == doctest::Approx(kCorrection));
    // END: the next measured place is taken up as any correction, the mesh drawn finite between both
    figure_step_take(way, 2.0 * kCorrection, 0.0, kCorrection, 0.0, 0.0, kFrame, false);
    figure_step_drawn(way, x, y, z);
    CHECK(way.to_x == doctest::Approx(2.0 * kCorrection));
    CHECK(std::isfinite(x));
    CHECK(x >= kCorrection);
    CHECK(x < 2.0 * kCorrection);
}

TEST_CASE("usecase:101588: a correction sets the body at once and the mesh stays where it was drawn") {
    // RED-WHEN: figure_step_take moves the mesh with the body (the offset does not take up the jump): the drawn
    // figure then leaps by the whole correction in one frame
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, 0.0, 0.0, kFrame, true);
    figure_step_take(way, kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);
    CHECK(way.to_x == doctest::Approx(kCorrection));
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    CHECK(x == doctest::Approx(0.0));  // the frame of the move draws the mesh where it stood
    double lag_x = 0.0;
    double lag_y = 0.0;
    double lag_z = 0.0;
    figure_step_lag(way, lag_x, lag_y, lag_z);
    CHECK(lag_x == doctest::Approx(-kCorrection));
    // the mesh follows: every frame closes part of the offset, never all of it
    figure_step_take(way, kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);
    figure_step_drawn(way, x, y, z);
    CHECK(x > 0.0);
    CHECK(x < kCorrection);
    // the next move starts where the mesh is drawn, never at the place the port gave before
    const double drawn_before = x;
    figure_step_take(way, 2.0 * kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);
    figure_step_drawn(way, x, y, z);
    CHECK(x > drawn_before);
    CHECK(x < 2.0 * kCorrection);
    CHECK(way.to_x == doctest::Approx(2.0 * kCorrection));
}

TEST_CASE("usecase:101588: a slow port under fast frames is spread over several frames, never drawn at once") {
    // RED-WHEN: the offset closes in one frame (a time constant at or under a frame of 120 Hz, or no offset at all):
    // every move of a port slower than the frame is then drawn at once and the figure jumps at each move
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, 0.0, 0.0, kFrame, true);
    for (int frame = 0; frame < 23; ++frame) {
        figure_step_take(way, 0.0, 0.0, 0.0, 0.0, 0.0, kFrame, false);
    }
    figure_step_take(way, kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);  // the move of a port pass of 24 frames, 200 ms
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    CHECK(x == doctest::Approx(0.0));
    double last = x;
    int rising = 0;
    for (int frame = 0; frame < 6; ++frame) {
        figure_step_take(way, kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);
        figure_step_drawn(way, x, y, z);
        CHECK(x > last);
        CHECK(x < kCorrection);
        CHECK(x - last < 0.5 * kCorrection);  // no frame takes the larger half of the move
        last = x;
        ++rising;
    }
    CHECK(rising == 6);
}

TEST_CASE("usecase:101588: the offset of the mesh decays free of the frame rate") {
    // RED-WHEN: the decay takes a share of dt times a rate instead of 1 - e^(-dt / tau): two half frames then take
    // off less than one whole frame, and the mesh catches up slower at higher frame rates
    FigureStepWay whole;
    figure_step_take(whole, 0.0, 0.0, 0.0, 0.0, 0.0, kFrame, true);
    figure_step_take(whole, kCorrection, 0.0, 0.0, 0.0, 0.0, kFrame, false);
    FigureStepWay halves = whole;
    figure_step_take(whole, kCorrection, 0.0, 0.0, 0.0, 0.0, kStep, false);
    figure_step_take(halves, kCorrection, 0.0, 0.0, 0.0, 0.0, kStep / 2.0, false);
    figure_step_take(halves, kCorrection, 0.0, 0.0, 0.0, 0.0, kStep / 2.0, false);
    CHECK(halves.off_x == doctest::Approx(whole.off_x).epsilon(1.0e-5));
    CHECK(whole.off_x > -kCorrection);
    CHECK(whole.off_x < 0.0);
    // a long frame, a frame of 10 Hz, closes nearly all of a correction by itself
    FigureStepWay slow;
    figure_step_take(slow, 0.0, 0.0, 0.0, 0.0, 0.0, kSlowFrame, true);
    figure_step_take(slow, 0.5, 0.0, 0.0, 0.0, 0.0, kSlowFrame, false);
    figure_step_take(slow, 0.5, 0.0, 0.0, 0.0, 0.0, kSlowFrame, false);
    CHECK(slow.off_x > -0.5 * kSlowShareLeft);
    CHECK(slow.off_x < 0.0);
}

TEST_CASE("usecase:101588: the drawn figure walks at the pace of its body in every frame of changing length") {
    // RED-WHEN: the figure is blended from the place before over the span of the last move (godot_figure_step.cpp
    // before CAUSA_ASE_CAMERA step 8): at a move in every frame it draws the step of the frame before, so frames
    // of 1/120 s and 1/60 s in turn draw it at half and at twice its pace
    FigureStepWay way;
    double place = 0.0;
    figure_step_take(way, place, 0.0, 0.0, 0.0, 0.0, kFrame, true);
    double last = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 0; frame < kSettleFrames * 2; ++frame) {
        const double dt = frame % 2 == 0 ? kFrame : kLongFrame;
        place += kPace * dt;
        figure_step_take(way, place, 0.0, 0.0, kPace, 0.0, dt, false);
        figure_step_drawn(way, x, y, z);
        if (frame >= kSettleFrames) {
            CHECK((x - last) / dt == doctest::Approx(kPace).epsilon(kPaceShare));
            ++judged;
        }
        last = x;
    }
    CHECK(judged == kSettleFrames);
}

TEST_CASE("usecase:101588: under frames longer than the offset constant the drawn figure walks at the pace of its body") {
    // RED-WHEN: figure_step_take takes the walk of the frame into the offset as well (the whole move to_x - x, no
    // vel_x * dt): a frame of 0.5 s then draws the place of the frame before, and frames of 0.5 s and 0.25 s in turn
    // draw the figure at half and at twice its pace (window run 20261204-040105, jolts of 4.38 m/s over 548 ms)
    FigureStepWay way;
    double place = 0.0;
    figure_step_take(way, place, 0.0, 0.0, kPace, 0.0, kFrame, true);
    double last = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 0; frame < kHitchFrames; ++frame) {
        const double dt = frame % 2 == 0 ? kHitchFrame : kHalfHitchFrame;
        place += kPace * dt;
        figure_step_take(way, place, 0.0, 0.0, kPace, 0.0, dt, false);
        figure_step_drawn(way, x, y, z);
        CHECK((x - last) / dt == doctest::Approx(kPace).epsilon(kPaceShare));
        last = x;
        ++judged;
    }
    CHECK(judged == kHitchFrames);
}

TEST_CASE("usecase:101588: a figure walking up a plane is drawn on the plane in every frame, never under it") {
    // RED-WHEN: the walk of a frame closes the trail of the mesh on the ground plane only (off_x, off_z) and leaves
    // its height (off_y): uphill the mesh then stands over its body at the lower height of the place behind it, under
    // the drawn ground by slope times trail (T0631, window run 20261205-231327: -0.0244 m walking, standing in band)
    FigureStepWay way;
    double port = 0.0;
    figure_step_take(way, port, kSlope * port, 0.0, kWalkPace, 0.0, kFrame, true);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 1; frame <= kSettleFrames; ++frame) {
        if (frame % kFramesPerStep == 0) {
            port += kWalkPace * kStep;
        }
        figure_step_take(way, port, kSlope * port, 0.0, kWalkPace, 0.0, kFrame, false);
        figure_step_drawn(way, x, y, z);
        CHECK(std::abs(y - kSlope * x) < kPlaneTolerance);
        ++judged;
    }
    CHECK(x < port);  // the counter probe of the trail: the mesh walks behind its body, so the plane is judged off the port
    CHECK(judged == kSettleFrames);
}

TEST_CASE("usecase:101588: a port that advances less than the frame's walk never draws the figure backward") {
    // RED-WHEN: figure_step_take takes the whole walk vel_x * dt into the offset although the port advanced only part
    // of it in that frame: the mesh then stands ahead of the body, and the next frame without a renewed place decays
    // the offset and draws the figure back to its body (window run 20261204-074813, AC-AVT-CLIENT-ANDROID-0013:
    // speeds of -4.93, +4.98, -7.59 and +5.92 m/s in turn over frames of 381 to 520 ms)
    FigureStepWay way;
    double place = 0.0;
    figure_step_take(way, place, 0.0, 0.0, kPace, 0.0, kHitchFrame, true);
    double last = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 0; frame < kHitchFrames; ++frame) {
        // a renewed frame in which the port advanced part of the walk, then a frame the port did not renew
        const bool renewed = frame % 2 == 0;
        if (renewed) {
            place += kPortShare * kPace * kHitchFrame;
        }
        figure_step_take(way, place, 0.0, 0.0, kPace, 0.0, kHitchFrame, false);
        figure_step_drawn(way, x, y, z);
        INFO("frame " << frame << (renewed ? " renewed" : " not renewed") << ", drawn " << x << ", body " << place
                      << ", before " << last);
        CHECK(x >= last);       // the drawn figure never steps back while its body walks forward
        CHECK(x <= place + 1.0e-9);  // the mesh never stands ahead of its body along the walk
        last = x;
        ++judged;
    }
    CHECK(judged == kHitchFrames);
}

TEST_CASE("usecase:101588: the camera keeps its distance to the drawn figure in every frame of a walk") {
    // RED-WHEN: figure_step_ride leaves the offset of the drawn mesh out (the eye then stands at the raw place of the
    // port): at a correction the eye leaps the whole jump in one frame while the mesh stays where it was drawn, so
    // the distance check and the leap check fall in that frame. The port corrects the body on all three axes, so the
    // eye of each axis falls the same way when its offset is left out.
    FigureStepWay way;
    double place = 0.0;
    double place_y = 0.0;
    double place_z = 0.0;
    figure_step_take(way, place, place_y, place_z, 0.0, 0.0, kFrame, true);
    double last_eye = kEyeBehind;
    double last_eye_y = 0.0;
    double last_eye_z = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int frames = 0;
    for (int frame = 0; frame < kSettleFrames; ++frame) {
        place += kPace * kFrame;
        if (frame == kSettleFrames / 2) {
            place += kCorrection;  // the port corrects the body midway, on every axis
            place_y += kCorrection;
            place_z += kCorrection;
        }
        figure_step_take(way, place, place_y, place_z, 0.0, 0.0, kFrame, false);
        figure_step_drawn(way, x, y, z);
        // the eye is filed from the place of the port, as the follow camera files it, and rides the drawn offset
        double drawn_eye = way.to_x + kEyeBehind;
        double eye_y = way.to_y;
        double eye_z = way.to_z;
        figure_step_ride(way, drawn_eye, eye_y, eye_z);
        CHECK(drawn_eye - x == doctest::Approx(kEyeBehind));
        CHECK(eye_y == doctest::Approx(y));
        CHECK(eye_z == doctest::Approx(z));
        // the eye never leaps: no frame moves it by the larger half of the correction, on any axis
        CHECK(drawn_eye - last_eye < 0.5 * kCorrection);
        CHECK(eye_y - last_eye_y < 0.5 * kCorrection);
        CHECK(eye_z - last_eye_z < 0.5 * kCorrection);
        last_eye = drawn_eye;
        last_eye_y = eye_y;
        last_eye_z = eye_z;
        ++frames;
    }
    CHECK(frames == kSettleFrames);
}

TEST_CASE("usecase:101588: the share of the turn is free of the frame rate") {
    // RED-WHEN figure_turn_closed takes the share as rate times frame length instead of the closed decay
    // 1 - exp(-dt * rate): two half frames then close more of the course than one whole frame, and a frame of 10 s
    // closes more than the whole course.
    const double whole = figure_turn_closed(kStep, kTurnRate);
    const double half = figure_turn_closed(kStep / 2.0, kTurnRate);
    // two half frames close 1 - (1 - half)^2 of the open course, as much as one whole frame
    CHECK(1.0 - (1.0 - half) * (1.0 - half) == doctest::Approx(whole).epsilon(1.0e-5));
    CHECK(whole > 0.0);
    CHECK(whole < 1.0);
    CHECK(figure_turn_closed(0.0, kTurnRate) == doctest::Approx(0.0));
    CHECK(figure_turn_closed(10.0, kTurnRate) == doctest::Approx(1.0).epsilon(1.0e-5));
}

TEST_CASE("usecase:101588: a standing figure keeps its drawn float once the decay is below a float step (F1912)") {
    // RED-WHEN figure_step_take lets the offset decay without end: near x 17 the drawn float to + off then walks the
    // decay tail as a staircase, frames that step one float between frames that step none, and the stand line flipped
    // between moves and stands at each stair (gdunit_20261205-210507: 13 of 23 moves lines on a step below 1e-5 m).
    constexpr double kStandX = 17.27;      // m - where the figure stood in that run
    constexpr double kStandZ = -31.39;
    constexpr double kSmallOffset = 2.0e-5;  // m - a correction about ten float steps wide at that place
    constexpr uint32_t kStandFrames = 240u;  // two seconds of 120 Hz
    FigureStepWay way;
    figure_step_take(way, kStandX, 0.0, kStandZ, 0.0, 0.0, kFrame, true);
    way.off_x = kSmallOffset;
    way.off_z = -kSmallOffset;
    uint32_t changes = 0u;
    uint32_t still_after_change = 0u;
    float before_x = 0.0f;
    float before_z = 0.0f;
    bool moved_before = false;
    for (uint32_t frame = 0u; frame < kStandFrames; ++frame) {
        figure_step_take(way, kStandX, 0.0, kStandZ, 0.0, 0.0, kFrame, false);
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        figure_step_drawn(way, x, y, z);
        const auto drawn_x = static_cast<float>(x);
        const auto drawn_z = static_cast<float>(z);
        const bool moved = frame > 0u && (drawn_x != before_x || drawn_z != before_z);
        changes += moved ? 1u : 0u;
        // a frame that stands between two frames that move is the flip the stand line counted
        still_after_change += (frame > 1u && moved && !moved_before && changes > 1u) ? 1u : 0u;
        moved_before = moved;
        before_x = drawn_x;
        before_z = drawn_z;
    }
    CHECK(still_after_change == 0u);
    CHECK(way.off_x == doctest::Approx(0.0));
    CHECK(way.off_z == doctest::Approx(0.0));
}

TEST_CASE("usecase:101588: a frame of no length keeps a correction of any size (F1912)") {
    // RED-WHEN the float-step close of figure_step_take runs at dt 0: the decay share is then 0, every offset reads as
    // below a float step, and a correction of a metre vanished in one frame that decayed nothing
    constexpr double kCorrection = 1.0;  // m - an offset the port laid a moment before
    FigureStepWay way;
    figure_step_take(way, 5.0, 0.0, 7.0, 0.0, 0.0, kFrame, true);
    way.off_x = kCorrection;
    way.off_z = -kCorrection;
    figure_step_take(way, 5.0, 0.0, 7.0, 0.0, 0.0, 0.0, false);
    CHECK(way.off_x == doctest::Approx(kCorrection));
    CHECK(way.off_z == doctest::Approx(-kCorrection));
}
