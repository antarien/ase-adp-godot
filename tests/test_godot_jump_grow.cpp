/**
 * ASE GODOT ADAPTER TESTS - THE HEIGHT JUMP AND THE WINTER JUMP
 *
 * @file        test_godot_jump_grow.cpp
 * @design      DSGN_066
 * @brief       Pins the next write of a height jump and the target of the winter leg of a stage jump
 * @description Host test ase-adp-godot-jumpgrow-test. height_jump_step and winter_leg_step
 *              (godot_vivarium_jump_grow_pure.cpp) are the decisions VivariumView::ask_jump and ::follow_debug take for
 *              the debug buttons of the picture points of the birch run (operator order 2026-12-09 14:16, register
 *              F1958): a height jump lands on the game hour ase-phytomer answered for its picture height and searches
 *              on one game day while no answer stands; the winter leg goes to the first LUNBREX of GLACIX that
 *              ase-calendar's season records carry. The views are laid by hand as the forecast record and the clock
 *              record carry them; their numbers are the test's own on purpose, as in the unit tests of the drawn
 *              figure. The acceptance scenario of the same picture points on the host is birch_stage_windows
 *              (AC-AVT-ADP-GODOT-0015, test_godot_acceptance_world.hpp); this test pins the view's buttons only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @register    F1958
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/jump/godot_vivarium_jump_grow_pure.hpp>
#include <ase/adp/godot/jump/types.hpp>

#include <cmath>

namespace ase::adp::godot {

namespace {

// The hops a stage jump searches on (debug.stage_hops of vivarium_start.json).
constexpr uint32_t max_hops = 8u;

VivariumPictureView picture_with(double young_at_h, double half_at_h) {
    VivariumPictureView picture;
    picture.shoot_m = 0.5;
    picture.young_at_h = young_at_h;
    picture.half_at_h = half_at_h;
    return picture;
}

// A clock record as ase-calendar files it: four season codes 0..3 in the order GLACIX, SALTATRIX, IGNIX, HALITRIX,
// and the first LUNBREX of each season.
VivariumClockView clock_in(double season, double year, double month) {
    VivariumClockView clock;
    clock.known = true;
    clock.date_known = true;
    clock.season_codes_known = true;
    clock.day_known = true;
    clock.seasons_known = true;
    clock.season_glacix = 0.0;
    clock.season_saltatrix = 1.0;
    clock.season_ignix = 2.0;
    clock.season_halitrix = 3.0;
    clock.season_start_lun = {10.0, 1.0, 4.0, 7.0};
    clock.season = season;
    clock.year = year;
    clock.month = month;
    return clock;
}

}  // namespace

TEST_CASE("a height jump seeks the answered hour of its picture point, searches on without one, and stands on it") {
    const VivariumPictureView picture = picture_with(1200.0, std::nan(""));

    // The young point is answered: the clock is written to its hour.
    const HeightJumpStep young = height_jump_step(picture, GODOT_KEY_YOUNG_AT_H, false, false, 0u, max_hops);
    CHECK(young.keyed);
    CHECK(young.seek);
    CHECK_FALSE(young.hop);
    CHECK(young.due_h == doctest::Approx(1200.0));

    // The landing on that hour stands.
    const HeightJumpStep landed = height_jump_step(picture, GODOT_KEY_YOUNG_AT_H, false, true, 0u, max_hops);
    CHECK(landed.reached);

    // The half point is not answered yet: one game day on, until the hops are spent.
    const HeightJumpStep half = height_jump_step(picture, GODOT_KEY_HALF_AT_H, false, false, 0u, max_hops);
    CHECK(half.hop);
    CHECK_FALSE(half.seek);
    const HeightJumpStep spent = height_jump_step(picture, GODOT_KEY_HALF_AT_H, false, false, max_hops, max_hops);
    CHECK_FALSE(spent.hop);
    CHECK_FALSE(spent.reached);

    // 0 says the stem stands there already; a negative answer names growing days lacked; a dead stand grows no more.
    CHECK(height_jump_step(picture_with(0.0, 0.0), GODOT_KEY_HALF_AT_H, false, false, 0u, max_hops).reached);
    CHECK(height_jump_step(picture_with(-3.0, -3.0), GODOT_KEY_YOUNG_AT_H, false, false, 0u, max_hops).short_of);
    CHECK(height_jump_step(picture, GODOT_KEY_YOUNG_AT_H, true, false, 0u, max_hops).dead);

    // A key of no picture point has no answer.
    const HeightJumpStep unknown = height_jump_step(picture, GODOT_KEY_SHOOT_M, false, false, 0u, max_hops);
    CHECK_FALSE(unknown.keyed);
    CHECK_FALSE(unknown.seek);
}

TEST_CASE("the winter leg goes to the first LUNBREX of GLACIX, this VECTUM or the next, and stands in GLACIX") {
    // In IGNIX of VECTUM 5, LUNBREX 5: GLACIX begins in LUNBREX 10 of the same VECTUM.
    const WinterLegStep ahead = winter_leg_step(clock_in(2.0, 5.0, 5.0));
    CHECK(ahead.known);
    CHECK_FALSE(ahead.standing);
    CHECK(ahead.year == doctest::Approx(5.0));
    CHECK(ahead.month == doctest::Approx(10.0));

    // In HALITRIX of LUNBREX 11: the start of GLACIX lies behind in this VECTUM, so the leg goes to the next one.
    const WinterLegStep next = winter_leg_step(clock_in(3.0, 5.0, 11.0));
    CHECK(next.year == doctest::Approx(6.0));
    CHECK(next.month == doctest::Approx(10.0));

    // In GLACIX the clock stands already.
    CHECK(winter_leg_step(clock_in(0.0, 5.0, 11.0)).standing);

    // Without the season records the leg is not known.
    VivariumClockView blind = clock_in(2.0, 5.0, 5.0);
    blind.seasons_known = false;
    blind.season_start_lun.clear();
    CHECK_FALSE(winter_leg_step(blind).known);
}

}  // namespace ase::adp::godot
