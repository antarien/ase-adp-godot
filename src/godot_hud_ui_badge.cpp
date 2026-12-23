/**
 * ASE GODOT ADAPTER - HUD UI BADGE
 *
 * @file        godot_hud_ui_badge.cpp
 * @brief       Draws a badge: its ground, its frame and its word
 * @description Described in godot_hud_ui_badge.hpp. The ground is a polygon with rounded corners, the frame the same
 *              line half its width inside, so the badge covers its place and no pixel beside it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_badge.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

constexpr uint32_t BADGE_CORNERS = 4u;       // corners of a rectangle
constexpr uint32_t BADGE_CORNER_PIECES = 4u;  // pieces a rounded corner is drawn in

/** The outline of `box`, drawn in by `inset`, its corners rounded by `radius`: closed, from the upper right corner on. */
::godot::PackedVector2Array badge_outline(const UiBox& box, float radius, float inset) {
    const float left = box.left + inset;
    const float top = box.top + inset;
    const float right = box.left + box.width - inset;
    const float bottom = box.top + box.height - inset;
    const float bend = ase::math::max(radius - inset, 0.0f);
    const ::godot::Vector2 middles[BADGE_CORNERS] = {
        ::godot::Vector2(right - bend, top + bend),
        ::godot::Vector2(right - bend, bottom - bend),
        ::godot::Vector2(left + bend, bottom - bend),
        ::godot::Vector2(left + bend, top + bend),
    };
    const float quarter = ase::math::TWO_PI / static_cast<float>(BADGE_CORNERS);
    ::godot::PackedVector2Array points;
    for (uint32_t corner = 0u; corner < BADGE_CORNERS; ++corner) {
        for (uint32_t piece = 0u; piece <= BADGE_CORNER_PIECES; ++piece) {
            // the upper right corner turns from straight up to the right, each next one a quarter further
            const float along = static_cast<float>(piece) / static_cast<float>(BADGE_CORNER_PIECES);
            const float angle = quarter * (static_cast<float>(corner) - 1.0f + along);
            points.push_back(middles[corner] + ::godot::Vector2(ase::math::cos(angle), ase::math::sin(angle)) * bend);
        }
    }
    points.push_back(points[0]);
    return points;
}

}  // anonymous namespace

void UiBadge::set(const std::string& word, uint32_t colour, const UiBadgeLook& look) {
    word_ = ui_badge_word(word);
    colour_ = colour;
    look_ = look;
}

float UiBadge::width(const ::godot::Ref<::godot::Font>& face) const {
    if (word_.empty() || colour_ == 0u || face.is_null()) {
        return 0.0f;
    }
    const float word = face->get_string_size(::godot::String::utf8(word_.c_str()), ::godot::HORIZONTAL_ALIGNMENT_LEFT,
                                             -1.0f, static_cast<int32_t>(look_.size)).x;
    return ui_badge_place(look_, word, 0.0f, 0.0f).width;
}

float UiBadge::draw(UiPen& pen, const ::godot::Ref<::godot::Font>& face, float right, float middle) const {
    const float wide = width(face);
    if (wide <= 0.0f) {
        return 0.0f;
    }
    const UiBox box = ui_badge_place(look_, wide - 2.0f * look_.pad, right, middle);
    const ::godot::Color tone = ::godot::Color::hex(colour_);
    ::godot::PackedVector2Array ground = badge_outline(box, look_.radius, 0.0f);
    ground.remove_at(ground.size() - 1);
    pen.draw_colored_polygon(ground, ::godot::Color::hex(ui_badge_ground(colour_)));
    pen.draw_polyline(badge_outline(box, look_.radius, look_.edge * 0.5f), tone, look_.edge, true);
    const auto size = static_cast<int32_t>(look_.size);
    const float baseline = middle - face->get_height(size) * 0.5f + face->get_ascent(size);
    pen.draw_string(face, ::godot::Vector2(box.left, baseline), ::godot::String::utf8(word_.c_str()),
                    ::godot::HORIZONTAL_ALIGNMENT_CENTER, box.width, size, tone);
    return wide;
}

}  // namespace ase::adp::godot
