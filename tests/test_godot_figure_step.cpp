/**
 * ASE ADAPTER TESTS - THE DRAWN FIGURE BETWEEN TWO FIXED STATES WITHOUT GODOT
 *
 * @file        test_godot_figure_step.cpp
 * @design      DSGN_030
 * @brief       A figure walks at the pace of its body, drawn between the two fixed states around the draw time, a
 *              correction is drawn over the step it arrives in, and it turns in the same time at every frame rate
 * @description PLAN_ASE_TICK T.4 point 3 and T.5, B0943, CAUSA_ASE_CAMERA chain step 8: the body stands at the newest
 *              fixed state the host handed, and the drawn figure stands at the linear interpolation between the two
 *              fixed states around the draw time, two fixed steps behind the simulated wall clock; the way carries
 *              the drawn place as an offset from the body (godot_figure_step.hpp), the decaying offset of before is
 *              gone. Held here: a new figure stands at its place at once, an unmeasured place never enters the ring,
 *              a correction sets the body at once while the drawn figure stays where it was and walks the correction
 *              over one step, a slow port is spread over the frames of its span, the drawn figure walks at the pace
 *              of its body under frames of changing length and under frames longer than a step, on the plane it
 *              climbs, never backward under an uneven port, a standing figure keeps its drawn float, a frame of no
 *              length moves nothing, and the share of the turn is the same over two half frames as over one whole
 *              frame. ONE TARGET, ONE SOURCE (tests/CMakeLists.txt): the draw clock and the ring the drawing reads
 *              stand in test_godot_figure_draw_clock.hpp, the camera that rides the drawn figure in
 *              test_godot_figure_ride.hpp, both included here.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.28.00041 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_figure_step.hpp>

#include "test_godot_figure_draw_clock.hpp"
#include "test_godot_figure_ride.hpp"

#include <cmath>
#include <cstdint>
#include <limits>

namespace {

constexpr double kStep = 1.0 / 30.0;     // one fixed step of Dynamics
constexpr double kFrame = 1.0 / 120.0;   // a frame of 120 Hz
constexpr double kSlowFrame = 0.1;       // a frame of 10 Hz, three fixed steps
constexpr double kTurnRate = 8.0;        // a rate of the turn per second, as SHA's hud_figure_body_turn_rate gives one
constexpr double kLongFrame = 1.0 / 60.0;  // a frame of 60 Hz, twice the short one
constexpr double kPace = 6.0;              // m/s - the pace of a running figure
constexpr double kPaceShare = 0.1;         // the drawn pace may stray this share from the pace of the body in a frame
constexpr int kSettleFrames = 120;         // frames of a walk before the pace is judged: a second at 120 Hz
constexpr double kSlowShareLeft = 0.2;     // most share of a slow port's move one frame of 120 Hz may draw: 1/24 is 0.042
constexpr double kCorrection = 1.0;        // m - a correction of the port that sets the body anew
constexpr int kUnmeasuredFrames = 5;       // frames in a row the port gives no measured place
constexpr double kHitchFrame = 0.5;        // s - a frame of a hitching window run, fifteen fixed steps
constexpr double kHalfHitchFrame = 0.25;   // s - the frame after it, half as long
constexpr int kHitchFrames = 8;            // frames of a hitching walk, long and half long in turn
constexpr double kPortShare = 0.5;         // share of a step's walk a lagging port advances in every other step
constexpr double kSlope = 0.3;             // rise per metre of the plane the figure climbs, the slope near x 16.9 z 16.4 of the start
constexpr double kWalkPace = 1.4;          // m/s - the pace of a walking figure
constexpr int kFramesPerStep = 4;          // frames of 120 Hz per fixed step of 30 Hz: the port is renewed in every fourth
constexpr double kPlaneTolerance = 1.0e-9; // m - the drawn place may stand this far off the plane, double rounding

/**
 * The host hands the state of the last fixed step by `wall` of a body walking at `pace` up a plane of `slope` from
 * the origin at simulated time 0, with its simulated time, into the ring of the hand-over: a pass of no compute time.
 */
void hand_walk(ase::adp::godot::FigureStepRing& ring, double wall, double pace, double slope) {
    const double sim = std::floor(wall / kStep + 1.0e-9) * kStep;
    ase::adp::godot::figure_ring_push(ring, sim, pace * sim, slope * pace * sim, 0.0);
}

}  // namespace

using ase::adp::godot::figure_step_drawn;
using ase::adp::godot::figure_step_lag;
using ase::adp::godot::figure_step_take;
using ase::adp::godot::figure_turn_closed;
using ase::adp::godot::FigureStepWay;

