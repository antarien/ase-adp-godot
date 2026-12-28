/**
 * ASE GODOT ADAPTER - HUD BELT HOLSTER
 *
 * @file        godot_hud_belt_holster.cpp
 * @brief       The slot row across the foot of the screen, its half arc and its holsters, one tool each
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.7, PLAN_ASE_VIVARIUM_LANDSCAPE place correction K8, see
 *              godot_hud_belt_holster.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-09
 * @version     00.00.21.00023 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_belt_holster.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/rect2.hpp>

#include <initializer_list>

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

/** Reads every colour of `slots`; false with the first unknown name in `failed`. */
bool read_colors(const UiTheme& theme, std::initializer_list<std::pair<const char*, ::godot::Color*>> slots,
                 std::string& failed) {
    for (const std::pair<const char*, ::godot::Color*>& slot : slots) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    return true;
}

::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

/** The square of side twice `half` about `middle`. */
::godot::Rect2 square(const ::godot::Vector2& middle, double half) {
    return ::godot::Rect2(middle - at(half, half), at(half + half, half + half));
}

}  // namespace

std::string BeltHolster::place_name(size_t slot) {
    return std::string(GODOT_HUD_CONTAINER_BELT) + std::to_string(slot);
}

bool BeltHolster::is_place(const char* place) {
    if (place == nullptr) {
        return false;
    }
    const std::string name(place);
    const std::string word(GODOT_HUD_CONTAINER_BELT);
    if (name.size() <= word.size() || name.compare(0, word.size(), word) != 0) {
        return false;
    }
    return name.find_first_not_of("0123456789", word.size()) == std::string::npos;
}

bool BeltHolster::bind(const UiTheme& theme, std::string& failed) {
    double x1 = 0.0;
    double y1 = 0.0;
    double x2 = 0.0;
    double y2 = 0.0;
    double fill_alpha = 0.0;
    double count = 0.0;
    double scale = 0.0;
    if (!read_tokens(theme,
                     {{"hud_belt_line", &strap_line_}, {"hud_belt_stitch_line", &stitch_line_},
                      {"hud_belt_stitch_dash", &stitch_dash_}, {"hud_belt_stitch_gap", &stitch_gap_},
                      {"hud_belt_1_x", &x1}, {"hud_belt_1_y", &y1}, {"hud_belt_2_x", &x2}, {"hud_belt_2_y", &y2},
                      {"hud_belt_count", &count}, {"hud_belt_group_scale", &scale},
                      {"hud_belt_slot_gap", &slot_gap_}, {"hud_belt_arc_y", &arc_y_},
                      {"hud_belt_arc_sag", &arc_sag_}, {"hud_belt_arc_reach", &arc_reach_},
                      {"hud_belt_holster_half", &half_}, {"hud_belt_holster_radius", &radius_},
                      {"hud_belt_holster_fill_alpha", &fill_alpha}, {"hud_belt_holster_line", &line_},
                      {"hud_belt_holster_hot_line", &hot_line_}, {"hud_belt_empty_dash", &empty_dash_},
                      {"hud_belt_empty_gap", &empty_gap_}, {"hud_belt_art", &art_}, {"hud_belt_box", &box_},
                      {"hud_drop_belt_radius", &drop_radius_}},
                     failed) ||
        !read_colors(theme,
                     {{"BELT_STRAP", &strap_ink_}, {"BELT_STRAP_SHADE", &shade_ink_}, {"HOLSTER_GROUND", &ground_},
                      {"HOLSTER_EDGE", &edge_}, {"OVERLAY_INK_FAINT", &empty_}, {"DOMAIN_LIFE", &life_},
                      {"DOMAIN_ALERT", &alert_}},
                     failed)) {
        return false;
    }
    if (count < 1.0) {
        failed = "hud_belt_count";
        return false;
    }
    if (scale <= 0.0) {
        failed = "hud_belt_group_scale";
        return false;
    }
    // The sizes without a place row of their own shrink here by the group factor, with the rest of the group.
    stitch_dash_ *= scale;
    stitch_gap_ *= scale;
    empty_dash_ *= scale;
    empty_gap_ *= scale;
    drop_radius_ *= scale;
    ground_.a = static_cast<float>(fill_alpha);
    // The count arrives from a place row as a real number: the nearest whole slot count.
    const size_t slots = static_cast<size_t>(count + GODOT_HALF);
    if (!lay_out(at(x1, y1), at(x2, y2), slots, failed)) {
        return false;
    }
    theme_ = &theme;
    sprites_.clear();
    return true;
}

