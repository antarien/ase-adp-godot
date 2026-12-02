/**
 * ASE GODOT ADAPTER - HUD GROUND RETICLE
 *
 * @file        godot_hud_ground_reticle.cpp
 * @brief       The ring of the brush on the ground in the breadth of the tool, and the first point of a bed
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, see godot_hud_ground_reticle.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100389 - level the ground
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-10
 * @modified    2026-12-02
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ground_reticle.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool GroundReticle::bind(const UiTheme& theme, std::string& failed) {
    theme_ = &theme;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_terrain_line_w", &line_w_},
             {"hud_terrain_bed_dot", &bed_dot_},
             {"hud_terrain_bed_dash", &bed_dash_},
             {"hud_terrain_bed_gap", &bed_gap_},
             {"hud_terrain_point_m", &point_m_},
             {"hud_terrain_brush_steps", &brush_steps_},
             {"hud_terrain_root_steps", &patch_steps_},
             {"hud_terrain_brush_alpha", &brush_alpha_},
             {"hud_terrain_patch_alpha", &patch_alpha_},
             {"hud_terrain_stab_tip", &stab_tip_},
             {"hud_terrain_stab_half", &stab_half_},
             {"hud_terrain_stab_dot", &stab_dot_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    if (!theme.tone("ground", ground_)) {
        failed = "DOMAIN_GROUND";
        return false;
    }
    if (!theme.color("DOMAIN_WATER", water_)) {
        failed = "DOMAIN_WATER";
        return false;
    }
    if (!theme.color("DOMAIN_ALERT", alert_)) {
        failed = "DOMAIN_ALERT";
        return false;
    }
    return true;
}

bool GroundReticle::stabs(const std::string& code) {
    return code == GODOT_HUD_VERB_OP_FLATTEN || code == GODOT_HUD_VERB_OP_LOWER || code == GODOT_HUD_VERB_OP_RAISE;
}

bool GroundReticle::corner(double x, double z, double tile_m, double& corner_x, double& corner_z) {
    if (!(tile_m > 0.0)) {
        return false;
    }
    corner_x = ::godot::Math::round(x / tile_m) * tile_m;
    corner_z = ::godot::Math::round(z / tile_m) * tile_m;
    return true;
}

bool GroundReticle::op(const std::string& verb, std::string& out, std::string& failed) const {
    const std::string token = GODOT_HUD_VERB_TOKEN + verb + GODOT_HUD_VERB_OP_TAIL;
    ::godot::String text;
    if (theme_ == nullptr || !theme_->token_text(token, text) || text.is_empty()) {
        failed = token;
        return false;
    }
    out = text.utf8().get_data();
    return true;
}

bool GroundReticle::radius(const std::string& verb, double& out, std::string& failed) const {
    std::string code;
    if (!op(verb, code, failed)) {
        return false;
    }
    if (code == GODOT_HUD_VERB_OP_LEVEL || stabs(code)) {
        out = 0.0;
        return true;
    }
    if (code == GODOT_HUD_VERB_OP_BED || code == GODOT_HUD_VERB_OP_MEASURE) {
        out = point_m_;
        return true;
    }
    const std::string token = GODOT_HUD_VERB_TOKEN + verb + GODOT_HUD_VERB_BRUSH_TAIL;
    if (!theme_->measure(token, out)) {
        failed = token;
        return false;
    }
    return true;
}

void GroundReticle::disc(UiPen& canvas, const ::godot::PackedVector2Array& points, double alpha) const {
    ::godot::Color fill = ground_;
    fill.a = static_cast<float>(alpha);
    canvas.draw_colored_polygon(points, fill);
    canvas.draw_polyline(points, ground_, static_cast<float>(line_w_), true);
}

void GroundReticle::stab(UiPen& canvas, const GroundReticleFrame& now) const {
    double corner_x = 0.0;
    double corner_z = 0.0;
    if (!corner(now.brush_x, now.brush_z, now.tile_m, corner_x, corner_z)) {
        return;
    }
    ::godot::Vector2 finger;
    ::godot::Vector2 tip;
    if (!now.ground->surface(*now.anchor, now.brush_x, now.brush_z, 0.0, finger) ||
        !now.ground->surface(*now.anchor, corner_x, corner_z, 0.0, tip)) {
        return;
    }
    const ::godot::Color& ink = now.grey ? alert_ : ground_;
    canvas.draw_circle(tip, static_cast<float>(stab_dot_), ink);
    const ::godot::Vector2 run = tip - finger;
    const float length = run.length();
    if (length <= static_cast<float>(stab_tip_)) {
        return;  // the finger stands on the corner: the dot alone names it
    }
    const ::godot::Vector2 along = run / length;
    const ::godot::Vector2 across(-along.y, along.x);
    const ::godot::Vector2 base = tip - along * static_cast<float>(stab_tip_);
    canvas.draw_line(finger, base, ink, static_cast<float>(line_w_), true);
    ::godot::PackedVector2Array head;
    head.push_back(tip);
    head.push_back(base + across * static_cast<float>(stab_half_));
    head.push_back(base - across * static_cast<float>(stab_half_));
    canvas.draw_colored_polygon(head, ink);
}

bool GroundReticle::draw(UiPen& canvas, const ::godot::Transform2D& frame,
                         const GroundReticleFrame& now, std::string& failed) const {
    if (now.anchor == nullptr || now.ground == nullptr) {
        failed = "GroundReticle: the frame carries no anchor or no ground";
        return false;
    }
    std::string code;
    if (!op(now.verb, code, failed)) {
        return false;
    }
    canvas.draw_set_transform_matrix(frame);

    // The first point of a bed, and the run to where the second tap would end it.
    if (now.bed_on) {
        ::godot::Vector2 start;
        if (now.ground->surface(*now.anchor, now.bed_x, now.bed_z, 0.0, start)) {
            canvas.draw_circle(start, static_cast<float>(bed_dot_), water_);
            ::godot::Vector2 brush;
            if (now.brush_on && now.ground->surface(*now.anchor, now.brush_x, now.brush_z, 0.0, brush)) {
                ::godot::PackedVector2Array run;
                run.push_back(start);
                run.push_back(brush);
                svg_dash_points(canvas, run, water_, line_w_, bed_dash_, bed_gap_);
            }
        }
    }

    ::godot::PackedVector2Array points;
    if (code == GODOT_HUD_VERB_OP_LEVEL) {
        // The level verb has no brush: it shows the patch it levels.
        if (now.ground->ring(*now.anchor, now.patch_x, now.patch_z, now.patch_m, static_cast<int64_t>(patch_steps_),
                             points)) {
            disc(canvas, points, patch_alpha_);
        }
    } else if (stabs(code)) {
        // a stab works at one corner, under no brush: the arrow to the nearest corner (T.25 point 5)
        if (now.brush_on) {
            stab(canvas, now);
        }
    } else if (now.brush_on) {
        double reach = 0.0;
        if (!radius(now.verb, reach, failed)) {
            canvas.draw_set_transform_matrix(::godot::Transform2D());
            return false;
        }
        if (now.ground->ring(*now.anchor, now.brush_x, now.brush_z, reach, static_cast<int64_t>(brush_steps_),
                             points)) {
            disc(canvas, points, brush_alpha_);
        }
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    return true;
}

}  // namespace ase::adp::godot
