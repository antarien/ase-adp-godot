/**
 * ASE GODOT ADAPTER - HUD ACTIVITY SESSION CURVE
 *
 * @file        godot_hud_activity_sess_draw.cpp
 * @brief       ActivitySessBlock: the curve of the last sessions of a held activity bar over the band
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5 item 2: the box at the row's start, its floor line, the curve of
 *              activity_sess_curve in the activity's tone and the dot on the newest session.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_sess_draw.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstddef>

namespace ase::adp::godot {

bool ActivitySessBlock::bind(const UiTheme& theme, std::string& failed) {
    const char* const measures[] = {"hud_rsm_sess_w",    "hud_rsm_sess_h",   "hud_rsm_sess_dy",
                                    "hud_rsm_sess_line", "hud_rsm_sess_dot", "hud_rsm_sess_track_alpha"};
    double* const slots[] = {&w_, &h_, &dy_, &line_, &dot_, &track_alpha_};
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
    return true;
}

void ActivitySessBlock::draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityBarsLayout& row,
                             const std::vector<ActivitySess>& sessions, double acvt, const ::godot::Color& tone) {
    if (!activity_sess_curve(sessions, acvt, points_)) {
        return;
    }
    const double left = row.x;
    const double bottom = row.base - row.h - dy_;
    const double top = bottom - h_;
    canvas.draw_set_transform_matrix(frame);
    // THE FLOOR: a line in the HUD white under the whole box, so a session of no time stands on it
    ::godot::Color floor = ink_;
    floor.a = static_cast<float>(track_alpha_);
    canvas.draw_line(::godot::Vector2(static_cast<float>(left), static_cast<float>(bottom)),
                     ::godot::Vector2(static_cast<float>(left + w_), static_cast<float>(bottom)), floor,
                     static_cast<float>(line_));
    // THE CURVE: the oldest session left, the newest right, the best at the top, in the activity's tone
    ::godot::PackedVector2Array curve;
    for (const ActivitySessPoint& point : points_) {
        curve.push_back(::godot::Vector2(static_cast<float>(left + point.x * w_),
                                         static_cast<float>(bottom - point.y * (bottom - top))));
    }
    canvas.draw_polyline(curve, tone, static_cast<float>(line_), true);
    // THE NEWEST SESSION: a dot at the curve's right end
    canvas.draw_circle(curve[curve.size() - 1], static_cast<float>(dot_), tone, true);
    canvas.draw_set_transform_matrix(::godot::Transform2D());
}

}  // namespace ase::adp::godot