bool BeltHolster::lay_out(const ::godot::Vector2& inner_left, const ::godot::Vector2& inner_right, size_t count,
                          std::string& failed) {
    // The names stay as they are while the count stays, so a place over() handed out outlives a rebind.
    if (names_.size() != count) {
        names_.clear();
        names_.reserve(count);
        for (size_t slot = 0; slot < count; ++slot) {
            names_.push_back(place_name(slot));
        }
    }
    held_.assign(count, std::string());
    at_.clear();
    at_.reserve(count);
    const double step = half_ + half_ + slot_gap_;
    double left = inner_left.x;
    double right = inner_right.x;
    for (size_t slot = 0; slot < count; ++slot) {
        const size_t outward = slot / 2;
        if (slot % 2 == 0) {
            at_.push_back(at(inner_left.x - static_cast<double>(outward) * step, inner_left.y));
            left = ase::math::min(left, static_cast<double>(at_.back().x));
        } else {
            at_.push_back(at(inner_right.x + static_cast<double>(outward) * step, inner_right.y));
            right = ase::math::max(right, static_cast<double>(at_.back().x));
        }
    }
    shown_ = at_;  // until the first draw every slot stands at its place

    // The half arc: its chord on hud_belt_arc_y from the reach beyond the outer edge of the leftmost slot to as far
    // beyond the rightmost, sagging hud_belt_arc_sag; R = (c * c + s * s) / (2 * s) with the half chord c. With the
    // y axis down, the arc from left to right through its lowest point turns against the sweep (sweep flag 0).
    const double from = left - half_ - arc_reach_;
    const double to = right + half_ + arc_reach_;
    const std::string start = "M" + std::to_string(from) + " " + std::to_string(arc_y_);
    std::string path;
    if (arc_sag_ > 0.0) {
        const double chord = (to - from) * GODOT_HALF;
        const double radius = (chord * chord + arc_sag_ * arc_sag_) / (arc_sag_ + arc_sag_);
        path = start + "A" + std::to_string(radius) + " " + std::to_string(radius) + " 0 0 0 " + std::to_string(to) +
               " " + std::to_string(arc_y_);
    } else {
        path = start + "L" + std::to_string(to) + " " + std::to_string(arc_y_);
    }
    strap_.clear();
    return read_svg_path(path, strap_, failed);
}

const UiItemSprite* BeltHolster::sprite(const std::string& art, std::string& failed) {
    for (const std::pair<std::string, UiItemSprite>& entry : sprites_) {
        if (entry.first == art) {
            return &entry.second;
        }
    }
    UiItemSprite drawing;
    if (!drawing.bind(*theme_, failed) || !drawing.set(art, failed)) {
        return nullptr;
    }
    sprites_.emplace_back(art, drawing);
    return &sprites_.back().second;
}

