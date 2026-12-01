/**
 * ASE GODOT ADAPTER - HUD ACTIVITY GOAL
 *
 * @file        godot_hud_activity_goal.cpp
 * @brief       The goal of the lit action, its strip share, its fullness, its record height and the record's gold
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7, see godot_hud_activity_goal.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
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

#include <ase/adp/godot/godot_hud_activity_goal.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

bool activity_goal_pick(const std::vector<ActivityGoal>& goals, const std::vector<uint32_t>& lit, ActivityGoal& out) {
    for (const uint32_t action : lit) {
        for (const ActivityGoal& goal : goals) {
            if (goal.action == action && goal.tuc_max > 0.0) {
                out = goal;
                return true;
            }
        }
    }
    return false;
}

void activity_goal_show(const ActivityGoal& goal, const ActivityBarsLayout& layout, bool cubic, ActivityGoalShow& out) {
    out = ActivityGoalShow();
    out.action = goal.action;
    out.share = goal.tuc_max > 0.0 ? ase::math::clamp(goal.tuc / goal.tuc_max, 0.0, 1.0) : 0.0;
    out.left = ase::math::max(goal.tuc_left, 0.0);
    out.full = goal.tuc_max > 0.0 && !(goal.tuc_left > 0.0);
    // the line stands where the top of a slice of slc_best would stand: the same unit and the same ceiling as a bar
    const double unit = cubic ? layout.unit_m3 : layout.unit;
    out.best = goal.slc_best > 0.0;
    out.best_y = layout.base - ase::math::clamp(goal.slc_best * unit, 0.0, layout.h);
}

uint32_t activity_goal_streak(const ActivityGoal& goal, double min_days) {
    // ase-skill counts whole world days; a value under the floor, or none (NaN fails every comparison), says nothing
    if (!(goal.strk >= min_days) || !(goal.strk >= 1.0)) {
        return 0u;
    }
    return static_cast<uint32_t>(goal.strk);
}

double activity_goal_gain(const ActivityGoal& goal) {
    // the TUC as the port laid it; none (NaN fails the comparison) or none yet says nothing
    return goal.tuc > 0.0 ? goal.tuc : 0.0;
}

void activity_goal_bonuses(const ActivityGoal& goal, std::vector<uint32_t>& out) {
    out.clear();
    // each comparison fails on none (NaN), so a field the port never laid names no bonus
    if (goal.next_level > goal.level) {
        out.push_back(GODOT_RSM_BONUS_NEXT_LEVEL);
    }
    if (goal.l01 >= GODOT_RSM_GOAL_ON) {
        out.push_back(GODOT_RSM_BONUS_RULE_L01);
    }
    if (goal.ssp_next >= GODOT_RSM_GOAL_ON) {
        out.push_back(GODOT_RSM_BONUS_LEVEL_SAVE);
    }
}

bool activity_record_step(ActivityRecordState& state, const ActivityGoal& goal, double now, double gold_s) {
    if (goal.action != state.action) {
        // another entry: its record is the line's new start, no rise
        state.action = goal.action;
        state.best = goal.slc_best;
        state.gold_since = -1.0;
        return false;
    }
    if (goal.slc_best > state.best) {
        state.gold_since = now;
    }
    state.best = goal.slc_best;
    return !(state.gold_since < 0.0) && now - state.gold_since < gold_s;
}

}  // namespace ase::adp::godot
