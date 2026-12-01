/**
 * ASE GODOT ADAPTER - HUD ACTIVITY GOAL BLOCK
 *
 * @file        godot_hud_activity_goal_draw.cpp
 * @brief       ActivityGoalBlock: binds its tokens, writes its words and draws the milestone strip and the record line
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7, see godot_hud_activity_goal_draw.hpp.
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

#include <ase/adp/godot/godot_hud_activity_goal_draw.hpp>
#include <ase/adp/godot/godot_hud_rsm_notice.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <algorithm>

namespace ase::adp::godot {

bool ActivityGoalBlock::bind(const UiTheme& theme, std::string& failed) {
    double gold_ms = 0.0;
    const char* const measures[] = {"hud_rsm_goal_gap",           "hud_rsm_goal_h",          "hud_rsm_goal_track_alpha",
                                    "hud_rsm_goal_text_size",     "hud_rsm_goal_text_min_size", "hud_rsm_goal_text_dy",
                                    "hud_rsm_goal_text_max_w",    "hud_rsm_record_line",     "hud_rsm_record_alpha",
                                    "hud_rsm_record_gold_ms",     "hud_rsm_streak_min_days", "hud_rsm_streak_dy",
                                    "hud_rsm_gain_dy"};
    double* const slots[] = {&gap_,         &h_,          &track_alpha_, &text_size_,    &text_min_size_, &text_dy_,
                             &text_max_w_,  &record_line_, &record_alpha_, &gold_ms,     &streak_min_,    &streak_dy_,
                             &gain_dy_};
    for (size_t i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        if (!theme.measure(measures[i], *slots[i])) {
            failed = measures[i];
            return false;
        }
    }
    if (!theme.color("OVERLAY_INK", ink_)) {
        failed = "OVERLAY_INK";
        return false;
    }
    if (!theme.color("RSM_GOAL_GOLD", gold_)) {
        failed = "RSM_GOAL_GOLD";
        return false;
    }
    if (!words_.bind_title(theme, failed) || !streak_.bind_title(theme, failed) || !gain_.bind_title(theme, failed)) {
        return false;
    }
    bonus_.assign(GODOT_RSM_BONUSES, UiTextBlock());
    bonus_written_.assign(GODOT_RSM_BONUSES, std::string());
    for (UiTextBlock& bonus : bonus_) {
        if (!bonus.bind_title(theme, failed)) {
            return false;
        }
    }
    gold_s_ = gold_ms / GODOT_MS_PER_SECOND;
    theme_ = &theme;
    written_.clear();
    streak_written_.clear();
    gain_written_.clear();
    record_ = ActivityRecordState();
    return true;
}

bool ActivityGoalBlock::pick(const ActivityGoalFrame& now, ActivityGoal& out) const {
    return now.goals != nullptr && now.lit != nullptr && activity_goal_pick(*now.goals, *now.lit, out);
}

bool ActivityGoalBlock::write(const ActivityGoalShow& show, std::string& failed) {
    std::vector<HudPortValue> values;
    const char* key = show.full ? GODOT_RSM_GOAL_KEY_FULL : GODOT_RSM_GOAL_KEY_LEFT;
    std::string left;
    if (!show.full) {
        if (!duration(show.left, left, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"left", left});
    }
    const std::string written = std::string(key) + "|" + left;
    if (written == written_) {
        return true;  // the words of the last frame: no new shaping
    }
    std::vector<HudRun> runs;
    if (!theme_->words(key, runs)) {
        failed = std::string("texts.hud.") + key;
        return false;
    }
    if (!fill_words(runs, values, failed) || !words_.set(runs, failed)) {
        return false;
    }
    written_ = written;
    return true;
}

bool ActivityGoalBlock::duration(double seconds, std::string& out, std::string& failed) const {
    // a duration is written by texts.hud.rsm_notice.time, the same words the notice lane writes one with
    std::string min;
    std::string sec;
    rsm_minutes_seconds(seconds, min, sec);
    std::vector<HudRun> time;
    if (!theme_->words(GODOT_RSM_NOTICE_KEY_TIME, time)) {
        failed = std::string("texts.hud.") + GODOT_RSM_NOTICE_KEY_TIME;
        return false;
    }
    return fill_words(time, {HudPortValue{"min", min}, HudPortValue{"sec", sec}}, failed) &&
           word_text(time, out, failed);
}

bool ActivityGoalBlock::write_gain(double seconds, std::string& failed) {
    std::string gain;
    if (!duration(seconds, gain, failed)) {
        return false;
    }
    if (gain == gain_written_) {
        return true;  // the words of the last frame: no new shaping
    }
    std::vector<HudRun> runs;
    if (!theme_->words(GODOT_RSM_GOAL_KEY_GAIN, runs)) {
        failed = std::string("texts.hud.") + GODOT_RSM_GOAL_KEY_GAIN;
        return false;
    }
    if (!fill_words(runs, {HudPortValue{"gain", gain}}, failed) || !gain_.set(runs, failed)) {
        return false;
    }
    gain_written_ = gain;
    return true;
}

bool ActivityGoalBlock::write_bonus(uint32_t which, const ActivityGoal& goal, std::string& failed) {
    const char* const keys[] = {GODOT_RSM_GOAL_KEY_NEXT_LEVEL, GODOT_RSM_GOAL_KEY_RULE_L01,
                                GODOT_RSM_GOAL_KEY_LEVEL_SAVE};
    if (which >= GODOT_RSM_BONUSES || which >= bonus_.size()) {
        failed = "hud.rsm_goal.bonus";
        return false;
    }
    // the next level names its action and the level its owner laid, a whole level as ase-skill counts them
    const bool named = which == GODOT_RSM_BONUS_NEXT_LEVEL;
    const std::string level =
        named ? std::to_string(static_cast<int64_t>(ase::math::round(static_cast<float>(goal.next_level)))) : std::string();
    const std::string written = named ? std::to_string(goal.action) + "|" + level : std::string(keys[which]);
    if (written == bonus_written_[which]) {
        return true;  // the words of the last frame: no new shaping
    }
    std::vector<HudPortValue> values;
    if (named) {
        std::string word;
        if (!plain_word(*theme_, GODOT_RSM_ACTION_WORD + std::to_string(goal.action), word, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"action", word});
        values.push_back(HudPortValue{"level", level});
    }
    std::vector<HudRun> runs;
    if (!theme_->words(keys[which], runs)) {
        failed = std::string("texts.hud.") + keys[which];
        return false;
    }
    if (!fill_words(runs, values, failed) || !bonus_[which].set(runs, failed)) {
        return false;
    }
    bonus_written_[which] = written;
    return true;
}

bool ActivityGoalBlock::write_streak(uint32_t action, uint32_t days, std::string& failed) {
    const std::string written = std::to_string(action) + "|" + std::to_string(days);
    if (written == streak_written_) {
        return true;  // the words of the last frame: no new shaping
    }
    std::string word;
    if (!plain_word(*theme_, GODOT_RSM_ACTION_WORD + std::to_string(action), word, failed)) {
        return false;
    }
    std::vector<HudRun> runs;
    if (!theme_->words(GODOT_RSM_GOAL_KEY_STREAK, runs)) {
        failed = std::string("texts.hud.") + GODOT_RSM_GOAL_KEY_STREAK;
        return false;
    }
    if (!fill_words(runs, {HudPortValue{"days", std::to_string(days)}, HudPortValue{"action", word}}, failed) ||
        !streak_.set(runs, failed)) {
        return false;
    }
    streak_written_ = written;
    return true;
}

bool ActivityGoalBlock::draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityGoalFrame& now,
                             const ActivityGoal& goal, std::string& failed) {
    if (theme_ == nullptr || now.row == nullptr || now.cubic == nullptr) {
        failed = "hud.rsm_goal.unbound";
        return false;
    }
    const ActivityBarsLayout& row = *now.row;
    const bool cubic = std::find(now.cubic->begin(), now.cubic->end(), goal.action) != now.cubic->end();
    ActivityGoalShow show;
    activity_goal_show(goal, row, cubic, show);
    const bool gold_line = activity_record_step(record_, goal, now.now, gold_s_);
    if (!write(show, failed)) {
        return false;
    }
    const double left = row.x;
    const double right = row.x + now.row_w;
    const double bottom = row.base - row.h - gap_;
    const double top = bottom - h_;
    canvas.draw_set_transform_matrix(frame);
    // THE STRIP: the track in the HUD white, the fill of the practice so far in the activity's tone, gold when full
    ::godot::Color track = ink_;
    track.a = static_cast<float>(track_alpha_);
    canvas.draw_rect(::godot::Rect2(static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left),
                                    static_cast<float>(h_)),
                     track, true);
    const ::godot::Color fill = show.full ? gold_ : now.tone;
    const double filled = show.full ? right - left : (right - left) * show.share;
    if (filled > 0.0) {
        canvas.draw_rect(::godot::Rect2(static_cast<float>(left), static_cast<float>(top), static_cast<float>(filled),
                                        static_cast<float>(h_)),
                         fill, true);
    }
    // THE RECORD LINE across the row at the height of the best slice, gold for a moment after it rose
    if (show.best) {
        ::godot::Color line = gold_line ? gold_ : ink_;
        line.a = static_cast<float>(gold_line ? 1.0 : record_alpha_);
        canvas.draw_line(::godot::Vector2(static_cast<float>(left), static_cast<float>(show.best_y)),
                         ::godot::Vector2(static_cast<float>(right), static_cast<float>(show.best_y)), line,
                         static_cast<float>(record_line_));
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    // THE WORDS right-aligned at the row's end, shrunk to the free width, never under the smallest size
    double size = text_size_;
    const double wide = words_.width(canvas, frame, text_size_);
    if (wide > text_max_w_ && wide > 0.0) {
        size = ase::math::max(text_min_size_, text_size_ * text_max_w_ / wide);
    }
    UiTextPlace text;
    text.at = ::godot::Vector2(static_cast<float>(right), static_cast<float>(top - text_dy_));
    text.size = size;
    text.anchor = GODOT_TEXT_ANCHOR_END;
    text.color = show.full ? gold_ : ink_;
    text.opacity = 1.0;
    text.still = true;
    words_.draw(canvas, frame, text);
    // THE GAIN one line above: how long the figure learns after it stops, the TUC as the port laid it (EXT.4 item 2)
    double above = top - text_dy_;
    const double gain = activity_goal_gain(goal);
    if (gain > 0.0) {
        if (!write_gain(gain, failed)) {
            return false;
        }
        double gain_size = text_size_;
        const double gain_wide = gain_.width(canvas, frame, text_size_);
        if (gain_wide > text_max_w_ && gain_wide > 0.0) {
            gain_size = ase::math::max(text_min_size_, text_size_ * text_max_w_ / gain_wide);
        }
        above -= gain_dy_;
        UiTextPlace line = text;
        line.at = ::godot::Vector2(static_cast<float>(right), static_cast<float>(above));
        line.size = gain_size;
        line.color = ink_;
        gain_.draw(canvas, frame, line);
    }
    // THE DAY STREAK one line above, in the activity's tone, as ase-skill counted it (HUB_SKL_RSM_STRK)
    const uint32_t days = activity_goal_streak(goal, streak_min_);
    if (days > 0u) {
        if (!write_streak(goal.action, days, failed)) {
            return false;
        }
        double streak_size = text_size_;
        const double streak_wide = streak_.width(canvas, frame, text_size_);
        if (streak_wide > text_max_w_ && streak_wide > 0.0) {
            streak_size = ase::math::max(text_min_size_, text_size_ * text_max_w_ / streak_wide);
        }
        above -= streak_dy_;
        UiTextPlace line = text;
        line.at = ::godot::Vector2(static_cast<float>(right), static_cast<float>(above));
        line.size = streak_size;
        line.color = now.tone;
        streak_.draw(canvas, frame, line);
    }
    // THE REAL BONUSES one line each above, in the plan's order, each while its owner's row says so (EXT.4 item 3)
    activity_goal_bonuses(goal, bonuses_);
    for (const uint32_t which : bonuses_) {
        if (!write_bonus(which, goal, failed)) {
            return false;
        }
        double bonus_size = text_size_;
        const double bonus_wide = bonus_[which].width(canvas, frame, text_size_);
        if (bonus_wide > text_max_w_ && bonus_wide > 0.0) {
            bonus_size = ase::math::max(text_min_size_, text_size_ * text_max_w_ / bonus_wide);
        }
        above -= gain_dy_;
        UiTextPlace line = text;
        line.at = ::godot::Vector2(static_cast<float>(right), static_cast<float>(above));
        line.size = bonus_size;
        line.color = ink_;
        bonus_[which].draw(canvas, frame, line);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    return true;
}

}  // namespace ase::adp::godot
