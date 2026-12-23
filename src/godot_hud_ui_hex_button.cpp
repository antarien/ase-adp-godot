/**
 * ASE GODOT ADAPTER - HUD UI HEX BUTTON
 *
 * @file        godot_hud_ui_hex_button.cpp
 * @brief       Draws a hexagonal button in its state
 * @description Described in godot_hud_ui_hex_button.hpp. From below: the rings of the halo, the hexagon, its frame,
 *              the fine hexagon inside it, the glyph and the word.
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

#include <ase/adp/godot/godot_hud_ui_hex_button.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

/** The corners of the hexagon around `centre`; `closed` ends on the first one again, as a line needs it. */
::godot::PackedVector2Array button_outline(const UiPoint& centre, float radius, bool closed) {
    ::godot::PackedVector2Array points;
    const uint32_t ends = closed ? GODOT_UI_HEX_CORNERS + 1u : GODOT_UI_HEX_CORNERS;
    for (uint32_t corner = 0u; corner < ends; ++corner) {
        const UiPoint at = ui_hex_corner(centre, radius, corner);
        points.push_back(::godot::Vector2(at.x, at.y));
    }
    return points;
}

}  // anonymous namespace

bool UiHexButton::bind(const UiTheme& theme, const std::string& icon, const std::string& label, std::string& failed) {
    label_ = label;
    return icon_.bind(theme, icon, failed);
}

void UiHexButton::draw_frame(UiPen& pen, const ::godot::Transform2D& frame, const UiHexPlace& place,
                             const UiHexTones& tones, const UiHexLook& look) {
    const UiPoint& centre = place.centre;
    pen.draw_set_transform_matrix(frame);
    // the halo, from the outermost ring in: each lies over the ones outside it, so it grows towards the frame
    for (uint32_t ring = tones.halo ? look.halo_steps : 0u; ring > 0u; --ring) {
        pen.draw_polyline(button_outline(centre, place.radius + look.halo_step * static_cast<float>(ring), true),
                          ::godot::Color::hex(ui_alpha(tones.edge, look.halo_alpha)),
                          look.halo_step * static_cast<float>(ring), true);
    }
    pen.draw_colored_polygon(button_outline(centre, place.radius, false), ::godot::Color::hex(tones.face));
    if (look.inner_edge > 0.0f) {
        pen.draw_polyline(button_outline(centre, place.radius * look.inner, true),
                          ::godot::Color::hex(ui_alpha(tones.edge, look.inner_alpha)), look.inner_edge, true);
    }
    pen.draw_polyline(button_outline(centre, place.radius, true), ::godot::Color::hex(tones.edge), look.edge, true);
}

void UiHexButton::draw(UiPen& pen, const ::godot::Transform2D& frame, const ::godot::Ref<::godot::Font>& face,
                       const UiHexPlace& place, const UiHexTones& tones, const UiHexLook& look) {
    const UiPoint& centre = place.centre;
    draw_frame(pen, frame, place, tones, look);
    icon_.draw(pen, frame, ::godot::Vector2(centre.x, centre.y - place.radius * look.glyph_lift),
               static_cast<double>(place.radius * look.glyph_share), ::godot::Color::hex(tones.glyph), 1.0);
    if (label_.empty() || face.is_null()) {
        return;
    }
    const auto size = static_cast<int32_t>(place.radius * look.label_share);
    const float middle = centre.y + place.radius * look.label_drop;
    const float baseline = middle - face->get_height(size) * 0.5f + face->get_ascent(size);
    pen.draw_string(face, ::godot::Vector2(centre.x - place.radius, baseline),
                    ::godot::String::utf8(label_.c_str()), ::godot::HORIZONTAL_ALIGNMENT_CENTER, place.radius * 2.0f,
                    size, ::godot::Color::hex(tones.label));
}

}  // namespace ase::adp::godot
