/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD SKILL ROWS
 *
 * @file        godot_vivarium_hud_skill.cpp
 * @brief       VivariumView - the time slices and the learning goals of the seat's figure for the activity bars
 * @description MIG_ASE_SKILL_RSM B5 and PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7. Every row is copied as the skill ports laid
 *              it and belongs to the figure of this seat; while that figure is not known nothing is copied, since a bar
 *              or a goal of another figure would read as the own. The order, the place, the lit action and the goal
 *              shown belong to ActivityBars; the adapter counts nothing.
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

#include <ase/adp/godot/godot_vivarium_node.hpp>

#include <cstdint>

namespace ase::adp::godot {

void VivariumView::copy_skill_rows(ActivityBarsFrame& bars) const {
    bars.bars.clear();
    bars.goals.clear();
    bars.sessions.clear();
    if (!figure_state_.figure_controls_.led_known) {
        return;
    }
    const double led = static_cast<double>(figure_state_.figure_controls_.led);
    // the time slices (avatar.skill.bar.v1): one bar each
    for (const VivariumSkillBarView& slice : resources_.get_skill_bars()) {
        if (slice.bearer != led) {
            continue;
        }
        ActivityBar bar;
        bar.id = slice.object_id;
        bar.action = slice.action;
        bar.qnt = slice.qnt;
        bar.age = slice.age;
        bars.bars.push_back(bar);
    }
    // the goals (avatar.skill.v1 tuc, tuc_max; avatar.skill.prg.v1 tuc_left, slc_best): one per learning entry
    for (const VivariumSkillView& skill : resources_.get_skills()) {
        if (skill.bearer != led || !(skill.action >= 0.0)) {
            continue;
        }
        ActivityGoal goal;
        goal.action = static_cast<uint32_t>(skill.action);
        goal.tuc = skill.tuc;
        goal.tuc_max = skill.tuc_max;
        goal.tuc_left = skill.tuc_left;
        goal.slc_best = skill.slc_best;
        goal.strk = skill.strk >= 0.0 ? skill.strk : 0.0;  // NaN without a streak row: no streak
        // the real bonuses (avatar.skill.lvl.v1, EXT.4 item 3) as the port laid them; NaN names no bonus
        goal.level = skill.lvl;
        goal.next_level = skill.next_lvl;
        goal.l01 = skill.l01;
        goal.ssp_next = skill.ssp_next;
        goal.acvt = skill.acvt;
        bars.goals.push_back(goal);
    }
    // the booked sessions (avatar.skill.sess.v1, EXT.5 item 2): the curve of a held bar reads them
    for (const VivariumSkillSessView& row : resources_.get_skill_sess()) {
        if (row.bearer != led) {
            continue;
        }
        ActivitySess session;
        session.acvt = row.acvt;
        session.back = row.back;
        session.len = row.len;
        session.tuc = row.tuc;
        bars.sessions.push_back(session);
    }
}

}  // namespace ase::adp::godot
