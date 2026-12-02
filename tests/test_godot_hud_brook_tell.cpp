/**
 * ASE ADAPTER TESTS - THE BROOK LINE TOLD BY ITS CAUSE
 *
 * @file        test_godot_hud_brook_tell.cpp
 * @design      DSGN_067
 * @brief       Pins that the brook line is told when its cause key comes, changes or goes, never per camera frame
 * @description Host test ase-adp-godot-brooktell-test. brook_tell and brook_tell_end (godot_hud_sign_brook_tell.cpp),
 *              the part of VivariumView's brook line without a Godot type (PLAN_ASE_VIVARIUM_PHASE_13_LOG): the view
 *              told the whole account whenever its text changed, and the eye's place and the placed points in it
 *              changed with every frame the camera moved (2622 lines in the window walk of 2026-12-02 09:55). At
 *              entry the account is told whole, frames under the same key tell nothing and are counted with their
 *              accounts, a new key tells the new account with the run of the key before and its last account whole,
 *              and the end tells the run once and starts over. The keys and accounts are texts of the test, on
 *              purpose, never a value of the adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-02
 * @modified    2026-12-02
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_sign_brook_tell.hpp>

#include <string>

namespace ase::adp::godot {

TEST_CASE("brook_tell: the account is told at entry, counted under its key, told again with the run at a change") {
    BrookTold told;
    std::string line;

    // Entry: the first account is told whole
    REQUIRE(brook_tell(told, "stations=4 on=water", "hud brook line stations=4 at=1,2,3", line));
    CHECK(line == "hud brook line stations=4 at=1,2,3");

    // Repeat: the camera moves, the key stands - nothing is told, frames and accounts are counted
    line.clear();
    CHECK_FALSE(brook_tell(told, "stations=4 on=water", "hud brook line stations=4 at=1,2,4", line));
    CHECK_FALSE(brook_tell(told, "stations=4 on=water", "hud brook line stations=4 at=1,2,5", line));
    CHECK_FALSE(brook_tell(told, "stations=4 on=water", "hud brook line stations=4 at=1,2,5", line));
    CHECK(line.empty());
    CHECK(told.frames == 4u);
    CHECK(told.cases == 3u);
    CHECK(told.last == "hud brook line stations=4 at=1,2,5");

    // Change: the bank hides the water - the new account whole, the run of the key before with its last account
    REQUIRE(brook_tell(told, "stations=0 on=bed", "hud brook line stations=0 at=1,2,6", line));
    CHECK(line == "hud brook line stations=0 at=1,2,6 | before: stations=4 on=water, held 4 frame(s), 3 account(s), "
                  "last: hud brook line stations=4 at=1,2,5");
    CHECK(told.frames == 1u);
    CHECK(told.cases == 1u);
}

TEST_CASE("brook_tell_end: the brook's going tells its run once, a second end and an empty run tell nothing") {
    BrookTold told;
    std::string line;
    CHECK_FALSE(brook_tell_end(told, line));

    REQUIRE(brook_tell(told, "stations=2 on=water", "hud brook line stations=2 at=0,0,0", line));
    CHECK_FALSE(brook_tell(told, "stations=2 on=water", "hud brook line stations=2 at=0,0,1", line));
    REQUIRE(brook_tell_end(told, line));
    CHECK(line == "hud brook line ended: stations=2 on=water, held 2 frame(s), 2 account(s), "
                  "last: hud brook line stations=2 at=0,0,1");
    CHECK(told.key.empty());
    CHECK_FALSE(brook_tell_end(told, line));

    // A brook that comes again is entered whole
    REQUIRE(brook_tell(told, "stations=2 on=water", "hud brook line stations=2 at=0,0,2", line));
    CHECK(line == "hud brook line stations=2 at=0,0,2");
}

}  // namespace ase::adp::godot