TEST_CASE("usecase:101588: a new figure stands at the place of its port at once") {
    // RED-WHEN: a way of a ring with one state carries an offset (figure_step_take without its hold at a single
    // state): a new figure is then drawn away from its port and slides to it
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 2.0, 0.0, 3.0);
    FigureStepWay way;
    (void)figure_step_take(way, ring, -2.0 * kStep);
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
    // RED-WHEN: figure_ring_push takes a NaN place or a NaN time (the finite check only after it): the ring then
    // holds NaN as a state of the body, and every frame whose draw time it brackets draws the figure at NaN
    const double unmeasured = std::numeric_limits<double>::quiet_NaN();
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, unmeasured, unmeasured, unmeasured);
    figure_ring_push(ring, unmeasured, kCorrection, 0.0, kCorrection);
    CHECK(ring.kept == 0u);
    FigureStepWay way;
    CHECK_FALSE(figure_step_take(way, ring, 0.0));  // an empty ring leaves the way as it was
    CHECK(std::isfinite(way.to_x));
    CHECK(std::isfinite(way.to_y));
    CHECK(std::isfinite(way.to_z));
    CHECK(std::isfinite(way.off_x));
    // the first measured place is taken fresh: the body stands there and the drawn place carries no offset
    figure_ring_push(ring, kStep, kCorrection, 0.0, kCorrection);
    (void)figure_step_take(way, ring, 0.0);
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
    // RED-WHEN: figure_ring_push lays a NaN place into the ring (window walk 2026-12-02 11:55: the figure drawn at
    // NaN in every frame after it, blocks of 68 refused transforms per frame): the drawn place then stays NaN for
    // every draw time between that state and its neighbours
    const double unmeasured = std::numeric_limits<double>::quiet_NaN();
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, kCorrection, 0.0, kCorrection);
    // REPEAT: step after step without a measured place, the ring keeps the last measured state
    for (int frame = 1; frame <= kUnmeasuredFrames; ++frame) {
        figure_ring_push(ring, frame * kStep, kCorrection, unmeasured, kCorrection);
    }
    CHECK(ring.kept == 1u);
    FigureStepWay way;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    CHECK_FALSE(figure_step_take(way, ring, kStep));  // no state after the draw time: the frame holds and says so
    figure_step_drawn(way, x, y, z);
    CHECK(std::isfinite(x));
    CHECK(std::isfinite(y));
    CHECK(std::isfinite(z));
    CHECK(std::isfinite(way.off_x));
    CHECK(std::isfinite(way.off_y));
    CHECK(std::isfinite(way.off_z));
    CHECK(x == doctest::Approx(kCorrection));
    // END: the next measured state enters, and a draw time between both draws the figure finite between both
    figure_ring_push(ring, (kUnmeasuredFrames + 1) * kStep, 2.0 * kCorrection, 0.0, kCorrection);
    CHECK(figure_step_take(way, ring, (kUnmeasuredFrames + 0.5) * kStep));
    figure_step_drawn(way, x, y, z);
    CHECK(way.to_x == doctest::Approx(2.0 * kCorrection));
    CHECK(std::isfinite(x));
    CHECK(x > kCorrection);
    CHECK(x < 2.0 * kCorrection);
}

TEST_CASE("usecase:101588: a correction sets the body at once and the mesh stays where it was drawn") {
    // RED-WHEN: the frame draws the newest state (the place of the last pass set as it came, the counter probe
    // set_last of AC-AVT-ADP-GODOT-0007): the drawn figure then leaps by the whole correction in the frame the state
    // arrives, while the draw time still stands two steps behind it
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 2.0 * kStep);
    figure_ring_push(ring, 0.0, 0.0, 0.0, 0.0);
    figure_ring_push(ring, kStep, 0.0, 0.0, 0.0);
    figure_ring_push(ring, 2.0 * kStep, kCorrection, 0.0, 0.0);  // the correction arrives two steps ahead of the draw time
    double wall = 2.0 * kStep;
    FigureStepWay way;
    CHECK(figure_step_take(way, ring, figure_draw_time(clock)));
    CHECK(way.to_x == doctest::Approx(kCorrection));  // the body stands at the correction at once
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    CHECK(x == doctest::Approx(0.0));  // the frame of the move draws the figure where it stood
    double lag_x = 0.0;
    double lag_y = 0.0;
    double lag_z = 0.0;
    figure_step_lag(way, lag_x, lag_y, lag_z);
    CHECK(lag_x == doctest::Approx(-kCorrection));
    // the figure follows: it walks the correction over the frames of one step, never the larger half in one frame,
    // and stands at it once the draw time reached the state of the correction
    double last = x;
    for (int frame = 1; frame <= 2 * kFramesPerStep; ++frame) {
        wall += kFrame;
        figure_draw_clock_advance(clock, kFrame);
        figure_ring_push(ring, std::floor(wall / kStep + 1.0e-9) * kStep, kCorrection, 0.0, 0.0);
        (void)figure_step_take(way, ring, figure_draw_time(clock));
        figure_step_drawn(way, x, y, z);
        CHECK(x >= last);
        CHECK(x <= kCorrection + 1.0e-12);
        CHECK(x - last < 0.5 * kCorrection);
        last = x;
    }
    CHECK(x == doctest::Approx(kCorrection));
}

