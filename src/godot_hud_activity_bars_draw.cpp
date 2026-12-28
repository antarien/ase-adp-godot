/**
 * ASE GODOT ADAPTER - HUD ACTIVITY BARS BLOCK
 *
 * @file        godot_hud_activity_bars_draw.cpp
 * @brief       ActivityBars: steps the band, draws the bars on their places, names the action under a touch
 * @description MIG_ASE_SKILL_RSM step B5 and PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5, see godot_hud_activity_bars_draw.hpp.
 *              The binding of hud.bars and of every token, the band row's places included (PLAN_ASE_VIVARIUM_LANDSCAPE
 *              E29), stands in godot_hud_activity_bars_bind.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-28
 * @version     00.00.04.00009 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_bars_draw.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_shade_rule.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <algorithm>

namespace ase::adp::godot {

void ActivityBars::step(const std::vector<ActivityBar>& bars, double wall, bool needs_slots, bool inventory_empty,
                        bool time_under) {
    activity_bars_order(bars, band_.shows == GODOT_RSM_BAND_BARS ? band_places_ : GODOT_RSM_BARS_MAX, ordered_);
    ActivityBandInput in;
    in.wall = wall;
    in.sign = activity_bars_sign(ordered_);
    in.count = ordered_.size();
    in.needs_slots = needs_slots;
    in.toggled = toggled_;
    in.inventory_empty = inventory_empty;
    in.time_under = time_under;
    activity_band_step(in, GODOT_RSM_BAND_HOLD_SECONDS, band_);
    toggled_ = false;
    switch_turns_ = !inventory_empty;  // without content the band shows the bars whatever is tapped (EXT_2 row 19)
}

void ActivityBars::toggle() {
    toggled_ = true;
}

uint32_t ActivityBars::band() const {
    return band_.shows;
}

void ActivityBars::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // The words of the switch are set once at bind and drawn as set, so their own runs are readied; the sum is a
    // number written anew with every bar, so its face's numbers and alphabet are (P0777). The order is the order of
    // showing: the switch stands with the band, the sum only once a bar is lit.
    for (UiTextBlock& word : words_) {
        word.ready(canvas, frame, switch_text_size_, budget);
    }
    data_.warm(canvas, frame, text_size_, budget);
}

void ActivityBars::draw_toggle(UiPen& canvas, const ::godot::Transform2D& frame, uint32_t band) {
    // The band switch names the content a tap turns the band to: on the bars the slots, on the slots the bars.
    const uint32_t other = band == GODOT_RSM_BAND_BARS ? GODOT_RSM_BAND_SLOTS : GODOT_RSM_BAND_BARS;
    canvas.draw_set_transform_matrix(frame);
    canvas.draw_rect(switch_, ground_, true);
    canvas.draw_rect(switch_, ink_, false, static_cast<float>(line_));
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    UiTextPlace text;
    text.at = ::godot::Vector2(switch_.get_center().x, static_cast<float>(switch_.get_center().y + switch_text_dy_));
    text.size = switch_text_size_;
    text.anchor = GODOT_TEXT_ANCHOR_MIDDLE;
    text.color = ink_;
    text.opacity = 1.0;
    text.still = true;
    words_[other].draw(canvas, frame, text);
    switch_drawn_ = true;
}

bool ActivityBars::draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityBarsFrame& now,
                        std::string& failed) {
    drawn_ = false;
    switch_drawn_ = false;
    const bool band = band_.shows == GODOT_RSM_BAND_BARS;
    drawn_layout_ = band ? &band_layout_ : &layout_;
    // the band row holds as many places as the surface width gives (E29), the strip beside the slots its fixed number
    const uint32_t places = band ? band_places_ : GODOT_RSM_BARS_MAX;
    // ON A TOUCH SURFACE THE ROW GIVES WAY TO THE RESTING THUMBS (operator 2026-12-28 05:33, UXD-0202, hand_lane_x):
    // a row whose bars enter a thumb's disc moves toward the middle with its sum and its taps, and where its column
    // has no room it stands hidden; the switch stays, so the band still reaches the bars
    shifted_ = *drawn_layout_;
    const double row_w = static_cast<double>(places) * (shifted_.w + shifted_.gap) - shifted_.gap;
    HandLane lane = now.thumbs;
    lane.on = lane.touch;
    double row_x = shifted_.x;
    const bool room = hand_lane_clear(lane, row_x, shifted_.base - shifted_.h, row_x + row_w, shifted_.base) ||
                      hand_lane_x(lane, 0.0, row_w, shifted_.base, shifted_.h, row_x);
    const float shift = static_cast<float>(row_x - shifted_.x);
    shifted_.x = row_x;
    drawn_layout_ = &shifted_;
    activity_bars_order(now.bars, places, ordered_);
    // The lit actions: the bar a finger holds, else every action whose tool is in the hand.
    lit_.clear();
    if (now.held != GODOT_RSM_ACTION_NONE) {
        lit_.push_back(now.held);
    } else if (!now.hand.empty()) {
        for (const ActivityBarsAction& action : actions_) {
            if (std::find(action.items.begin(), action.items.end(), now.hand) != action.items.end()) {
                lit_.push_back(action.code);
            }
        }
    }
    activity_bars_place(ordered_, *drawn_layout_, lit_, cubic_, places_);
    // THE ROW STANDS ALWAYS, as the volume bars of the prototype (VolumeBarManager): the foot dashes of the
    // places of the row stand before the first slice of the led figure too, so the row is seen; a bar grows
    // on its dash once the port names its slice. The switch stands only beside bars: without one the band has
    // nothing to turn to (activity_band_step). It yields to a verb chip of the hand over it (B1020): drawn over the
    // chip it would take the chip's tap, so where one overlaps it the switch is neither drawn nor hit.
    const ActivityRect toggle{switch_.position.x, switch_.position.y, switch_.size.x, switch_.size.y};
    if (switch_turns_ && !places_.empty() && !activity_switch_covered(toggle, now.covers)) {
        draw_toggle(canvas, frame, band_.shows);
    }
    if (!room) {
        places_.clear();
        return true;  // under a resting thumb with no room beside it: no dash, no bar, no sum and no tap
    }
    const ActivityBarsLayout& row = *drawn_layout_;
    canvas.draw_set_transform_matrix(frame);
    // one flat dash per place, as an empty volume bar of the prototype stands: the row reads as its places
    for (uint32_t slot = 0; slot < places; ++slot) {
        const double left = row.x + static_cast<double>(slot) * (row.w + row.gap);
        canvas.draw_line(::godot::Vector2(static_cast<float>(left), static_cast<float>(row.base)),
                         ::godot::Vector2(static_cast<float>(left + row.w), static_cast<float>(row.base)), ink_,
                         static_cast<float>(line_));
    }
    if (places_.empty()) {
        canvas.draw_set_transform_matrix(::godot::Transform2D());
        return true;  // no slice of the led figure in the port: the foot line alone, no bar to touch
    }
    bool lit = false;
    const ActivityBarPlace* over = nullptr;  // the highest lit bar: the sum stands over it
    bool lit_m3 = true;  // every lit bar books cubic metres: the sum takes the decimals of that measure
    const bool shaded = hud_shade_wanted(now.shade != nullptr, material_.is_valid(), now.flat);
    for (const ActivityBarPlace& place : places_) {
        lit_m3 = lit_m3 && (!place.lit || std::find(cubic_.begin(), cubic_.end(), place.action) != cubic_.end());
        const auto found = std::find_if(actions_.begin(), actions_.end(),
                                        [&place](const ActivityBarsAction& action) { return action.code == place.action; });
        if (found == actions_.end()) {
            canvas.draw_set_transform_matrix(::godot::Transform2D());
            failed = "hud.bars." + std::to_string(place.action) + ": the action of slice " + std::to_string(place.id) +
                     " has no domain (BDI_CONST_ACTION_*)";
            return false;
        }
        ::godot::Color fill = found->tone;
        fill.a = static_cast<float>(place.lit ? 1.0 : dim_);
        const ::godot::Rect2 bar(static_cast<float>(place.x), static_cast<float>(place.y), static_cast<float>(place.w),
                                 static_cast<float>(place.h));
        if (!shaded) {
            canvas.draw_rect(bar, fill, true);
        }
        if (place.lit) {
            // over the shaded quad the edge would be hidden on its inner half: it lies just outside the quad there
            const float grow = shaded ? static_cast<float>(line_) * GODOT_HALF : 0.0f;
            canvas.draw_rect(bar.grow(grow), ink_, false, static_cast<float>(line_));
            lit = true;
            over = over == nullptr || place.y < over->y ? &place : over;
        }
    }
    if (shaded) {
        now.shade->bind(material_);
        draw_shaded(canvas, frame, *now.shade);
    }
    // The sum of the lit bars in the data face, while a shown bar is lit.
    if (lit) {
        const int decimals = static_cast<int>(lit_m3 ? decimals_m3_ : decimals_);
        if (!data_.set(hud_decimals(activity_bars_lit_qnt(places_), decimals), failed)) {
            canvas.draw_set_transform_matrix(::godot::Transform2D());
            return false;
        }
        UiTextPlace text;
        // in the band the sum stands over its bar and rises with it, a fixed gap over the bar's top
        text.at = band && over != nullptr ? ::godot::Vector2(static_cast<float>(over->x) + band_text_off_.x,
                                                             static_cast<float>(over->y) + band_text_off_.y)
                                          : text_at_ + ::godot::Vector2(shift, 0.0f);
        // the sum is a line of its own beside a resting thumb (UXD-0201): where its box enters a thumb's disc it
        // moves toward the middle by the lane, and where its column has no room it is not drawn; the bars stay
        double sum_x = static_cast<double>(text.at.x);
        const double sum_y = static_cast<double>(text.at.y);
        const double sum_w = data_.width(canvas, frame, text_size_);
        const bool sum_room = hand_lane_clear(lane, sum_x, sum_y - text_size_, sum_x + sum_w, sum_y) ||
                              hand_lane_x(lane, 0.0, sum_w, sum_y, text_size_, sum_x);
        text.at.x = static_cast<float>(sum_x);
        text.size = text_size_;
        text.anchor = GODOT_TEXT_ANCHOR_START;
        text.color = ink_;
        text.opacity = 1.0;
        text.still = true;
        if (sum_room) {
            data_.draw(canvas, frame, text);
        }
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    // THE GOAL OF THE LIT ACTION over the bars of the band (step 7): the strip of its practice, the line of its record
    ActivityGoalFrame goal_now;
    goal_now.goals = &now.goals;
    goal_now.lit = &lit_;
    goal_now.cubic = &cubic_;
    goal_now.row = &row;
    goal_now.row_w = static_cast<double>(places) * (row.w + row.gap) - row.gap;
    goal_now.now = now.now;
    ActivityGoal goal;
    if (band && goal_.pick(goal_now, goal)) {
        const auto tone = std::find_if(actions_.begin(), actions_.end(),
                                       [&goal](const ActivityBarsAction& action) { return action.code == goal.action; });
        goal_now.tone = tone != actions_.end() ? tone->tone : ink_;
        if (!goal_.draw(canvas, frame, goal_now, goal, failed)) {
            return false;
        }
    }
    // THE SESSION CURVE of the held bar (EXT.5 item 2): its activity is the acvt of the learning entry of the held
    // action, as ase-skill laid it; the adapter translates no action into an activity
    if (band && now.held != GODOT_RSM_ACTION_NONE) {
        const auto entry = std::find_if(now.goals.begin(), now.goals.end(),
                                        [&now](const ActivityGoal& each) { return each.action == now.held; });
        const auto tone = std::find_if(actions_.begin(), actions_.end(),
                                       [&now](const ActivityBarsAction& action) { return action.code == now.held; });
        if (entry != now.goals.end()) {
            sess_.draw(canvas, frame, row, now.sessions, entry->acvt, tone != actions_.end() ? tone->tone : ink_);
        }
    }
    drawn_ = true;
    return true;
}

bool ActivityBars::hit(const ::godot::Vector2& point, uint32_t& action) const {
    size_t index = 0;
    if (!drawn_ || !activity_bars_hit(places_, *drawn_layout_, point.x, point.y, index)) {
        return false;
    }
    action = places_[index].action;
    return true;
}

bool ActivityBars::switch_hit(const ::godot::Vector2& point) const {
    return switch_drawn_ && switch_.has_point(point);
}

bool ActivityBars::place(::godot::Rect2& out) const {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
    if (!drawn_ || !activity_bars_strip(*drawn_layout_, places_.size(), x, y, w, h)) {
        return false;
    }
    out = ::godot::Rect2(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h));
    return true;
}

bool ActivityBars::switch_place(::godot::Rect2& out) const {
    if (!switch_drawn_) {
        return false;
    }
    out = switch_;
    return true;
}

void ActivityBars::bars(std::vector<ActivityBarPlace>& out) const {
    out.clear();
    if (drawn_) {
        out = places_;
    }
}

void ActivityBars::draw_shaded(UiPen& canvas, const ::godot::Transform2D& frame, UiShade& shade) {
    // One quad per bar, its corners through the frame and screen() into screen pixels: foot left, foot right, top
    // right, top left. The vertex contract stands in the head of hud_rsm_bar.gdshader.
    const ::godot::Transform2D screen = canvas.screen();
    const int64_t corners = static_cast<int64_t>(places_.size()) * GODOT_RSM_BAR_CORNERS;
    ::godot::PackedVector2Array points;
    ::godot::PackedColorArray colors;
    ::godot::PackedVector2Array uvs;
    ::godot::PackedInt32Array indices;
    points.resize(corners);
    colors.resize(corners);
    uvs.resize(corners);
    indices.resize(static_cast<int64_t>(places_.size()) * GODOT_RSM_QUAD_INDICES);
    int64_t corner = 0;
    int64_t index = 0;
    for (const ActivityBarPlace& place : places_) {
        const auto found = std::find_if(actions_.begin(), actions_.end(),
                                        [&place](const ActivityBarsAction& action) { return action.code == place.action; });
        if (found == actions_.end()) {
            continue;  // draw() refused the frame before a bar without a domain reaches this
        }
        ::godot::Color foot = found->tone;
        foot.a = static_cast<float>(place.lit ? 1.0 : dim_);
        ::godot::Color top = foot.lerp(ink_, static_cast<float>(lift_ + (place.lit ? glow_ : 0.0)));
        top.a = foot.a;  // the lift moves the hue toward the HUD white (OVERLAY_INK), never the cover
        const float left = static_cast<float>(place.x);
        const float right = static_cast<float>(place.x + place.w);
        const float base = static_cast<float>(place.y + place.h);
        const float crown = static_cast<float>(place.y);
        const float height = static_cast<float>(place.qnt);
        const int32_t first = static_cast<int32_t>(corner);
        points.set(corner, screen.xform(frame.xform(::godot::Vector2(left, base))));
        colors.set(corner, foot);
        uvs.set(corner++, ::godot::Vector2(0.0f, 0.0f));
        points.set(corner, screen.xform(frame.xform(::godot::Vector2(right, base))));
        colors.set(corner, foot);
        uvs.set(corner++, ::godot::Vector2(1.0f, 0.0f));
        points.set(corner, screen.xform(frame.xform(::godot::Vector2(right, crown))));
        colors.set(corner, top);
        uvs.set(corner++, ::godot::Vector2(1.0f, height));
        points.set(corner, screen.xform(frame.xform(::godot::Vector2(left, crown))));
        colors.set(corner, top);
        uvs.set(corner++, ::godot::Vector2(0.0f, height));
        for (const int32_t offset : {0, 1, 2, 0, 2, 3}) {
            indices.set(index++, first + offset);
        }
    }
    points.resize(corner);
    colors.resize(corner);
    uvs.resize(corner);
    indices.resize(index);
    shade.lay(canvas, frame, indices, points, colors, uvs);
}

}  // namespace ase::adp::godot
