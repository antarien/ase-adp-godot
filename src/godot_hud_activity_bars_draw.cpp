/**
 * ASE GODOT ADAPTER - HUD ACTIVITY BARS BLOCK
 *
 * @file        godot_hud_activity_bars_draw.cpp
 * @brief       ActivityBars: binds hud.bars and the tokens hud_bars_*, draws the bars, names the action under a touch
 * @description MIG_ASE_SKILL_RSM step B5 and PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5, see godot_hud_activity_bars_draw.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-03
 * @version     00.00.04.00006 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_bars_draw.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_shade_rule.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/** Reads every token of `slots`; false with the first missing name in `failed`. */
bool read_tokens(const UiTheme& theme, std::initializer_list<std::pair<const char*, double*>> slots,
                 std::string& failed) {
    for (const std::pair<const char*, double*>& slot : slots) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    return true;
}

/** The items of hud.bars.`code`.items into `out`, each an item hud.items names; false with the bad one in `failed`. */
bool read_items(const UiTheme& theme, const ::godot::Dictionary& entry, const std::string& code,
                std::vector<std::string>& out, std::string& failed) {
    const ::godot::Variant value = entry.get("items", ::godot::Variant());
    if (value.get_type() != ::godot::Variant::ARRAY) {
        failed = "hud.bars." + code + ".items";
        return false;
    }
    const ::godot::Array list = value;
    out.clear();
    for (int64_t index = 0; index < list.size(); ++index) {
        const ::godot::Variant item = list[index];
        std::string widget;
        std::string id;
        if (item.get_type() == ::godot::Variant::STRING) {
            const ::godot::String text = item;
            id = utf8_of(text);
        }
        if (id.empty() || !theme.item_widget_class(id, widget)) {
            failed = "hud.bars." + code + ".items[" + std::to_string(index) + "]: no item of hud.items";
            return false;
        }
        out.push_back(id);
    }
    return true;
}

}  // namespace

bool ActivityBars::bind(const UiTheme& theme, const ::godot::Dictionary& root, std::string& failed) {
    double text_x = 0.0;
    double text_y = 0.0;
    if (!read_tokens(theme,
                     {{"hud_bars_x", &layout_.x}, {"hud_bars_base", &layout_.base}, {"hud_bars_w", &layout_.w},
                      {"hud_bars_gap", &layout_.gap}, {"hud_bars_unit", &layout_.unit},
                      {"hud_bars_unit_m3", &layout_.unit_m3}, {"hud_bars_h", &layout_.h},
                      {"hud_bars_hit_pad", &layout_.pad}, {"hud_bars_dim_alpha", &dim_}, {"hud_line", &line_},
                      {"hud_bars_text_x", &text_x}, {"hud_bars_text_y", &text_y},
                      {"hud_bars_text_size", &text_size_}, {"hud_bars_text_decimals", &decimals_},
                      {"hud_bars_text_decimals_m3", &decimals_m3_}},
                     failed)) {
        return false;
    }
    double band_text_x = 0.0;
    double band_text_y = 0.0;
    double switch_x = 0.0;
    double switch_y = 0.0;
    double switch_w = 0.0;
    double switch_h = 0.0;
    if (!read_tokens(theme,
                     {{"hud_band_bars_x", &band_layout_.x}, {"hud_band_bars_base", &band_layout_.base},
                      {"hud_band_bars_w", &band_layout_.w}, {"hud_band_bars_gap", &band_layout_.gap},
                      {"hud_band_bars_unit", &band_layout_.unit}, {"hud_band_bars_unit_m3", &band_layout_.unit_m3},
                      {"hud_band_bars_h", &band_layout_.h},
                      {"hud_band_bars_hit_pad", &band_layout_.pad}, {"hud_band_bars_text_x", &band_text_x},
                      {"hud_band_bars_text_y", &band_text_y}, {"hud_band_switch_x", &switch_x},
                      {"hud_band_switch_y", &switch_y}, {"hud_band_switch_w", &switch_w},
                      {"hud_band_switch_h", &switch_h}, {"hud_band_switch_text_size", &switch_text_size_},
                      {"hud_band_switch_text_dy", &switch_text_dy_}, {"hud_band_switch_alpha", &switch_alpha_}},
                     failed)) {
        return false;
    }
    if (!theme.color("OVERLAY_INK", ink_)) {
        failed = "OVERLAY_INK";
        return false;
    }
    if (!theme.color("OVERLAY_SHADOW", ground_)) {
        failed = "OVERLAY_SHADOW";
        return false;
    }
    ground_.a = static_cast<float>(switch_alpha_);
    text_at_ = ::godot::Vector2(static_cast<float>(text_x), static_cast<float>(text_y));
    band_text_at_ = ::godot::Vector2(static_cast<float>(band_text_x), static_cast<float>(band_text_y));
    switch_ = ::godot::Rect2(static_cast<float>(switch_x), static_cast<float>(switch_y), static_cast<float>(switch_w),
                             static_cast<float>(switch_h));
    // The words of the switch, by GODOT_RSM_BAND_*: the content a tap turns the band to.
    words_.clear();
    words_.resize(2u);
    for (const std::pair<uint32_t, const char*>& word : std::initializer_list<std::pair<uint32_t, const char*>>{
             {GODOT_RSM_BAND_SLOTS, "band.slots"}, {GODOT_RSM_BAND_BARS, "band.bars"}}) {
        std::string text;
        if (!plain_word(theme, word.second, text, failed) || !words_[word.first].bind_label(theme, failed) ||
            !words_[word.first].set(text, failed)) {
            return false;
        }
    }

    // hud.bars: one entry per action code BDI_CONST_ACTION_*, its domain tone and the tools whose holding lights it.
    ::godot::Dictionary hud;
    ::godot::Dictionary bars;
    if (!read_section(root, "hud", hud) || !read_section(hud, "bars", bars)) {
        failed = "hud.bars";
        return false;
    }
    actions_.clear();
    cubic_.clear();
    const ::godot::Array keys = bars.keys();
    for (int64_t index = 0; index < keys.size(); ++index) {
        const ::godot::String key = keys[index];
        if (key.begins_with("_")) {
            continue;
        }
        const std::string code = utf8_of(key);
        ::godot::Dictionary entry;
        ::godot::String tone;
        ActivityBarsAction action;
        if (!key.is_valid_int() || key.to_int() < 0 || key.to_int() >= static_cast<int64_t>(GODOT_RSM_ACTION_NONE)) {
            failed = "hud.bars." + code + ": no action code";
            return false;
        }
        if (!read_section(bars, code.c_str(), entry) || !read_text(entry, "tone", tone) ||
            !theme.tone(utf8_of(tone), action.tone)) {
            failed = "hud.bars." + code + ".tone";
            return false;
        }
        if (!read_items(theme, entry, code, action.items, failed)) {
            return false;
        }
        // THE QUANTITY COMES IN THE UNIT OF THE WORKING MODULE (litres, cuts, cubic metres): measure names it, and
        // the height of one quantity is the SHA token of that measure (hud_bars_unit, hud_bars_unit_m3)
        ::godot::String measure;
        if (!read_text(entry, "measure", measure) || (measure != "units" && measure != "m3")) {
            failed = "hud.bars." + code + ".measure";
            return false;
        }
        action.measure = utf8_of(measure);
        action.code = static_cast<uint32_t>(key.to_int());
        if (measure == "m3") {
            cubic_.push_back(action.code);
        }
        actions_.push_back(action);
    }
    if (actions_.empty()) {
        failed = "hud.bars: no action";
        return false;
    }
    if (!data_.bind_data(theme, failed)) {
        return false;
    }
    // THE LOOK OF A BAR: hud_rsm_bar.gdshader with the uniforms of its tokens. A shader that does not load leaves
    // the shade not ready (load_plant_shader logs it), and the bars are drawn flat through the pen.
    double edge = 0.0;
    double grid_line = 0.0;
    double grid_alpha = 0.0;
    if (!read_tokens(theme,
                     {{"hud_rsm_bar_lift", &lift_}, {"hud_rsm_bar_glow", &glow_}, {"hud_rsm_bar_edge", &edge},
                      {"hud_rsm_bar_grid_line", &grid_line}, {"hud_rsm_bar_grid_alpha", &grid_alpha}},
                     failed)) {
        return false;
    }
    material_.unref();
    const ::godot::Ref<::godot::Shader> shader = load_plant_shader(GODOT_RSM_BAR_SHADER_FILE);
    if (shader.is_valid()) {
        material_.instantiate();
        material_->set_shader(shader);
        material_->set_shader_parameter("bar_edge", edge);
        material_->set_shader_parameter("bar_grid_line", grid_line);
        material_->set_shader_parameter("bar_grid_alpha", grid_alpha);
    }
    // the milestone strip and the record line over the bars of the band (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7)
    if (!goal_.bind(theme, failed) || !sess_.bind(theme, failed)) {
        return false;
    }
    places_.clear();
    drawn_ = false;
    switch_drawn_ = false;
    drawn_layout_ = &layout_;
    return true;
}