TEST_CASE("usecase:101588: a slow port under fast frames is spread over several frames, never drawn at once") {
    // RED-WHEN: the frame draws the newest state, or interpolates over a frame instead of the span between the two
    // states around the draw time: every move of a port slower than the frame is then drawn at once and the figure
    // jumps at each move
    constexpr double kSlowSpan = 24.0 * kFrame;  // s - the span of a port pass of 24 frames, 200 ms
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 0.0, 0.0, 0.0);
    figure_ring_push(ring, kSlowSpan, kCorrection, 0.0, 0.0);
    FigureStepWay way;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double last = 0.0;
    int rising = 0;
    for (int frame = 1; frame < 24; ++frame) {
        CHECK(figure_step_take(way, ring, frame * kFrame));
        figure_step_drawn(way, x, y, z);
        CHECK(x > last);
        CHECK(x < kCorrection);
        CHECK(x - last < kSlowShareLeft * kCorrection);  // no frame takes more than its share of the move
        last = x;
        ++rising;
    }
    CHECK(rising == 23);
}

TEST_CASE("usecase:101588: the drawn figure walks at the pace of its body in every frame of changing length") {
    // RED-WHEN: the figure is drawn at the newest state, or blended from the place before over the span of the last
    // move (godot_figure_step.cpp before CAUSA_ASE_CAMERA step 8): frames of 1/120 s and 1/60 s in turn then draw it
    // at changing pace, still and leaping in turn
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    hand_walk(ring, 0.0, kPace, 0.0);
    FigureStepWay way;
    double wall = 0.0;
    double last = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 0; frame < kSettleFrames * 2; ++frame) {
        const double dt = frame % 2 == 0 ? kFrame : kLongFrame;
        wall += dt;
        hand_walk(ring, wall, kPace, 0.0);
        figure_draw_clock_advance(clock, dt);
        CHECK(figure_step_take(way, ring, figure_draw_time(clock)));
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
    // RED-WHEN: the frame draws the newest state, or the draw clock advances by the step instead of the frame: a frame
    // of 0.5 s then draws the place of the frame before, and frames of 0.5 s and 0.25 s in turn draw the figure at
    // half and at twice its pace (window run 20261204-040105, jolts of 4.38 m/s over 548 ms)
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    hand_walk(ring, 0.0, kPace, 0.0);
    FigureStepWay way;
    double wall = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double last = 0.0;
    int judged = 0;
    for (int frame = 0; frame < kHitchFrames; ++frame) {
        const double dt = frame % 2 == 0 ? kHitchFrame : kHalfHitchFrame;
        wall += dt;
        hand_walk(ring, wall, kPace, 0.0);
        figure_draw_clock_advance(clock, dt);
        CHECK(figure_step_take(way, ring, figure_draw_time(clock)));
        figure_step_drawn(way, x, y, z);
        if (frame > 0) {  // the first frame starts from the boot before time 0, where the body stood
            CHECK((x - last) / dt == doctest::Approx(kPace).epsilon(kPaceShare));
            ++judged;
        }
        last = x;
    }
    CHECK(judged == kHitchFrames - 1);
}

TEST_CASE("usecase:101588: a figure walking up a plane is drawn on the plane in every frame, never under it") {
    // RED-WHEN: the interpolation closes the ground plane only (x and z between two states) and leaves the height of
    // the newest state (y): uphill the figure then stands over its drawn place at the height of the state ahead of
    // it, off the drawn ground by slope times the walk of a step (T0631, window run 20261205-231327: -0.0244 m)
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    hand_walk(ring, 0.0, kWalkPace, kSlope);
    FigureStepWay way;
    double wall = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int frame = 1; frame <= kSettleFrames; ++frame) {
        wall += kFrame;
        hand_walk(ring, wall, kWalkPace, kSlope);
        figure_draw_clock_advance(clock, kFrame);
        (void)figure_step_take(way, ring, figure_draw_time(clock));
        figure_step_drawn(way, x, y, z);
        CHECK(std::abs(y - kSlope * x) < kPlaneTolerance);
        ++judged;
    }
    CHECK(x < way.to_x);  // the counter probe of the trail: the figure walks behind its body, so the plane is judged off the newest state
    CHECK(judged == kSettleFrames);
}

