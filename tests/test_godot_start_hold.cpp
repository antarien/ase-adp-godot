/**
 * ASE ADAPTER TESTS - THE STEP THAT HOLDS THE START SCREEN
 *
 * @file        test_godot_start_hold.cpp
 * @design      DSGN_066
 * @brief       Pins the one order in which the steps of the initialisation hold the start screen
 * @description B0357, PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.9: the start screen holds until the figure file is
 *              loaded, and its log line names the step that holds it (held_by=). start_hold_step chooses that
 *              step for the log, the word of the bar and the hold itself (godot_vivarium_clock.cpp), so this
 *              test pins the order of the bar: patches, brooks, ground, scene, sky_clock, figure, physics, units,
 *              jump, render. Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-21
 * @modified    2026-12-11
 * @version     00.00.26.00028 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_start_hold.hpp>

#include <string>

using namespace ase::adp::godot;

namespace {

// a reading in which every step stands done: no figure loads, no jump runs
StartHoldReading all_done() {
    StartHoldReading reading;
    reading.patches_announced = true;
    reading.brooks_carried = true;
    reading.ground_laid = true;
    reading.scene_built = true;
    reading.sky_and_clock = true;
    reading.figures_standing = true;
    reading.units_ready = true;
    return reading;
}

}  // namespace

TEST_CASE("B0357: a fresh boot is held by the patches, a finished one by the quiet frames alone") {
    CHECK(start_hold_step(StartHoldReading{}) == GODOT_HOLD_PATCHES);
    CHECK(start_hold_step(all_done()) == GODOT_HOLD_RENDER);
}

TEST_CASE("B0357: each step holds the screen in the order of the bar") {
    StartHoldReading reading = all_done();
    reading.jumping = true;
    CHECK(start_hold_step(reading) == GODOT_HOLD_JUMP);
    reading.units_ready = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_UNITS);  // a unit still loading holds before the jump
    reading.figures_standing = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_PHYSICS);  // a figure over unanswered ground holds before the jump
    reading.figure_loading = true;
    CHECK(start_hold_step(reading) == GODOT_HOLD_FIGURE);  // the figure file holds before the jump
    reading.sky_and_clock = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_SKY_CLOCK);
    reading.scene_built = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_SCENE);
    reading.ground_laid = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_GROUND);  // the ground holds before the scene
    reading.brooks_carried = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_BROOKS);
    reading.patches_announced = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_PATCHES);
}

TEST_CASE("B0357: the figure file alone holds a screen whose every other step stands") {
    StartHoldReading reading = all_done();
    reading.figure_loading = true;
    CHECK(start_hold_step(reading) == GODOT_HOLD_FIGURE);
    reading.figure_loading = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_RENDER);
}

TEST_CASE("Phase 11: a figure the physics does not hold on its ground holds a screen whose every other step stands") {
    // RED when: the screen lifts while a figure stands over ground ase-physics has not answered - a player or an
    // AI/PC would start the simulation over a height nobody measured.
    StartHoldReading reading = all_done();
    reading.figures_standing = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_PHYSICS);
    reading.figures_standing = true;
    CHECK(start_hold_step(reading) == GODOT_HOLD_RENDER);
}

TEST_CASE("AC-AVT-ADP-GODOT-0023: a unit that has not ended its first load holds a screen whose every other step stands") {
    // RED when: the screen lifts while a loaded unit still loads or warms up - its cost would fall into the game.
    StartHoldReading reading = all_done();
    reading.units_ready = false;
    CHECK(start_hold_step(reading) == GODOT_HOLD_UNITS);
    reading.units_ready = true;
    CHECK(start_hold_step(reading) == GODOT_HOLD_RENDER);
}

TEST_CASE("AC-AVT-0007: a boot whose parts all stand passes every boot step in turn, each for its floor") {
    // RED when: the screen jumps over a step whose part already stood (VM100 20261202-085632: patches straight to
    // ground, brooks_ms=0), shows the jump step on a boot, or leaves a step before it stood GODOT_HOLD_STEP_FLOOR_MS.
    const StartHoldReading done = all_done();
    CHECK(start_hold_shown(GODOT_HOLD_STEPS, 0u, done) == GODOT_HOLD_PATCHES);
    const uint8_t boot[] = {GODOT_HOLD_PATCHES, GODOT_HOLD_BROOKS,  GODOT_HOLD_GROUND,  GODOT_HOLD_SCENE,
                            GODOT_HOLD_SKY_CLOCK, GODOT_HOLD_FIGURE, GODOT_HOLD_PHYSICS, GODOT_HOLD_UNITS,
                            GODOT_HOLD_RENDER};
    uint8_t shown = GODOT_HOLD_PATCHES;
    for (uint8_t at = 1u; at < sizeof(boot); ++at) {
        CHECK(start_hold_shown(shown, GODOT_HOLD_STEP_FLOOR_MS - 1u, done) == shown);  // under the floor it stays
        shown = start_hold_shown(shown, GODOT_HOLD_STEP_FLOOR_MS, done);
        CHECK(shown == boot[at]);
    }
    CHECK(start_hold_shown(GODOT_HOLD_RENDER, GODOT_HOLD_STEP_FLOOR_MS, done) == GODOT_HOLD_RENDER);
}

TEST_CASE("AC-AVT-0007: a missing part holds the screen at once, and a running jump is passed") {
    // RED when: the walk through the steps names a later step while an earlier part is missing, or a time jump
    // passes its jump step without holding on it.
    StartHoldReading reading = all_done();
    reading.brooks_carried = false;
    CHECK(start_hold_shown(GODOT_HOLD_SCENE, 0u, reading) == GODOT_HOLD_BROOKS);  // fallen back: shown at once
    CHECK(start_hold_shown(GODOT_HOLD_BROOKS, GODOT_HOLD_STEP_FLOOR_MS, reading) == GODOT_HOLD_BROOKS);
    reading = all_done();
    reading.jumping = true;
    CHECK(start_hold_shown(GODOT_HOLD_UNITS, GODOT_HOLD_STEP_FLOOR_MS, reading) == GODOT_HOLD_JUMP);
    CHECK(start_hold_shown(GODOT_HOLD_JUMP, GODOT_HOLD_STEP_FLOOR_MS, reading) == GODOT_HOLD_JUMP);
    reading.jumping = false;
    CHECK(start_hold_shown(GODOT_HOLD_JUMP, GODOT_HOLD_STEP_FLOOR_MS, reading) == GODOT_HOLD_RENDER);
}

TEST_CASE("B0357: the log names every step with the word of held_by=") {
    CHECK(std::string(start_hold_name(GODOT_HOLD_PATCHES)) == "patches");
    CHECK(std::string(start_hold_name(GODOT_HOLD_BROOKS)) == "brooks");
    CHECK(std::string(start_hold_name(GODOT_HOLD_GROUND)) == "ground");
    CHECK(std::string(start_hold_name(GODOT_HOLD_SCENE)) == "scene");
    CHECK(std::string(start_hold_name(GODOT_HOLD_SKY_CLOCK)) == "sky_clock");
    CHECK(std::string(start_hold_name(GODOT_HOLD_FIGURE)) == "figure");
    CHECK(std::string(start_hold_name(GODOT_HOLD_PHYSICS)) == "physics");
    CHECK(std::string(start_hold_name(GODOT_HOLD_UNITS)) == "units");
    CHECK(std::string(start_hold_name(GODOT_HOLD_JUMP)) == "jump");
    CHECK(std::string(start_hold_name(GODOT_HOLD_RENDER)) == "render");
    // a value beyond the steps names the last one, never an address past the table
    CHECK(std::string(start_hold_name(GODOT_HOLD_STEPS)) == "render");
}
