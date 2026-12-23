/**
 * ASE GODOT ADAPTER - HUD UI LINK
 *
 * @file        godot_hud_ui_link.cpp
 * @brief       Draws a line of the interface and the band under it
 * @description Described in godot_hud_ui_link.hpp.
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

#include <ase/adp/godot/godot_hud_ui_link.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

void UiLink::set(const std::vector<UiPoint>& points, uint32_t colour, float width) {
    points_ = points;
    colour_ = colour;
    width_ = width;
}

void UiLink::draw(UiPen& pen) const {
    if (points_.size() < 2u) {
        return;
    }
    ::godot::PackedVector2Array run;
    for (const UiPoint& point : points_) {
        run.push_back(::godot::Vector2(point.x, point.y));
    }
    pen.draw_polyline(run, ::godot::Color::hex(colour_), width_, true);
}

void UiLink::draw_band(UiPen& pen, float height, uint32_t colour) const {
    if (points_.size() < 2u || height <= 0.0f) {
        return;
    }
    ::godot::PackedVector2Array outline;
    for (const UiPoint& point : points_) {
        outline.push_back(::godot::Vector2(point.x, point.y));
    }
    for (std::size_t i = points_.size(); i > 0u; --i) {
        outline.push_back(::godot::Vector2(points_[i - 1u].x, points_[i - 1u].y + height));
    }
    pen.draw_colored_polygon(outline, ::godot::Color::hex(colour));
}

}  // namespace ase::adp::godot
