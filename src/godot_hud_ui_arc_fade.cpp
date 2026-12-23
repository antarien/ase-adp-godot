/**
 * ASE GODOT ADAPTER - HUD UI ARC FADE
 *
 * @file        godot_hud_ui_arc_fade.cpp
 * @brief       UiArcFade: the opacity of a point of the sky arc from its x place, see godot_hud_ui_arc_fade.hpp
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-21
 * @version     00.00.27.00028 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_arc_fade.hpp>
#include <ase/adp/godot/godot_hud_place_formula.hpp>

#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

bool UiArcFade::bind(const UiTheme& theme, uint32_t ring, std::string& failed) {
    if (!(ring < GODOT_ARC_RINGS)) {
        failed = "UiArcFade ring";
        return false;
    }
    const char* const prefixes[GODOT_ARC_RINGS] = {GODOT_ARC_RING_WORD_DAY, GODOT_ARC_RING_WORD_LUN,
                                                   GODOT_ARC_RING_WORD_YEAR};
    double cy = 0.0;
    double radius = 0.0;
    double rate_x = 0.0;
    double rate_y = 0.0;
    double rate_size = 0.0;
    double rate_clear = 0.0;
    double step = 0.0;
    const std::string radius_token = std::string(prefixes[ring]) + "r";
    const struct {
        const char* token;
        double*     out;
    } measures[] = {
        // the width the rings end on and fade across is the drawn surface (GODOT_HUD_SURFACE_WIDTH), never the 360
        // units of hud_frame_width: hud_arc_cx centres the arc on the surface, so its edge is the surface's edge
        {GODOT_HUD_SURFACE_WIDTH, &frame_width_}, {"hud_arc_cx", &cx_},     {"hud_arc_cy", &cy},
        {radius_token.c_str(), &radius},    {"hud_band_rate_x", &rate_x},   {"hud_band_rate_y", &rate_y},
        {"hud_band_rate_size", &rate_size}, {"hud_band_rate_clear", &rate_clear},
        {"hud_arc_end_fade", &end_fade_},   {"hud_arc_end_step", &step},
    };
    for (const auto& entry : measures) {
        if (!theme.measure(entry.token, *entry.out)) {
            failed = entry.token;
            return false;
        }
    }
    if (!(frame_width_ > 0.0) || !(radius > 0.0) || !(step > 0.0) || !(end_fade_ > 0.0 && end_fade_ < 1.0)) {
        failed = std::string(GODOT_HUD_SURFACE_WIDTH) + ", " + radius_token + ", hud_arc_end_step or hud_arc_end_fade";
        return false;
    }
    cy_ = cy;
    radius_ = radius;
    keep_ = arc_rate_keep(rate_x, rate_y, rate_size, rate_clear, frame_width_);
    end_ = arc_ring_end(cx_, cy, radius, frame_width_, keep_, step);
    for (uint32_t stop = 0u; stop < GODOT_ARC_FADE_STOPS; ++stop) {
        const std::string place = "hud_arc_fade_" + std::to_string(stop);
        const std::string alpha = place + "_alpha";
        if (!theme.measure(place, stops_.at[stop])) {
            failed = place;
            return false;
        }
        if (!theme.measure(alpha, stops_.alpha[stop])) {
            failed = alpha;
            return false;
        }
    }
    return true;
}

double UiArcFade::opacity(double x) const {
    return arc_fade_opacity(stops_, x / frame_width_) * arc_end_opacity(end_, cx_, end_fade_, x);
}

::godot::Color UiArcFade::faded(const ::godot::Color& color, double opacity) {
    ::godot::Color out = color;
    out.a = static_cast<float>(static_cast<double>(color.a) * opacity);
    return out;
}

::godot::Rect2 UiArcFade::end_place() const {
    // the ends stand where the lower arc reaches cx +- half: cy + sqrt(r^2 - half^2), as arc_ring_end walks it
    const double half = end_.half;
    const double square = radius_ * radius_ - half * half;
    const double rise = square > 0.0 ? static_cast<double>(ase::math::sqrt(static_cast<float>(square))) : 0.0;
    return ::godot::Rect2(static_cast<float>(cx_ - half), static_cast<float>(cy_ + rise),
                          static_cast<float>(half + half), static_cast<float>(radius_ - rise));
}

::godot::Rect2 UiArcFade::keep_place() const {
    return ::godot::Rect2(static_cast<float>(keep_.left), static_cast<float>(keep_.top),
                          static_cast<float>(keep_.right - keep_.left), static_cast<float>(keep_.bottom - keep_.top));
}

}  // namespace ase::adp::godot
