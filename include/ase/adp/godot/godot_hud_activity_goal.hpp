#pragma once

/**
 * ASE GODOT ADAPTER - HUD ACTIVITY GOAL
 *
 * @file        godot_hud_activity_goal.hpp
 * @brief       What the milestone strip and the record line over the activity bars show, without a Godot type
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7 (EXT.4 item 1, EXT.1 item 4), usecase:101305 show skill progress.
 *              The adapter counts nothing: every number here is a field of the learning entry as the skill port laid it
 *              (avatar.skill.v1 tuc, tuc_max; avatar.skill.prg.v1 tuc_left, slc_best), copied by the view.
 *
 *              THE GOAL SHOWN is the entry of the first lit action (the bar a finger holds, else the actions of the
 *              tool in the hand, ActivityBars' order) that has a limit (tuc_max above 0); without a lit action no goal
 *              stands, since the strip would speak of an activity the player is not doing.
 *              THE STRIP runs from TUC to maxTUC: its share is tuc over tuc_max, 0 to 1. It is FULL when ase-skill says
 *              no practice is left (tuc_left 0): the strip turns gold and the words say practice is full.
 *              THE RECORD LINE stands at the height a slice of _SLC_BEST would have, by the unit of the action's
 *              measure, the height of a bar (activity_bars_place), never over hud_bars_h. It turns GOLD for a moment
 *              when _SLC_BEST of the same action rises over the value the line stood at before; the first sight of an
 *              entry is no record.
 *              THE DAY STREAK (CAUSA_ASE_SKILL L11, D2783) is the world days in a row ase-skill counted for the entry
 *              (HUB_SKL_RSM_STRK); it is said from hud_rsm_streak_min_days on, since one day is no streak yet.
 *              THE GAIN (EXT.4 item 2) is how long the figure learns after it stops: the TUC of the entry, said once
 *              there is practice.
 *              THE REAL BONUSES (EXT.4 item 3, N0663) are what the simulation truly rewards next, each read from the
 *              row of its owner in ase-skill: the next level while HUB_SKL_RSM_NEXT_LVL stands above HUB_SKL_RSM_LVL,
 *              the learning rule L01 while HUB_SKL_RSM_L01 holds, the savepoint while HUB_SKL_RSM_SSP_NEXT holds. A
 *              value that is no number, or one the port never laid, names no bonus.
 *
 *              NO GODOT TYPE, so the host tests drive it with any goals. ActivityBars::draw_goal
 *              (godot_hud_activity_goal_draw.cpp) draws it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00004 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_bars.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <cstdint>
#include <limits>
#include <vector>

namespace ase::adp::godot {

/** One learning entry of the led figure as the skill port laid it, the fields the goal reads. */
struct ActivityGoal {
    uint32_t action = GODOT_RSM_ACTION_NONE;  // BDI_CONST_ACTION_* of the entry
    double tuc = 0.0;                          // seconds of practice under condition (avatar.skill.v1)
    double tuc_max = 0.0;                      // the limit of the level, seconds (avatar.skill.v1)
    double tuc_left = 0.0;                     // seconds of practice until the post-learning is full (avatar.skill.prg.v1)
    double slc_best = 0.0;                     // the fullest slice of the ring (avatar.skill.prg.v1)
    double strk = 0.0;                         // world days in a row with a post-learning, 0 without a streak (avatar.skill.prg.v1)
    double level = 0.0;                        // the level of the activity the entry practises (HUB_SKL_RSM_LVL)
    double next_level = 0.0;                   // the level the next plateau of that activity reaches (HUB_SKL_RSM_NEXT_LVL)
    double l01 = 0.0;                          // GODOT_RSM_GOAL_ON while the learning rule L01 holds for the bearer (HUB_SKL_RSM_L01)
    double ssp_next = 0.0;                     // GODOT_RSM_GOAL_ON while the bearer holds a savepoint to take (HUB_SKL_RSM_SSP_NEXT)
    double acvt = std::numeric_limits<double>::quiet_NaN();  // SKILL_ACT_* the entry practises (HUB_SKL_RSM_ACVT), NaN without one: finds its sessions
};

/** What the strip and the line show of one goal. */
struct ActivityGoalShow {
    uint32_t action = GODOT_RSM_ACTION_NONE;  // the action of the goal shown
    double share = 0.0;                        // the strip's fill, tuc over tuc_max, 0 to 1
    bool full = false;                         // no practice left: the strip gold, the words of a full practice
    double left = 0.0;                         // seconds of practice left, the filler of the words
    bool best = false;                         // a record stands: slc_best above 0
    double best_y = 0.0;                       // the record line's height: the top a slice of slc_best would have
};

/** The record line's memory between two frames. */
struct ActivityRecordState {
    uint32_t action = GODOT_RSM_ACTION_NONE;  // the action whose record the line stood at
    double best = 0.0;                         // the slc_best it stood at
    double gold_since = -1.0;                  // the clock when it last rose, below 0 while it never did
};

/** The goal of the first lit action with a limit into `out`; false where none of the lit actions has one. */
bool activity_goal_pick(const std::vector<ActivityGoal>& goals, const std::vector<uint32_t>& lit, ActivityGoal& out);

/** The share, the fullness and the record height of `goal` on the row `layout`; `cubic`: the action books in m3. */
void activity_goal_show(const ActivityGoal& goal, const ActivityBarsLayout& layout, bool cubic, ActivityGoalShow& out);

/** The whole world days of `goal`'s streak to say, 0 below `min_days` (hud_rsm_streak_min_days): one day is no streak. */
uint32_t activity_goal_streak(const ActivityGoal& goal, double min_days);

/**
 * The seconds of post-learning the practice of `goal` so far brings, 0 without practice (EXT.4 item 2): the TUC
 * itself, since ase-skill sets TUL to max(TUL, TUC) when the figure stops (ARCH_ASE_SKILL_RSM, the post-learning
 * phase); the adapter reads the field and computes nothing. A value that is no number says nothing.
 */
double activity_goal_gain(const ActivityGoal& goal);

/**
 * The real bonuses of `goal` into `out` as GODOT_RSM_BONUS_*, in the plan's order (EXT.4 item 3): the next level while
 * its owner names one above the level, the rule L01 and the savepoint while their value holds; the adapter compares
 * the fields as the port laid them and computes no level of its own.
 */
void activity_goal_bonuses(const ActivityGoal& goal, std::vector<uint32_t>& out);

/** Steps the line's memory to `goal` at the clock `now`; true while the line stands gold, `gold_s` after a rise. */
bool activity_record_step(ActivityRecordState& state, const ActivityGoal& goal, double now, double gold_s);

}  // namespace ase::adp::godot
