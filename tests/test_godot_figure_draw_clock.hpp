#pragma once

/**
 * ASE ADAPTER TESTS - THE DRAW CLOCK AND THE RING OF FIXED STATES WITHOUT GODOT
 *
 * @file        test_godot_figure_draw_clock.hpp
 * @brief       The draw clock stands two fixed steps behind the simulated wall clock and advances by exactly the
 *              frame, and the ring of the hand-over keeps the three last fixed states of a figure with their time
 * @description PLAN_ASE_TICK T.4 points 3 and 4 and T.5 points 1 and 2: the host stamps every hand-over with the
 *              simulated time of its state, the hand-over keeps the three last fixed states per figure
 *              (FigureStepRing), and the main thread draws at the time of a clock of its own (FigureDrawClock)
 *              that advances per frame by exactly the frame time and gives up only the seconds the account's net
 *              dropped (godot_figure_step.hpp). Held here: the clock is free of the frame rate, a frame of no length
 *              or one not measured moves nothing, a dropped sum is given up once, the ring keeps three states and a
 *              state of the same time replaces the newest, a host booted anew starts the ring anew, and a draw time
 *              past the newest state holds there and says so, the hold AC-AVT-ADP-GODOT-0009 counts. The frames,
 *              the dropped seconds and the places are numbers of the test, on purpose: frames of 120 Hz, 10 Hz and
 *              2 Hz around the fixed step of Dynamics and a walk of a metre per step, never a value of the adapter.
 *              ONE TARGET, ONE SOURCE (tests/CMakeLists.txt): the cases of the drawn figure stand in
 *              test_godot_figure_step.cpp, the unit of the target ase-adp-godot-step-test, which includes this
 *              header; this one holds the clock and the ring the drawing reads.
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

#include <ase/adp/godot/godot_figure_step.hpp>

#include <limits>

namespace {

constexpr double kClockStep = 1.0 / 30.0;     // one fixed step of Dynamics
constexpr double kClockFrame = 1.0 / 120.0;   // a frame of 120 Hz
constexpr double kClockSlowFrame = 0.1;       // a frame of 10 Hz, three fixed steps
constexpr double kClockHitchFrame = 0.5;      // s - a frame of a hitching window run, fifteen fixed steps
constexpr double kClockDroppedS = 0.25;       // s - seconds the account's net dropped in that frame
constexpr double kClockWalk = 1.0;            // m - the walk between two states
constexpr int kClockPushedSteps = 5;          // fixed steps handed in a row, more than the ring keeps
constexpr double kClockEpsilon = 1.0e-12;     // a share the clock may stray by double rounding

}  // namespace

using ase::adp::godot::figure_draw_clock_advance;
using ase::adp::godot::figure_draw_clock_drop;
using ase::adp::godot::figure_draw_clock_start;
using ase::adp::godot::figure_draw_time;
using ase::adp::godot::figure_ring_drawn;
using ase::adp::godot::figure_ring_push;
using ase::adp::godot::FigureDrawClock;
using ase::adp::godot::FigureStepRing;
using ase::adp::godot::kFigureStepKept;

TEST_CASE("usecase:101588: the draw clock stands two steps behind the wall clock and advances by exactly the frame") {
    // RED-WHEN: the draw clock follows the newest state instead of the frame (the hand-over of before, without a
    // simulated time), or takes a share of the frame: its advance then differs from the frame time, two half frames
    // advance it otherwise than one whole frame, and the drawn figure walks at a pace the frame rate sets
    FigureDrawClock clock;
    figure_draw_clock_advance(clock, kClockFrame);  // a clock not started moves nothing
    CHECK_FALSE(clock.started);
    figure_draw_clock_start(clock, 1.0);
    CHECK(figure_draw_time(clock) == doctest::Approx(1.0 - 2.0 * kClockStep).epsilon(kClockEpsilon));
    FigureDrawClock whole = clock;
    FigureDrawClock halves = clock;
    figure_draw_clock_advance(whole, kClockSlowFrame);
    figure_draw_clock_advance(halves, kClockSlowFrame / 2.0);
    figure_draw_clock_advance(halves, kClockSlowFrame / 2.0);
    CHECK(figure_draw_time(halves) == doctest::Approx(figure_draw_time(whole)).epsilon(kClockEpsilon));
    CHECK(figure_draw_time(whole) - figure_draw_time(clock) == doctest::Approx(kClockSlowFrame).epsilon(kClockEpsilon));
    // a frame of no length, or one not measured, moves nothing
    const double before = figure_draw_time(whole);
    figure_draw_clock_advance(whole, 0.0);
    figure_draw_clock_advance(whole, std::numeric_limits<double>::quiet_NaN());
    CHECK(figure_draw_time(whole) == before);
}

TEST_CASE("usecase:101588: the draw clock gives up only the seconds the account's net dropped, each once") {
    // RED-WHEN: figure_draw_clock_drop takes the whole dropped sum at every call: the clock then falls behind by the
    // same seconds again in every frame after one drop, and the figure is drawn ever further behind its states
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    figure_draw_clock_advance(clock, kClockHitchFrame);
    figure_draw_clock_drop(clock, kClockDroppedS);
    CHECK(clock.wall_s == doctest::Approx(kClockHitchFrame - kClockDroppedS));
    figure_draw_clock_drop(clock, kClockDroppedS);  // the same sum read again: nothing more is given up
    CHECK(clock.wall_s == doctest::Approx(kClockHitchFrame - kClockDroppedS));
    figure_draw_clock_drop(clock, 0.0);  // a smaller sum never gives time back
    CHECK(clock.wall_s == doctest::Approx(kClockHitchFrame - kClockDroppedS));
}

TEST_CASE("usecase:101588: the ring keeps the three last states, a state of the same time replaces, an earlier one starts anew") {
    // RED-WHEN: figure_ring_push appends a state of the newest time again: a pass without a fixed step then pushes a
    // state out, and the ring spans less than the two steps the draw clock stands behind
    FigureStepRing ring;
    for (int step = 0; step < kClockPushedSteps; ++step) {
        figure_ring_push(ring, step * kClockStep, step * kClockWalk, 0.0, 0.0);
    }
    CHECK(ring.kept == kFigureStepKept);
    CHECK(ring.states[0].sim_s == doctest::Approx(2.0 * kClockStep));
    CHECK(ring.states[kFigureStepKept - 1u].sim_s == doctest::Approx(4.0 * kClockStep));
    figure_ring_push(ring, 4.0 * kClockStep, 5.0 * kClockWalk, 0.0, 0.0);
    CHECK(ring.kept == kFigureStepKept);
    CHECK(ring.states[0].sim_s == doctest::Approx(2.0 * kClockStep));
    CHECK(ring.states[kFigureStepKept - 1u].x == doctest::Approx(5.0 * kClockWalk));
    figure_ring_push(ring, 0.0, kClockWalk, 0.0, 0.0);  // a host booted anew: its time starts before the newest
    CHECK(ring.kept == 1u);
    CHECK(ring.states[0].x == doctest::Approx(kClockWalk));
}

TEST_CASE("usecase:101588: a draw time past the newest state holds there and says so") {
    // RED-WHEN: figure_ring_drawn extrapolates past the newest state, or answers true there: the hold the criterion
    // AC-AVT-ADP-GODOT-0009 counts is then hidden, and the figure runs ahead of every state the host computed
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 0.0, 0.0, 0.0);
    figure_ring_push(ring, kClockStep, kClockWalk, 0.0, 0.0);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    CHECK(figure_ring_drawn(ring, 0.5 * kClockStep, x, y, z));
    CHECK(x == doctest::Approx(0.5 * kClockWalk));
    CHECK_FALSE(figure_ring_drawn(ring, kClockStep, x, y, z));
    CHECK(x == doctest::Approx(kClockWalk));
    CHECK_FALSE(figure_ring_drawn(ring, 2.0 * kClockStep, x, y, z));
    CHECK(x == doctest::Approx(kClockWalk));
}