bool BeltHolster::draw(UiPen& canvas, const ::godot::Transform2D& frame, const BeltHolsterFrame& now,
                       std::string& failed) {
    places_.clear();
    held_.assign(at_.size(), std::string());
    drawn_ = false;
    if (theme_ == nullptr) {
        failed = "hud.belt_holster.unbound";
        return false;
    }
    // The belt stands in full from the frame; who filled it, flora.carry.v1 or the carry bridge, the belt never
    // asks (VivariumView logs N0451 on its edge).
    canvas.draw_set_transform_matrix(frame);
    for (const UiSvgOutline& outline : strap_) {
        svg_stroke(canvas, outline, strap_ink_, strap_line_);
        svg_stroke_dashed(canvas, outline, shade_ink_, stitch_line_, stitch_dash_, stitch_gap_);
    }
    // A SLOT IN A THUMB'S DISC SINKS CLEAR OF IT (operator 2026-12-28 05:33, UXD-0201/0202, hand_lane_drop): on a
    // touch surface the end slot of a narrow row stands as deep under its place as it entered the ring or the cross,
    // and its tap and its drop place sink with it, so the thing on it stays in reach
    shown_ = at_;
    for (size_t slot = 0; slot < at_.size(); ++slot) {
        const double x = at_[slot].x;
        const double y = at_[slot].y;
        const double drop = hand_lane_drop(now.thumbs, x - half_, y - half_, x + half_, y + half_);
        shown_[slot].y = static_cast<float>(y + drop);
    }
    bool drawn = true;
    for (size_t slot = 0; drawn && slot < at_.size(); ++slot) {
        const BagThing* thing = nullptr;
        if (now.things != nullptr) {
            for (const BeltThing& held : *now.things) {
                if (held.place != nullptr && names_[slot] == held.place) {
                    thing = &held.thing;
                    break;
                }
            }
        }
        drawn = draw_holster(canvas, frame, slot, thing, now, failed);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    drawn_ = drawn;
    return drawn;
}

bool BeltHolster::draw_holster(UiPen& canvas, const ::godot::Transform2D& frame, size_t slot, const BagThing* thing,
                               const BeltHolsterFrame& now, std::string& failed) {
    const ::godot::Vector2& middle = shown_[slot];
    const bool hot = now.hot != nullptr && names_[slot] == now.hot;
    const ::godot::Color& ink = hot ? (now.refused ? alert_ : life_) : (thing != nullptr ? edge_ : empty_);
    const double width = hot ? hot_line_ : line_;
    UiSvgOutline holster;
    svg_append_rounded_rect(holster, square(middle, half_), static_cast<float>(radius_));
    canvas.draw_set_transform_matrix(frame);
    svg_fill(canvas, holster, ground_);
    if (thing != nullptr) {
        svg_stroke(canvas, holster, ink, width);
    } else {
        svg_stroke_dashed(canvas, holster, ink, width, empty_dash_, empty_gap_);
    }

    if (thing == nullptr) {
        return true;
    }
    held_[slot] = thing->key;
    const UiItemSprite* drawing = sprite(thing->art, failed);
    if (drawing == nullptr) {
        return false;
    }
    const double k = box_ / ase::math::max(drawing->view_width(), drawing->view_height());
    places_.push_back(BagThingPlace{thing->key, square(middle, box_ * GODOT_HALF), k});
    if (!now.dragged.empty() && now.dragged == thing->key) {
        return true;
    }
    UiItemSpritePlace place;
    place.centre = middle;
    place.box = art_;
    place.level = thing->level;
    drawing->draw(canvas, frame, place);
    canvas.draw_set_transform_matrix(frame);
    return true;
}

BeltHolsterHit BeltHolster::hit(const ::godot::Vector2& point) const {
    if (!drawn_) {
        return BeltHolsterHit{};
    }
    for (size_t slot = 0; slot < at_.size(); ++slot) {
        if (square(shown_[slot], half_).has_point(point)) {
            return held_[slot].empty() ? BeltHolsterHit{GODOT_HUD_ACT_NOOP, std::string()}
                                       : BeltHolsterHit{GODOT_HUD_ACT_ITEM, held_[slot]};
        }
    }
    return BeltHolsterHit{};
}

const char* BeltHolster::over(const ::godot::Vector2& point) const {
    const char* nearest = nullptr;
    double best = drop_radius_;
    for (size_t slot = 0; slot < at_.size(); ++slot) {
        const double distance = point.distance_to(shown_[slot]);
        if (distance < best) {
            best = distance;
            nearest = names_[slot].c_str();
        }
    }
    return nearest;
}

void BeltHolster::holster_places(std::vector<std::pair<std::string, ::godot::Rect2>>& out) const {
    if (!drawn_) {
        return;
    }
    const ::godot::Vector2 half(static_cast<float>(half_), static_cast<float>(half_));
    for (size_t slot = 0; slot < at_.size(); ++slot) {
        out.emplace_back(names_[slot], ::godot::Rect2(shown_[slot] - half, half * 2.0f));
    }
}

void BeltHolster::strap_places(std::vector<::godot::Rect2>& out) const {
    if (!drawn_) {
        return;
    }
    const float grow = static_cast<float>(strap_line_ * GODOT_HALF);
    for (const UiSvgOutline& outline : strap_) {
        if (outline.points.is_empty()) {
            continue;
        }
        ::godot::Rect2 box(outline.points[0], ::godot::Vector2());
        for (const ::godot::Vector2& point : outline.points) {
            box = box.expand(point);
        }
        out.push_back(box.grow(grow));
    }
}

}  // namespace ase::adp::godot
