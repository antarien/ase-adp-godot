/**
 * ASE GODOT ADAPTER - HUD HAND SLOT DRAWING
 *
 * @file        godot_hud_hand_slot_draw.cpp
 * @brief       HandSlot: draws the hand, the divider and the lines beside the thing, clear of the resting thumbs
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4 and PLAN_ASE_VIVARIUM_LANDSCAPE E30, E35, E36, see
 *              godot_hud_hand_slot.hpp. On a touch surface the divider ends at the thumb zones, and the lines of a
 *              held thing move toward the middle or hide where they would reach into a resting stick or cross
 *              (operator 2026-12-28 05:33: the thumb place is fixed, the movable element gives way or hides by
 *              context). The binding of every token, the readying of the lines and the tap stand in
 *              godot_hud_hand_slot.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_hand_slot.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_chip.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_vivarium_watch.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include <initializer_list>

namespace ase::adp::godot {

namespace {

::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

::godot::Color faded(const ::godot::Color& color, double alpha) {
    ::godot::Color out = color;
    out.a = static_cast<float>(static_cast<double>(color.a) * alpha);
    return out;
}

// The CPU time of the drawing thread since `mark`, moving `mark` to now (P0692).
uint64_t since(uint64_t& mark) {
    const uint64_t now = thread_cpu_usec();
    const uint64_t spent = now - mark;
    mark = now;
    return spent;
}

}  // namespace

bool HandSlot::say(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                   const std::vector<HudRun>& runs, double x, double y, double size, double anchor,
                   const ::godot::Color& color, std::string& failed) {
    if (!block.set(runs, failed)) {
        return false;
    }
    const double wide = block.width(canvas, frame, size);
    if (!hand_lane_x(lane_, anchor, wide, y, size, x)) {
        return true;  // no room in the column beside the thumb: hidden while the thing is held
    }
    UiTextPlace place;
    place.at = at(x, y);
    place.size = size;
    place.anchor = anchor;
    place.color = color;
    place.opacity = 1.0;
    block.draw(canvas, frame, place);
    cost_.shape_usec += block.shape_usec();
    canvas.draw_set_transform_matrix(frame);
    // the word's box as drawn: its run from the anchor over the cap height above the baseline
    drawn_.push_back(::godot::Rect2(static_cast<float>(x - wide * anchor), static_cast<float>(y - size),
                                    static_cast<float>(wide), static_cast<float>(size)));
    return true;
}

bool HandSlot::with_thing(UiPen& canvas, const ::godot::Transform2D& frame, const HandSlotFrame& now,
                          const HandThing& thing, std::string& failed) {
    uint64_t mark = thread_cpu_usec();
    const HandItemLook* item = look(thing.id, failed);
    const UiItemSprite* drawing = sprite(thing.art, failed);
    if (item == nullptr || drawing == nullptr) {
        return false;
    }
    cost_.look_usec = since(mark);
    const ::godot::Vector2 hand = at(hand_x_, hand_y_);
    const ::godot::PackedVector2Array corners = hud_hex_points(hand, radius_);
    ::godot::PackedVector2Array outline = corners;
    outline.push_back(corners[0]);
    canvas.draw_colored_polygon(corners, faded(item->tone, fill_alpha_));
    // hand(): stroke hc||c at 1.4 either way; only the empty hand thickens to 1.3 when it is a target.
    canvas.draw_polyline(outline, now.hot ? (now.hot_bad ? refuse_ : hot_) : item->tone,
                         static_cast<float>(line_), true);
    UiItemSpritePlace fit;
    fit.centre = hand;
    fit.box = art_;
    fit.level = thing.level;  // the bridge's level: the water from o.fill, the sap above hud_item_sap_from
    fit.opacity = 1.0;
    drawing->draw(canvas, frame, fit);
    canvas.draw_set_transform_matrix(frame);

    const double side = ::ase::math::max(drawing->view_width(), drawing->view_height());
    place_.key = thing.key;
    place_.k = side > 0.0 ? box_ / side : 0.0;
    place_.box = ::godot::Rect2(static_cast<float>(hand_x_ - box_ / 2.0), static_cast<float>(hand_y_ - box_ / 2.0),
                                static_cast<float>(box_), static_cast<float>(box_));
    pours_ = now.mode == GODOT_HUD_MODE_WATER;
    cost_.art_usec = since(mark);

    std::vector<HudRun> runs;
    if (thing.stack && thing.count > 1) {
        runs = stack_count_;
        // Named for the whole block, as in HandMode::water: a list built inside the || chain dies at its end.
        const std::vector<HudPortValue> count_values{HudPortValue{"n", hud_whole(thing.count)}};
        if (!fill_words(runs, count_values, failed) ||
            !say(canvas, frame, count_text_, runs, hand_x_ + count_dx_, hand_y_ + count_dx_, count_size_,
                 GODOT_TEXT_ANCHOR_START, item->tone, failed)) {
            return false;
        }
    }

    // The stow button.
    stow_icon_.draw(canvas, frame, at(stow_x_, stow_y_), stow_size_, soft_, 1.0);
    canvas.draw_set_transform_matrix(frame);
    if (!say(canvas, frame, stow_text_, stow_, stow_x_, stow_label_y_, stow_label_size_, GODOT_TEXT_ANCHOR_MIDDLE,
             faint_, failed)) {
        return false;
    }
    place_.stow = ::godot::Rect2(static_cast<float>(stow_hit_x_), static_cast<float>(stow_hit_y_),
                                 static_cast<float>(stow_hit_w_), static_cast<float>(stow_hit_h_));
    cost_.stow_usec = since(mark);

    // What the mode adds, and the lines beside the hand.
    HandLines lines;
    if (!mode_.draw(canvas, frame, now, thing, *item, lines, failed)) {
        return false;
    }
    cost_.mode_usec = since(mark);
    for (const std::pair<std::string, UiHexChipPlace>& chip : mode_.verb_places()) {
        // The square round the hexagon the mode drew: the probe taps its centre, which hit() answers.
        const float r = static_cast<float>(chip.second.radius);
        place_.verbs.emplace_back(chip.first, ::godot::Rect2(chip.second.centre.x - r, chip.second.centre.y - r,
                                                             r * 2.0f, r * 2.0f));
    }
    since(mark);  // the verb squares above belong to no line: each line below counts from here
    if (!say(canvas, frame, title_text_, item->name, title_x_, title_y_, title_size_, GODOT_TEXT_ANCHOR_START,
             item->tone, failed)) {
        return false;
    }
    cost_.title_usec = since(mark);
    if (!say(canvas, frame, hint_text_, lines.hint, title_x_, hint_line_y_, hint_line_size_, GODOT_TEXT_ANCHOR_START,
             soft_, failed)) {
        return false;
    }
    cost_.hint_usec = since(mark);
    // The case line is a developer text (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 R4): only while debug is on.
    if (now.debug_on && now.level >= level_detail_ && !lines.case_words.empty() &&
        !say(canvas, frame, case_text_, lines.case_words, title_x_, case_y_, case_size_, GODOT_TEXT_ANCHOR_START,
             faint_, failed)) {
        return false;
    }
    cost_.case_usec = since(mark);
    if (lines.label.empty()) {
        return true;
    }
    if (!say(canvas, frame, label_text_, lines.label, reading_x_, label_y_, label_size_, GODOT_TEXT_ANCHOR_END, soft_,
             failed)) {
        return false;
    }
    const uint64_t label_end = thread_cpu_usec();
    const bool read = lines.value.empty() || say(canvas, frame, value_text_, lines.value, reading_x_, value_y_,
                                                 value_size_, GODOT_TEXT_ANCHOR_END, item->tone, failed);
    cost_.value_usec = thread_cpu_usec() - label_end;
    cost_.reading_usec = since(mark);
    return read;
}

bool HandSlot::without_thing(UiPen& canvas, const ::godot::Transform2D& frame,
                             const HandSlotFrame& now, std::string& failed) {
    // THE EMPTY HAND WRITES ITS PARTS TOO (P0777): the rest frame of VM100 at 12:22:55 on 2026-12-03 cost
    // draw_inventory_hand 37148 usec while every part it names stood at 0 (shape 148, warm 17), since only the held
    // thing wrote its parts. art_usec takes the hexagon, its dashes and the hand glyph; text_usec the free word and
    // the rest hint, so the next run names which of the two holds the cost.
    uint64_t mark = thread_cpu_usec();
    const ::godot::Vector2 hand = at(hand_x_, hand_y_);
    const ::godot::PackedVector2Array corners = hud_hex_points(hand, radius_);
    ::godot::PackedVector2Array outline = corners;
    outline.push_back(corners[0]);
    canvas.draw_colored_polygon(corners, faded(empty_, empty_fill_alpha_));
    const ::godot::Color ink = now.hot ? (now.hot_bad ? refuse_ : hot_) : faint_;
    if (now.hot) {
        canvas.draw_polyline(outline, ink, static_cast<float>(hot_line_), true);
    } else {
        svg_dash_points(canvas, outline, ink, empty_line_, dash_, dash_gap_);
    }
    hand_icon_.draw(canvas, frame, hand, empty_glyph_size_, ink, 1.0);
    canvas.draw_set_transform_matrix(frame);
    drawn_.push_back(::godot::Rect2(static_cast<float>(hand_x_ - radius_), static_cast<float>(hand_y_ - radius_),
                                    static_cast<float>(radius_ + radius_), static_cast<float>(radius_ + radius_)));
    cost_.art_usec = since(mark);
    if (!say(canvas, frame, free_text_, hand_free_, hand_x_, hand_y_ + empty_label_dy_, empty_label_size_,
             GODOT_TEXT_ANCHOR_MIDDLE, faint_, failed)) {
        cost_.text_usec = since(mark);
        return false;
    }
    const bool hinted = now.mode != GODOT_HUD_MODE_REST || now.level != level_words_ || now.toast_posted ||
                        say(canvas, frame, rest_text_, hint_rest_, hand_x_, hint_y_, hint_size_,
                            GODOT_TEXT_ANCHOR_MIDDLE, faint_, failed);
    cost_.text_usec = since(mark);
    return hinted;
}

HandLane HandSlot::thumbs() const {
    // ON A TOUCH SURFACE THE THUMBS REST AT THEIR PLACES (operator 2026-12-28 05:33): the zones end E30 and move the
    // held lines, the discs move or hide what else would stand under a thumb; without touch there are neither
    const ::godot::DisplayServer* display = ::godot::DisplayServer::get_singleton();
    HandLane lane;
    lane.touch = display != nullptr && display->is_touchscreen_available();
    lane.lo = lane.touch ? stick_zone_x_ + stick_zone_w_ : ase::math::min(left_from_, right_from_);
    lane.hi = lane.touch ? orbit_zone_x_ : ase::math::max(left_to_, right_to_);
    lane.left_end = left_to_;
    lane.right_start = right_from_;
    lane.stick_x = stick_rest_x_;
    lane.stick_y = stick_rest_y_;
    lane.orbit_x = orbit_rest_x_;
    lane.orbit_y = orbit_rest_y_;
    lane.reach = stick_radius_;
    lane.cross_reach = cross_reach_;
    return lane;
}

bool HandSlot::draw(UiPen& canvas, const ::godot::Transform2D& frame, const HandSlotFrame& now,
                    std::string& failed) {
    place_ = HandThingPlace();  // the thing and its stow button: nothing drawn yet in this frame
    pours_ = false;
    cost_ = HandSlotCost();
    drawn_.clear();
    canvas.draw_set_transform_matrix(frame);
    // ON A TOUCH SURFACE THE DIVIDER ENDS AT THE THUMB ZONES (mockup VIVARIUM_PHASE_06_HUD_LANDSCAPE_V2 E30, lo = zone,
    // hi = S.w - zone; operator 2026-12-28 05:33: the thumb place is fixed, the movable element gives way): its place
    // stays where hud_hand_divider_left_from and _right_to put it, only the part over a resting stick or cross is not
    // drawn; without touch there are no zones and the whole line stands
    lane_ = thumbs();
    const double lo = lane_.lo;
    const double hi = lane_.hi;
    for (const std::pair<double, double>& span :
         std::initializer_list<std::pair<double, double>>{{left_from_, left_to_}, {right_from_, right_to_}}) {
        const double from = ase::math::max(lo, ase::math::min(hi, ase::math::min(span.first, span.second)));
        const double to = ase::math::max(lo, ase::math::min(hi, ase::math::max(span.first, span.second)));
        if (to > from) {
            canvas.draw_line(at(from, divider_y_), at(to, divider_y_), faint_, static_cast<float>(divider_line_));
            const double half = divider_line_ * GODOT_HALF;
            drawn_.push_back(::godot::Rect2(static_cast<float>(from), static_cast<float>(divider_y_ - half),
                                            static_cast<float>(to - from), static_cast<float>(half + half)));
        }
    }
    int64_t budget = warm_glyphs();  // while the inventory draws, the hand readies with the frame's whole budget
    ready(canvas, frame, budget);
    const bool held = now.thing != nullptr && !now.dragged;
    // a held thing's lines clear the resting thumbs on touch, toward the middle or hidden (hand_lane_x); the empty
    // hand's word and rest hint stand in the middle and keep their place; a moved line yields to the standing toast
    lane_.on = held && lane_.touch;
    lane_.toast_left = now.toast.position.x;
    lane_.toast_top = now.toast.position.y;
    lane_.toast_right = now.toast.position.x + now.toast.size.x;
    lane_.toast_bottom = now.toast.position.y + now.toast.size.y;
    mode_.clear_lane(lane_);
    uint64_t mark = thread_cpu_usec();
    const bool drawn = held ? with_thing(canvas, frame, now, *now.thing, failed)
                            : without_thing(canvas, frame, now, failed);
    if (held) {
        // The lines beside the hand end with_thing on several returns; their share is the rest of its time.
        const uint64_t whole = since(mark);
        const uint64_t parts = cost_.look_usec + cost_.art_usec + cost_.stow_usec + cost_.mode_usec;
        cost_.text_usec = whole > parts ? whole - parts : 0;
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    return drawn;
}

}  // namespace ase::adp::godot