TEST_CASE("usecase:101588: a port that advances less than the frame's walk never draws the figure backward") {
    // RED-WHEN: the drawn place is extrapolated from the two last states, or drawn ahead of the newest one: a port
    // that advances the whole walk in one step and part of it in the next then draws the figure forward and back in
    // turn (window run 20261204-074813, AC-AVT-CLIENT-ANDROID-0013: speeds of -4.93, +4.98, -7.59 and +5.92 m/s in
    // turn over frames of 381 to 520 ms)
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    double place = 0.0;
    figure_ring_push(ring, 0.0, place, 0.0, 0.0);
    FigureStepWay way;
    double last = 0.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    int judged = 0;
    for (int step = 1; step <= kHitchFrames; ++step) {
        // a step in which the port advanced the whole walk, then one in which it advanced only part of it; the state
        // of the step before is handed at its own time, so the frames of this step draw between the two before it
        if (step > 1) {
            place += (step % 2 == 0 ? kPortShare : 1.0) * kPace * kStep;
            figure_ring_push(ring, (step - 1) * kStep, place, 0.0, 0.0);
        }
        for (int frame = 0; frame < kFramesPerStep; ++frame) {
            figure_draw_clock_advance(clock, kFrame);
            (void)figure_step_take(way, ring, figure_draw_time(clock));
            figure_step_drawn(way, x, y, z);
            INFO("step " << step << ", drawn " << x << ", body " << place << ", before " << last);
            CHECK(x >= last);            // the drawn figure never steps back while its body walks forward
            CHECK(x <= place + 1.0e-9);  // the figure never stands ahead of its body along the walk
            last = x;
            ++judged;
        }
    }
    CHECK(judged == kHitchFrames * kFramesPerStep);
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
    // RED-WHEN the drawn place of a standing figure carries any rest of a correction (the decaying offset of before
    // let it decay without end): near x 17 the drawn float then walks the tail as a staircase, frames that step one
    // float between frames that step none, and the stand line flipped between moves and stands at each stair
    // (gdunit_20261205-210507: 13 of 23 moves lines on a step below 1e-5 m). Between two states of the same place
    // the interpolation draws that place exactly, so no frame changes the drawn float.
    constexpr double kStandX = 17.27;      // m - where the figure stood in that run
    constexpr double kStandZ = -31.39;
    constexpr uint32_t kStandFrames = 240u;  // two seconds of 120 Hz
    FigureStepRing ring;
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    figure_ring_push(ring, 0.0, kStandX, 0.0, kStandZ);
    FigureStepWay way;
    double wall = 0.0;
    uint32_t changes = 0u;
    float before_x = 0.0f;
    float before_z = 0.0f;
    for (uint32_t frame = 0u; frame < kStandFrames; ++frame) {
        wall += kFrame;
        figure_ring_push(ring, std::floor(wall / kStep + 1.0e-9) * kStep, kStandX, 0.0, kStandZ);
        figure_draw_clock_advance(clock, kFrame);
        (void)figure_step_take(way, ring, figure_draw_time(clock));
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        figure_step_drawn(way, x, y, z);
        const auto drawn_x = static_cast<float>(x);
        const auto drawn_z = static_cast<float>(z);
        // a frame that moves the drawn float of a standing figure is a stair the stand line counted
        changes += (frame > 0u && (drawn_x != before_x || drawn_z != before_z)) ? 1u : 0u;
        before_x = drawn_x;
        before_z = drawn_z;
    }
    CHECK(changes == 0u);
    CHECK(way.off_x == 0.0);
    CHECK(way.off_z == 0.0);
}

TEST_CASE("usecase:101588: a frame of no length keeps a correction of any size (F1912)") {
    // RED-WHEN figure_draw_clock_advance takes a frame of no length as a step of its own, or the way closes an
    // offset without time passing: a correction of a metre then changes in a frame in which no time passed, and
    // the drawn figure moves while the clock stands
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 5.0, 0.0, 7.0);
    figure_ring_push(ring, kStep, 5.0 + kCorrection, 0.0, 7.0 - kCorrection);
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 2.5 * kStep);
    FigureStepWay way;
    (void)figure_step_take(way, ring, figure_draw_time(clock));
    const double off_x = way.off_x;
    const double off_z = way.off_z;
    figure_draw_clock_advance(clock, 0.0);
    (void)figure_step_take(way, ring, figure_draw_time(clock));
    CHECK(way.off_x == off_x);
    CHECK(way.off_z == off_z);
    CHECK(off_x == doctest::Approx(-0.5 * kCorrection));
    CHECK(off_z == doctest::Approx(0.5 * kCorrection));
    // a frame of 10 Hz passes three steps: the draw time then stands at the newest state and the offset is closed
    figure_draw_clock_advance(clock, kSlowFrame);
    CHECK_FALSE(figure_step_take(way, ring, figure_draw_time(clock)));
    CHECK(way.off_x == doctest::Approx(0.0));
    CHECK(way.off_z == doctest::Approx(0.0));
}
