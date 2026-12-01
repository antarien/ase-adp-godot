/**
 * ASE ADAPTER TESTS - THE GOAL OVER THE ACTIVITY BARS WITHOUT GODOT
 *
 * @file        test_godot_hud_activity_goal.cpp
 * @design      DSGN_074
 * @brief       Pins the goal picked, the strip share, the fullness, the record height and the record's gold
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7: the goal shown is the entry of the first lit action with a limit;
 *              the strip's share is tuc over tuc_max, 0 to 1, and it is full once ase-skill says no practice is left;
 *              the record line stands where a slice of slc_best would end, by the unit of the action's measure and
 *              never over the tallest bar; it turns gold for its time when slc_best of the same entry rises, and the
 *              first sight of an entry is no record. The real bonuses of EXT.4 item 3 stand in the plan's order, each
 *              only while the field its owner laid says so, and a field that is no number names none. The unit knows no action code: the domain of a code is data
 *              (hud.bars), so the codes here are numbers no BDI_CONST_ACTION_* carries, on purpose, as the activity
 *              bars test does; the layout and the seconds are numbers of the test, never a value of the adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_activity_goal.hpp>

#include <cstdint>
#include <limits>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kFirst = 901u;   // an action code no BDI_CONST_ACTION_* carries
constexpr uint32_t kSecond = 902u;  // a second one

ActivityGoal goal_of(uint32_t action, double tuc, double tuc_max, double tuc_left, double best) {
    ActivityGoal goal;
    goal.action = action;
    goal.tuc = tuc;
    goal.tuc_max = tuc_max;
    goal.tuc_left = tuc_left;
    goal.slc_best = best;
    return goal;
}

ActivityBarsLayout row_of() {
    ActivityBarsLayout row;
    row.base = 100.0;
    row.h = 40.0;
    row.unit = 4.0;     // one unit 4 high
    row.unit_m3 = 80.0;  // one cubic metre 80 high
    return row;
}

}  // namespace

TEST_CASE("activity goal: the first lit action with a limit is shown, none without a lit one") {
    const std::vector<ActivityGoal> goals = {goal_of(kFirst, 10.0, 0.0, 0.0, 0.0),
                                             goal_of(kSecond, 30.0, 171.0, 141.0, 2.0)};
    ActivityGoal picked;
    CHECK_FALSE(activity_goal_pick(goals, {}, picked));
    CHECK_FALSE(activity_goal_pick(goals, {kFirst}, picked));  // its entry has no limit yet
    REQUIRE(activity_goal_pick(goals, {kFirst, kSecond}, picked));
    CHECK(picked.action == kSecond);
}

TEST_CASE("activity goal: the strip runs from TUC to maxTUC and is full when no practice is left") {
    ActivityGoalShow show;
    activity_goal_show(goal_of(kFirst, 57.0, 171.0, 114.0, 0.0), row_of(), false, show);
    CHECK(show.share == doctest::Approx(57.0 / 171.0));
    CHECK_FALSE(show.full);
    CHECK(show.left == doctest::Approx(114.0));
    CHECK_FALSE(show.best);
    activity_goal_show(goal_of(kFirst, 190.0, 171.0, 0.0, 0.0), row_of(), false, show);
    CHECK(show.share == doctest::Approx(1.0));  // never over the end
    CHECK(show.full);
}

TEST_CASE("activity goal: the record line stands where a slice of the best would end") {
    ActivityGoalShow show;
    activity_goal_show(goal_of(kFirst, 1.0, 171.0, 170.0, 3.0), row_of(), false, show);
    CHECK(show.best);
    CHECK(show.best_y == doctest::Approx(88.0));  // 3 units of 4 under a foot at 100
    activity_goal_show(goal_of(kFirst, 1.0, 171.0, 170.0, 0.25), row_of(), true, show);
    CHECK(show.best_y == doctest::Approx(80.0));  // a quarter cubic metre of 80
    activity_goal_show(goal_of(kFirst, 1.0, 171.0, 170.0, 50.0), row_of(), false, show);
    CHECK(show.best_y == doctest::Approx(60.0));  // never over the tallest bar
}

TEST_CASE("activity goal: the gain is the practice so far, said once there is practice") {
    ActivityGoal goal = goal_of(kFirst, 1.0, 171.0, 170.0, 0.0);
    CHECK(activity_goal_gain(goal) == doctest::Approx(1.0));  // TUL becomes max(TUL, TUC) at the stop: the TUC
    goal.tuc = 0.0;
    CHECK(activity_goal_gain(goal) == doctest::Approx(0.0));  // no practice yet: nothing to say
    goal.tuc = -3.0;
    CHECK(activity_goal_gain(goal) == doctest::Approx(0.0));  // below nothing says nothing
}

TEST_CASE("activity goal: the day streak is said from its floor on, as whole days") {
    ActivityGoal goal = goal_of(kFirst, 1.0, 171.0, 170.0, 0.0);
    CHECK(activity_goal_streak(goal, 2.0) == 0u);  // no streak row
    goal.strk = 1.0;
    CHECK(activity_goal_streak(goal, 2.0) == 0u);  // one day is no streak yet
    goal.strk = 5.0;
    CHECK(activity_goal_streak(goal, 2.0) == 5u);
}

TEST_CASE("activity goal: the real bonuses stand in the plan's order, each only while its owner's field says so") {
    ActivityGoal goal = goal_of(kFirst, 1.0, 171.0, 170.0, 0.0);
    std::vector<uint32_t> bonuses{GODOT_RSM_BONUS_LEVEL_SAVE};
    activity_goal_bonuses(goal, bonuses);
    CHECK(bonuses.empty());  // nothing laid: no bonus, and the list of the last frame is gone
    goal.level = -10.0;
    goal.next_level = -9.0;
    goal.l01 = GODOT_RSM_GOAL_ON;
    goal.ssp_next = GODOT_RSM_GOAL_ON;
    activity_goal_bonuses(goal, bonuses);
    REQUIRE(bonuses.size() == GODOT_RSM_BONUSES);
    CHECK(bonuses[0] == GODOT_RSM_BONUS_NEXT_LEVEL);
    CHECK(bonuses[1] == GODOT_RSM_BONUS_RULE_L01);
    CHECK(bonuses[2] == GODOT_RSM_BONUS_LEVEL_SAVE);
    goal.next_level = goal.level;  // the last plateau: no level above
    goal.l01 = 0.0;
    activity_goal_bonuses(goal, bonuses);
    REQUIRE(bonuses.size() == 1u);
    CHECK(bonuses[0] == GODOT_RSM_BONUS_LEVEL_SAVE);
    goal.ssp_next = std::numeric_limits<double>::quiet_NaN();  // none: the port never laid the column
    goal.next_level = std::numeric_limits<double>::quiet_NaN();
    activity_goal_bonuses(goal, bonuses);
    CHECK(bonuses.empty());
}

TEST_CASE("activity goal: the record line turns gold for its time when the best of the same entry rises") {
    ActivityRecordState state;
    CHECK_FALSE(activity_record_step(state, goal_of(kFirst, 1.0, 171.0, 170.0, 3.0), 0.0, 1.2));  // first sight
    CHECK_FALSE(activity_record_step(state, goal_of(kFirst, 1.0, 171.0, 170.0, 3.0), 0.5, 1.2));  // unchanged
    CHECK(activity_record_step(state, goal_of(kFirst, 1.0, 171.0, 170.0, 4.0), 1.0, 1.2));        // a new record
    CHECK(activity_record_step(state, goal_of(kFirst, 1.0, 171.0, 170.0, 4.0), 2.0, 1.2));        // still within its time
    CHECK_FALSE(activity_record_step(state, goal_of(kFirst, 1.0, 171.0, 170.0, 4.0), 2.5, 1.2));  // its time is over
    CHECK_FALSE(activity_record_step(state, goal_of(kSecond, 1.0, 171.0, 170.0, 9.0), 3.0, 1.2));  // another entry
}

}  // namespace ase::adp::godot
