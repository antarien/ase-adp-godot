#pragma once

/**
 * ASE GODOT ADAPTER - HUD ACTIVITY GOAL BLOCK
 *
 * @file        godot_hud_activity_goal_draw.hpp
 * @brief       ActivityGoalBlock: the milestone strip and the record line over the activity bars of the band
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7 (EXT.4 item 1, EXT.1 item 4), usecase:101305 show skill progress.
 *              A part of ActivityBars, drawn after the bars while the bottom band shows them (hud_band_bars_*); on the
 *              slot row the divider (y 552) and the lit sum (y 549) stand above the bars, so no goal stands there.
 *
 *              THE STRIP runs across the row just above the tallest bar (hud_rsm_goal_gap, hud_rsm_goal_h): its track
 *              in the HUD white at hud_rsm_goal_track_alpha, its fill from the left to tuc over tuc_max in the domain
 *              tone of the action, all of it in RSM_GOAL_GOLD once practice is full. ITS WORDS stand right-aligned at
 *              the row's end, hud_rsm_goal_text_dy above it, at most hud_rsm_goal_text_max_w wide (they shrink to
 *              hud_rsm_goal_text_min_size), so the sum at the row's left keeps its place: texts.hud.rsm_goal_left with
 *              {left} written by texts.hud.rsm_notice.time, texts.hud.rsm_goal_full once practice is full.
 *              THE RECORD LINE stands across the row at the height of _SLC_BEST (activity_goal_show), the HUD white at
 *              hud_rsm_record_alpha, in RSM_GOAL_GOLD for hud_rsm_record_gold_ms after the record rose; the notice
 *              lane says the record in words (EXT.3, SKL_RSM_EVENT_PEAK).
 *              THE DAY STREAK (D2783, CAUSA_ASE_SKILL L11) stands one line above the goal's words, hud_rsm_streak_dy
 *              higher, right-aligned at the row's end in the domain tone of the action, at most hud_rsm_goal_text_max_w
 *              wide: texts.hud.rsm_goal_streak with {days} and {action} (texts.hud.rsm_action.<code>), from
 *              hud_rsm_streak_min_days world days on.
 *              THE GAIN (EXT.4 item 2) stands one line above the goal's words, hud_rsm_gain_dy higher, right-aligned in
 *              the HUD white: texts.hud.rsm_goal_gain with {gain} written by texts.hud.rsm_notice.time, the TUC of the
 *              entry (activity_goal_gain), once there is practice. While it stands the streak moves one line higher.
 *              THE REAL BONUSES (EXT.4 item 3, N0663) stand one line each above the streak, hud_rsm_gain_dy apart,
 *              right-aligned in the HUD white, in the plan's order (activity_goal_bonuses): texts.hud.rsm_goal_next_level
 *              with {action} and {level}, texts.hud.rsm_goal_rule_l01, texts.hud.rsm_goal_level_save, each only while
 *              the row of its owner in ase-skill says so.
 *              Every number is a field of the entry as the port laid it (godot_hud_activity_goal.hpp); the block counts
 *              nothing.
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
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** What the goal draws this frame, handed in by ActivityBars::draw. */
struct ActivityGoalFrame {
    const std::vector<ActivityGoal>* goals = nullptr;  // the entries of the led figure (ActivityBarsFrame::goals)
    const std::vector<uint32_t>* lit = nullptr;        // the lit actions of this frame, in ActivityBars' order
    const std::vector<uint32_t>* cubic = nullptr;      // the actions that book cubic metres (hud.bars.<code>.measure)
    const ActivityBarsLayout* row = nullptr;           // the layout the bars stand on (hud_band_bars_*)
    double row_w = 0.0;                                // the row's width: GODOT_RSM_BARS_MAX places
    ::godot::Color tone;                               // the domain tone of the goal's action, set once the goal is picked
    double now = 0.0;                                  // the HUD's clock, seconds
};

/** The milestone strip and the record line of the lit action. */
class ActivityGoalBlock {
public:
    /**
     * Binds hud_rsm_goal_*, hud_rsm_record_*, hud_rsm_streak_*, hud_rsm_gain_dy, OVERLAY_INK, RSM_GOAL_GOLD; false with
     * the missing name.
     */
    bool bind(const UiTheme& theme, std::string& failed);

    /** The goal of the lit action of `now` into `out`; false while none of the lit actions has a limit. */
    bool pick(const ActivityGoalFrame& now, ActivityGoal& out) const;

    /** Draws the strip, its words and the record line of `goal` under `frame`; false with the missing word. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityGoalFrame& now, const ActivityGoal& goal,
              std::string& failed);

private:
    /** Sets the words for `show` when they differ from the last written ones. */
    bool write(const ActivityGoalShow& show, std::string& failed);

    /** Sets the streak's words for `days` of `action` when they differ from the last written ones. */
    bool write_streak(uint32_t action, uint32_t days, std::string& failed);

    /** Sets the gain's words for `seconds` when they differ from the last written ones. */
    bool write_gain(double seconds, std::string& failed);

    /** Sets the words of bonus `which` (GODOT_RSM_BONUS_*) of `goal` when they differ from the last written ones. */
    bool write_bonus(uint32_t which, const ActivityGoal& goal, std::string& failed);

    /** `seconds` as texts.hud.rsm_notice.time writes a duration, into `out`; false with the missing word. */
    bool duration(double seconds, std::string& out, std::string& failed) const;

    const UiTheme* theme_ = nullptr;
    double gap_ = 0.0;            // hud_rsm_goal_gap
    double h_ = 0.0;              // hud_rsm_goal_h
    double track_alpha_ = 0.0;    // hud_rsm_goal_track_alpha
    double text_size_ = 0.0;      // hud_rsm_goal_text_size
    double text_min_size_ = 0.0;  // hud_rsm_goal_text_min_size
    double text_dy_ = 0.0;        // hud_rsm_goal_text_dy
    double text_max_w_ = 0.0;     // hud_rsm_goal_text_max_w
    double record_line_ = 0.0;    // hud_rsm_record_line
    double record_alpha_ = 0.0;   // hud_rsm_record_alpha
    double gold_s_ = 0.0;         // hud_rsm_record_gold_ms in seconds
    double streak_min_ = 0.0;     // hud_rsm_streak_min_days
    double streak_dy_ = 0.0;      // hud_rsm_streak_dy
    double gain_dy_ = 0.0;        // hud_rsm_gain_dy
    ::godot::Color ink_;          // OVERLAY_INK
    ::godot::Color gold_;         // RSM_GOAL_GOLD
    UiTextBlock words_;           // rsm_goal_left or rsm_goal_full
    std::string written_;         // the key and the filler of the words last set
    UiTextBlock streak_;          // rsm_goal_streak
    std::string streak_written_;  // the action and the days of the streak's words last set
    UiTextBlock gain_;            // rsm_goal_gain
    std::string gain_written_;    // the filler of the gain's words last set
    std::vector<UiTextBlock> bonus_;          // the words of each real bonus, by GODOT_RSM_BONUS_*
    std::vector<std::string> bonus_written_;  // the action and level of each bonus's words last set, by GODOT_RSM_BONUS_*
    std::vector<uint32_t> bonuses_;           // the bonuses of this frame, activity_goal_bonuses
    ActivityRecordState record_;  // the record line's memory between two frames
};

}  // namespace ase::adp::godot
