/**
 * ASE GODOT ADAPTER - HUD HAND SLOT
 *
 * @file        godot_hud_hand_slot.cpp
 * @brief       The hand at the foot of the view: binds its measures, words and looks, readies its lines, answers a tap
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, see godot_hud_hand_slot.hpp. The drawing of the hand, the
 *              divider and the lines beside the thing, with the lane they keep free of the resting thumbs on a touch
 *              surface (PLAN_ASE_VIVARIUM_LANDSCAPE E30, E35, E36), stands in godot_hud_hand_slot_draw.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-28
 * @version     00.00.21.00030 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_hand_slot.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_raster.hpp>
#include <ase/adp/godot/godot_vivarium_watch.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <godot_cpp/variant/string.hpp>

#include <initializer_list>

namespace ase::adp::godot {

namespace {

::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

}  // namespace

bool HandSlot::bind(const UiTheme& theme, std::string& failed) {
    theme_ = &theme;
    looks_.clear();
    sprites_.clear();
    place_ = HandThingPlace();
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_hand_x", &hand_x_},
             {"hud_hand_y", &hand_y_},
             {"hud_hand_radius", &radius_},
             {"hud_hand_fill_alpha", &fill_alpha_},
             {"hud_hand_empty_fill_alpha", &empty_fill_alpha_},
             {"hud_hand_art", &art_},
             {"hud_hand_box", &box_},
             {"hud_hand_hit_radius", &hit_radius_},
             {"hud_hand_line", &line_},
             {"hud_hand_hot_line", &hot_line_},
             {"hud_hand_empty_line", &empty_line_},
             {"hud_hand_empty_dash", &dash_},
             {"hud_hand_empty_gap", &dash_gap_},
             {"hud_hand_empty_glyph_size", &empty_glyph_size_},
             {"hud_hand_empty_label_dy", &empty_label_dy_},
             {"hud_hand_empty_label_size", &empty_label_size_},
             {"hud_hand_hint_y", &hint_y_},
             {"hud_hand_hint_size", &hint_size_},
             {"hud_hand_count_dx", &count_dx_},
             {"hud_hand_count_size", &count_size_},
             {"hud_hand_divider_y", &divider_y_},
             {"hud_hand_divider_left_from", &left_from_},
             {"hud_hand_divider_left_to", &left_to_},
             {"hud_hand_divider_right_from", &right_from_},
             {"hud_hand_divider_right_to", &right_to_},
             {"hud_hand_divider_line", &divider_line_},
             {"hud_figure_stick_zone_x", &stick_zone_x_},
             {"hud_figure_stick_zone_w", &stick_zone_w_},
             {"hud_figure_orbit_zone_x", &orbit_zone_x_},
             {"hud_figure_stick_rest_y", &stick_rest_y_},
             {"hud_figure_orbit_rest_y", &orbit_rest_y_},
             {"hud_figure_stick_radius", &stick_radius_},
             {"hud_figure_orbit_cross_reach", &cross_reach_},
             {"hud_figure_stick_rest_x", &stick_rest_x_},
             {"hud_figure_orbit_rest_x", &orbit_rest_x_},
             {"hud_hand_title_x", &title_x_},
             {"hud_hand_title_y", &title_y_},
             {"hud_hand_title_size", &title_size_},
             {"hud_hand_hint_line_y", &hint_line_y_},
             {"hud_hand_hint_line_size", &hint_line_size_},
             {"hud_hand_case_y", &case_y_},
             {"hud_hand_case_size", &case_size_},
             {"hud_hand_reading_x", &reading_x_},
             {"hud_hand_reading_label_y", &label_y_},
             {"hud_hand_reading_label_size", &label_size_},
             {"hud_hand_reading_value_y", &value_y_},
             {"hud_hand_reading_value_size", &value_size_},
             {"hud_hand_put_away_x", &stow_x_},
             {"hud_hand_put_away_y", &stow_y_},
             {"hud_hand_put_away_size", &stow_size_},
             {"hud_hand_put_away_label_y", &stow_label_y_},
             {"hud_hand_put_away_label_size", &stow_label_size_},
             {"hud_hand_put_away_hit_x", &stow_hit_x_},
             {"hud_hand_put_away_hit_y", &stow_hit_y_},
             {"hud_hand_put_away_hit_w", &stow_hit_w_},
             {"hud_hand_put_away_hit_h", &stow_hit_h_},
             {"hud_text_warm_glyphs", &warm_budget_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{{"OVERLAY_INK_SOFT", &soft_},
                                                                       {"OVERLAY_INK_FAINT", &faint_},
                                                                       {"OVERLAY_HAND_EMPTY", &empty_},
                                                                       {"DOMAIN_LIFE", &hot_},
                                                                       {"DOMAIN_ALERT", &refuse_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{{"hand_free", &hand_free_},
                                                                             {"hint_rest", &hint_rest_},
                                                                             {"stow", &stow_},
                                                                             {"stack_count", &stack_count_}}) {
        if (!theme.words(slot.first, *slot.second)) {
            failed = std::string("texts.hud.") + slot.first;
            return false;
        }
    }
    if (!bind_word_icon(theme, "hand_glyph", hand_icon_, failed) ||
        !bind_word_icon(theme, "stow_glyph", stow_icon_, failed) || !title_text_.bind_title(theme, failed) ||
        !hint_text_.bind_label(theme, failed) || !label_text_.bind_label(theme, failed) ||
        !stow_text_.bind_label(theme, failed) || !free_text_.bind_label(theme, failed) ||
        !rest_text_.bind_label(theme, failed) || !count_text_.bind_data(theme, failed) ||
        !case_text_.bind_data(theme, failed) || !value_text_.bind_data(theme, failed) || !mode_.bind(theme, failed)) {
        return false;
    }
    const std::vector<uint32_t>& levels = theme.spec().levels;
    if (levels.size() < 3) {
        failed = "hud.perception.levels";
        return false;
    }
    level_words_ = levels[0];
    level_detail_ = levels[2];
    return true;
}

const HandItemLook* HandSlot::look(const std::string& id, std::string& failed) {
    for (const std::pair<std::string, HandItemLook>& entry : looks_) {
        if (entry.first == id) {
            return &entry.second;
        }
    }
    HandItemLook made;
    const std::string stem = "hud_item_" + id;
    ::godot::String text;
    if (!theme_->token_text(stem + "_tone", text)) {
        failed = stem + "_tone";
        return nullptr;
    }
    const std::string tone = text.utf8().get_data();
    if (!theme_->tone(tone, made.tone)) {
        failed = "DOMAIN_" + tone;
        return nullptr;
    }
    if (!theme_->token_text(stem + "_hold", text)) {
        failed = stem + "_hold";
        return nullptr;
    }
    const std::string hold = text.utf8().get_data();
    if (hold != GODOT_HUD_ITEM_HOLD_NONE && !theme_->words(hold, made.hold)) {
        failed = "texts.hud." + hold;
        return nullptr;
    }
    const std::string name = std::string(GODOT_HUD_WORD_ITEM_HEAD) + id + GODOT_HUD_WORD_ITEM_TAIL;
    const std::string case_key = std::string(GODOT_HUD_WORD_ITEM_HEAD) + id + GODOT_HUD_WORD_ITEM_CASE;
    if (!theme_->words(name, made.name)) {
        failed = "texts.hud." + name;
        return nullptr;
    }
    if (!theme_->words(case_key, made.case_words)) {
        failed = "texts.hud." + case_key;
        return nullptr;
    }
    looks_.emplace_back(id, made);
    return &looks_.back().second;
}

const UiItemSprite* HandSlot::sprite(const std::string& art, std::string& failed) {
    for (const std::pair<std::string, UiItemSprite>& entry : sprites_) {
        if (entry.first == art) {
            return &entry.second;
        }
    }
    UiItemSprite drawing;
    if (theme_ == nullptr || !drawing.bind(*theme_, failed) || !drawing.set(art, failed)) {
        return nullptr;
    }
    sprites_.emplace_back(art, drawing);
    return &sprites_.back().second;
}

void HandSlot::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // Every line of the hand is readied at its raster before it first shows: the reading's value appears with the
    // first act, and its first draw built the face's raster size in that frame, 71.3 ms (P0692, run p0692-split),
    // and rastered the letters of the label and value, 40.1 ms (run p0692-warm). The glyphs come a few per frame,
    // one budget for every line of the hand, so readying spreads over the frames of the rest before the act.
    // THE ORDER IS THE ORDER OF SHOWING: the lines of the rest first (the empty hand's word and the rest hint), as
    // the first frame that draws the hand is a rest frame, then the lines the act first shows (the reading's value
    // and label, the name, the instruction), then the remaining lines of the thing. With the rest lines last the
    // first rest frame drew them unreadied (run 20261202-184952: draw_inventory_cpu_usec 53418, hand 51180,
    // hand_warm 23597), since readying begins before the hand shows and their own draw is no longer the first one.
    // The value stays ahead of the act (run p0692-budget: value 68.9 ms, of it shaping 34.5 ms, in the act frame,
    // while readying cost at most 1.2 ms a frame).
    // READYING BEGINS BEFORE THE HAND SHOWS (P0777): VivariumHud calls this in every frame its inventory layer is
    // not drawn, under the start screen and in the arrival, so the first rest frame finds the lines ready (VM100
    // v00.81.28.04078: draw_inventory_hand_warm 37526 usec at 16:23:05, the first frame that drew the hand).
    // THE BUDGET IS THE FRAME'S (P0777): SHA's --ase-hud-text-warm-glyphs, or what the trail left of it in a frame
    // that readies the arrival too; the shaping of a line's sample is sliced by it as its raster is (UiTextBlock::warm).
    // THE HAND GLYPH FIRST (B1754): the VM100 window run of v00.119.39.05989 (gdunit_20261203-145521) drew the empty
    // hand at a median of 107 usec and a spike of 36618, of it draw_inventory_hand_art 34819 and text at most 296: the
    // glyph of the empty hand was rastered by its first draw, since only the text lines were readied here. It goes
    // before them, as the first frame that draws the hand is a rest frame showing it. UiIcon::draw takes the glyph at
    // hud_raster and shapes its advance there once per size (UiIcon::width_at); asking that advance here shapes and
    // rasters the glyph at that size ahead of the draw, which then finds it measured. One glyph of the budget.
    const uint64_t warm_start = thread_cpu_usec();
    if (budget > 0) {
        const double glyph_raster =
            static_cast<double>(hud_raster(canvas.screen() * frame, empty_glyph_size_));
        (void)hand_icon_.advance(glyph_raster);
        --budget;
    }
    for (const std::pair<UiTextBlock*, double>& line : std::initializer_list<std::pair<UiTextBlock*, double>>{
             {&free_text_, empty_label_size_},
             {&rest_text_, hint_size_},
             {&value_text_, value_size_},
             {&label_text_, label_size_},
             {&title_text_, title_size_},
             {&hint_text_, hint_line_size_},
             {&case_text_, case_size_},
             {&count_text_, count_size_},
             {&stow_text_, stow_label_size_}}) {
        line.first->warm(canvas, frame, line.second, budget);
    }
    mode_.warm(canvas, frame, budget);
    cost_.warm_usec = thread_cpu_usec() - warm_start;
}

void HandSlot::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

std::string HandSlot::hit(const ::godot::Vector2& point, std::string& key) const {
    key.clear();
    if (place_.key.empty()) {
        return std::string();
    }
    const std::string verb = mode_.hit(point, key);
    if (!verb.empty()) {
        return verb;
    }
    if (place_.stow.has_point(point)) {
        return GODOT_HUD_ACT_STOW;
    }
    if (static_cast<double>(point.distance_to(at(hand_x_, hand_y_))) < hit_radius_) {
        if (pours_) {
            return GODOT_HUD_ACT_POUR;
        }
        key = place_.key;
        return GODOT_HUD_ACT_ITEM;
    }
    return std::string();
}

}  // namespace ase::adp::godot
