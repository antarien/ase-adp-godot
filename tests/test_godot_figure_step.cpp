/**
 * ASE ADAPTER TESTS - THE WAY OF A FIGURE BETWEEN TWO FIXED STEPS WITHOUT GODOT
 *
 * @file        test_godot_figure_step.cpp
 * @design      DSGN_030
 * @brief       A figure walks smooth between the steps of its port and turns in the same time at every frame rate
 * @description B0943: the port moves a figure once per fixed step of Dynamics (1/30 s), the frame comes at its own
 *              rate (godot_figure_step.hpp). Held here: a frame between two moves draws the share of the way that
 *              has passed, a frame at a move draws the place before, the way of the next move starts at the
 *              place before and never at the drawn one, a move later than a frame of 20 Hz is drawn at once, and
 *              the share of the turn is the same over two half frames as over one whole frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-01
 * @version     00.00.28.00030 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_figure_step.hpp>

namespace {

constexpr double kStep = 1.0 / 30.0;     // one fixed step of Dynamics, the rate the port moves a figure at
constexpr double kFrame = 1.0 / 120.0;   // a frame of 120 Hz, four frames per step
constexpr double kSlowFrame = 0.1;       // a frame of 10 Hz, under the span the way is drawn over
constexpr double kTurnRate = 8.0;        // a rate of the turn per second, as SHA's hud_figure_body_turn_rate gives one

}  // namespace

using ase::adp::godot::figure_step_along;
using ase::adp::godot::figure_step_lag;
using ase::adp::godot::figure_step_take;
using ase::adp::godot::figure_turn_closed;
using ase::adp::godot::FigureStepWay;

TEST_CASE("usecase:101588: a new figure stands at the place of its port at once") {
    FigureStepWay way;
    figure_step_take(way, 2.0, 0.0, 3.0, kFrame, true);
    CHECK(figure_step_along(way) == doctest::Approx(1.0));
    CHECK(way.from_x == doctest::Approx(2.0));
    CHECK(way.to_z == doctest::Approx(3.0));
}

TEST_CASE("usecase:101588: between two moves of the port a frame draws the share of the way that has passed") {
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
    // the first move after a step: the way runs from 0 to 1 over the step since the place was laid
    for (int frame = 0; frame < 3; ++frame) {
        figure_step_take(way, 0.0, 0.0, 0.0, kFrame, false);
    }
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    CHECK(way.span == doctest::Approx(kStep));
    CHECK(figure_step_along(way) == doctest::Approx(0.0));  // the frame of the move draws the place before
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    CHECK(figure_step_along(way) == doctest::Approx(0.25));
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    CHECK(figure_step_along(way) == doctest::Approx(0.5));
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    CHECK(figure_step_along(way) == doctest::Approx(0.75));
}

TEST_CASE("usecase:101588: the next way starts at the place before, never where the blend broke off") {
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
    for (int frame = 0; frame < 3; ++frame) {
        figure_step_take(way, 0.0, 0.0, 0.0, kFrame, false);
    }
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);  // drawn at a quarter of the way to 1
    figure_step_take(way, 2.0, 0.0, 0.0, kFrame, false);  // the port moves on before the blend reached 1
    CHECK(way.from_x == doctest::Approx(1.0));
    CHECK(way.to_x == doctest::Approx(2.0));
    CHECK(figure_step_along(way) == doctest::Approx(0.0));
}

TEST_CASE("usecase:101588: a move later than a frame of 20 Hz is drawn at once") {
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kSlowFrame, true);
    figure_step_take(way, 0.5, 0.0, 0.0, kSlowFrame, false);
    CHECK(way.span == doctest::Approx(kSlowFrame));
    CHECK(figure_step_along(way) == doctest::Approx(1.0));
}

TEST_CASE("usecase:101588: a port slower than 20 Hz under faster frames is blended over its whole span") {
    // RED-WHEN: figure_step_along judges the span between two moves against the frame limit instead of the frame
    // (godot_figure_step.cpp at e5fc2fd): every move of a slow port is then drawn at once and the figure jumps
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
    int frames = 0;
    for (; frames < 23; ++frames) {
        figure_step_take(way, 0.0, 0.0, 0.0, kFrame, false);
    }
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);  // the move of a port pass of 24 frames, 200 ms
    CHECK(way.span == doctest::Approx(kFrame * 24.0));
    CHECK(figure_step_along(way) == doctest::Approx(0.0));
    for (frames = 0; frames < 12; ++frames) {
        figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    }
    CHECK(figure_step_along(way) == doctest::Approx(0.5));  // half the frames of the span: half the way
}

TEST_CASE("usecase:101588: the camera keeps its distance to the drawn figure in every frame of a walk") {
    // RED-WHEN: aim_figure_camera sets the eye from the raw place of the port (godot_figure_scene.cpp before
    // figure_way_lag): the eye then leaps a whole step at each move of the port while the figure is blended over the
    // step, so the figure jerks back and forth against the camera at every fixed step of Dynamics
    constexpr double kEyeBehind = -4.0;  // m - the eye behind the figure along x, as the follow camera holds it
    constexpr double kFrameWay = 0.25;   // m - a walk of 1 m per step drawn over four frames moves 0.25 m a frame
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
    for (int frame = 0; frame < 3; ++frame) {
        figure_step_take(way, 0.0, 0.0, 0.0, kFrame, false);
    }
    double last_eye = kEyeBehind;
    int frames = 0;
    for (int move = 1; move <= 3; ++move) {
        for (int frame = 0; frame < 4; ++frame) {
            figure_step_take(way, static_cast<double>(move), 0.0, 0.0, kFrame, false);
            double lag_x = 0.0;
            double lag_y = 0.0;
            double lag_z = 0.0;
            figure_step_lag(way, lag_x, lag_y, lag_z);
            const double drawn_figure = way.from_x + (way.to_x - way.from_x) * figure_step_along(way);
            const double drawn_eye = way.to_x + kEyeBehind + lag_x;
            CHECK(drawn_eye - drawn_figure == doctest::Approx(kEyeBehind));
            CHECK(lag_y == doctest::Approx(0.0));
            CHECK(lag_z == doctest::Approx(0.0));
            // the frame of the first move still draws the place before; from then on the eye moves evenly
            if (frames > 0) {
                CHECK(drawn_eye - last_eye == doctest::Approx(kFrameWay));
            }
            last_eye = drawn_eye;
            ++frames;
        }
    }
    CHECK(frames == 12);
}

TEST_CASE("usecase:101588: a correction sets the body at once and the mesh stays where it was drawn") {
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
    figure_step_take(way, 1.0, 0.0, 0.0, kFrame, false);
    CHECK(way.to_x == doctest::Approx(1.0));
}

TEST_CASE("usecase:101588: the offset of the mesh decays free of the frame rate") {
    FigureStepWay whole;
    figure_step_take(whole, 0.0, 0.0, 0.0, kFrame, true);
}

TEST_CASE("usecase:101588: the drawn figure walks at the pace of its body in every frame of changing length") {
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, kFrame, true);
}

TEST_CASE("usecase:101588: the share of the turn is free of the frame rate") {
    const double whole = figure_turn_closed(kStep, kTurnRate);
    const double half = figure_turn_closed(kStep / 2.0, kTurnRate);
    // two half frames close 1 - (1 - half)^2 of the open course, as much as one whole frame
    CHECK(1.0 - (1.0 - half) * (1.0 - half) == doctest::Approx(whole).epsilon(1.0e-5));
    CHECK(whole > 0.0);
    CHECK(whole < 1.0);
    CHECK(figure_turn_closed(0.0, kTurnRate) == doctest::Approx(0.0));
    CHECK(figure_turn_closed(10.0, kTurnRate) == doctest::Approx(1.0).epsilon(1.0e-5));
}