void ActivityBars::step(const std::vector<ActivityBar>& bars, double wall, bool needs_slots, bool inventory_empty,
                        bool time_under) {
    activity_bars_order(bars, GODOT_RSM_BARS_MAX, ordered_);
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
    activity_bars_order(now.bars, GODOT_RSM_BARS_MAX, ordered_);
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
    // GODOT_RSM_BARS_MAX places stand before the first slice of the led figure too, so the row is seen; a bar grows
    // on its dash once the port names its slice. The switch stands only beside bars: without one the band has
    // nothing to turn to (activity_band_step). It yields to a verb chip of the hand over it (B1020): drawn over the
    // chip it would take the chip's tap, so where one overlaps it the switch is neither drawn nor hit.
    const ActivityRect toggle{switch_.position.x, switch_.position.y, switch_.size.x, switch_.size.y};
    if (switch_turns_ && !places_.empty() && !activity_switch_covered(toggle, now.covers)) {
        draw_toggle(canvas, frame, band_.shows);
    }
    const ActivityBarsLayout& row = *drawn_layout_;
    canvas.draw_set_transform_matrix(frame);
    // one flat dash per place, as an empty volume bar of the prototype stands: the row reads as its 20 places
    for (uint32_t slot = 0; slot < GODOT_RSM_BARS_MAX; ++slot) {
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
        text.at = band ? band_text_at_ : text_at_;
        text.size = text_size_;
        text.anchor = GODOT_TEXT_ANCHOR_START;
        text.color = ink_;
        text.opacity = 1.0;
        text.still = true;
        data_.draw(canvas, frame, text);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    // THE GOAL OF THE LIT ACTION over the bars of the band (step 7): the strip of its practice, the line of its record
    ActivityGoalFrame goal_now;
    goal_now.goals = &now.goals;
    goal_now.lit = &lit_;
    goal_now.cubic = &cubic_;
    goal_now.row = &row;
    goal_now.row_w = static_cast<double>(GODOT_RSM_BARS_MAX) * (row.w + row.gap) - row.gap;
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
