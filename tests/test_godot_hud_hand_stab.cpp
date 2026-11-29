/**
 * ASE ADAPTER TESTS - ONE FINGER POINT, ONE GROUND
 *
 * @file        test_godot_hud_hand_stab.cpp
 * @design      DSGN_067
 * @brief       Pins that ten lowers at one finger point under one camera act on one ground
 * @description stab_hold, the part of VivariumHandBridge::stab without a Godot type (toUZ, m.html 383): the terrain
 *              pick takes the sample projected nearest with the heights after the last stab, so under the camera's
 *              low look a lowered sample slides down the screen and another one becomes nearest (run
 *              20261124-163113-h3-pit: ten taps at 359,700 lowered z 20.38, 16.0, 20.12 and 18.62; register B0941).
 *              The first lower or raise holds the ground it acted on and the next ones at the same place act on it
 *              again, whatever the pick names. A tap of another verb keeps nothing and changes nothing; another place
 *              takes the ground the pick names and holds that one. The grounds the pick names here are numbers of the
 *              test, on purpose: quarters and halves a float holds exactly, so a held ground compares equal.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B0941
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_hud_stab_pure.hpp>

namespace ase::adp::godot {

namespace {

// the ground the pick names at the k-th stab: the lowered samples slide, so each stab names another one
float picked_x(int k) {
    return 16.0f + 0.25f * static_cast<float>(k);
}

float picked_z(int k) {
    return 20.5f - 0.5f * static_cast<float>(k);
}

}  // namespace

TEST_CASE("ten lowers at one finger point under one camera act on the ground of the first") {
    StabHold hold;
    for (int k = 0; k < 10; ++k) {
        float x = picked_x(k);
        float z = picked_z(k);
        stab_hold(hold, true, k > 0, x, z);
        CHECK(x == picked_x(0));
        CHECK(z == picked_z(0));
    }
}

TEST_CASE("the first lower acts on the picked ground even where the place names the last one") {
    StabHold hold;
    float x = picked_x(2);
    float z = picked_z(2);
    stab_hold(hold, true, true, x, z);
    CHECK(x == picked_x(2));
    CHECK(z == picked_z(2));
}

TEST_CASE("a tap of another verb keeps nothing and changes nothing") {
    StabHold hold;
    float x = picked_x(0);
    float z = picked_z(0);
    stab_hold(hold, false, false, x, z);
    CHECK(x == picked_x(0));
    CHECK(z == picked_z(0));
    CHECK_FALSE(hold.stabbed);
    float next_x = picked_x(3);
    float next_z = picked_z(3);
    stab_hold(hold, true, true, next_x, next_z);
    CHECK(next_x == picked_x(3));
    CHECK(next_z == picked_z(3));
}

TEST_CASE("another place takes the ground the pick names and holds that one") {
    StabHold hold;
    float x = picked_x(0);
    float z = picked_z(0);
    stab_hold(hold, true, false, x, z);
    float other_x = picked_x(4);
    float other_z = picked_z(4);
    stab_hold(hold, true, false, other_x, other_z);
    CHECK(other_x == picked_x(4));
    CHECK(other_z == picked_z(4));
    float again_x = picked_x(7);
    float again_z = picked_z(7);
    stab_hold(hold, true, true, again_x, again_z);
    CHECK(again_x == picked_x(4));
    CHECK(again_z == picked_z(4));
}

}  // namespace ase::adp::godot
