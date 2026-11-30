/**
 * ASE GODOT ADAPTER - HUD SURVIVAL AIR MARK
 *
 * @file        godot_hud_survival_air_mark.cpp
 * @brief       Draws the air mark AR TÓXICO in the sky band as the survival mockup's air(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U06, see godot_hud_survival_air_mark.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, carrier N0448
 * @created     2026-11-20
 * @modified    2026-11-30
 * @version     00.00.22.00022 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_air_mark.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <godot_cpp/variant/vector2.hpp>

#include <cmath>

namespace ase::adp::godot {

namespace {

/** Reads the token `name` into `out`; false with `name` in `failed`. */
bool read_token(const UiTheme& theme, const char* name, double& out, std::string& failed) {
    if (!theme.measure(name, out)) {
        failed = name;
        return false;
    }
    return true;
}

/** Reads the path data of the token `name` into `outlines`; false with the reason in `failed`. */
bool read_glyph(const UiTheme& theme, const char* name, std::vector<UiSvgOutline>& outlines, std::string& failed) {
    ::godot::String text;
    if (!theme.token_text(name, text) || text.is_empty()) {
        failed = name;
        return false;
    }
    if (!read_svg_path(text.utf8().get_data(), outlines, failed)) {
        failed = std::string(name) + ": " + failed;
        return false;
    }
    return true;
}

/** `color` with its alpha scaled by `share`: the fade of the group the mark stands in. */
::godot::Color faded(const ::godot::Color& color, double share) {
    ::godot::Color out = color;
    out.a = static_cast<float>(out.a * share);
    return out;
}

/** The point (x, y) in mockup units. */
::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

}  // namespace

bool SurvivalAirMark::bind(const UiTheme& theme, std::string& failed) {
    if (!fade_.bind(theme, "hud_anim_fade", failed) || !word_.bind_label(theme, failed)) {
        return false;
    }
    if (!theme.color("DOMAIN_ALERT", alert_)) {
        failed = "DOMAIN_ALERT";
        return false;
    }
    double row_y = 0.0;
    double glyph_dy = 0.0;
    double word_dy = 0.0;
    if (!read_token(theme, "hud_survival_air_glyph_x", glyph_x_, failed) ||
        !read_token(theme, "hud_survival_air_row_y", row_y, failed) ||
        !read_token(theme, "hud_survival_air_glyph_dy", glyph_dy, failed) ||
        !read_token(theme, "hud_survival_air_glyph_size", glyph_size_, failed) ||
        !read_token(theme, "hud_survival_air_glyph_line", glyph_line_, failed) ||
        !read_token(theme, "hud_survival_air_word_x", word_x_, failed) ||
        !read_token(theme, "hud_survival_air_word_dy", word_dy, failed) ||
        !read_token(theme, "hud_survival_air_word_size", word_size_, failed)) {
        return false;
    }
    // EXT_2 row 132: the mark's heights are offsets below its own row; since the weather group stands left of the
    // calendar's needle (operator order 2026-11-30, row 5) the mark keeps its place under the band at the right
    glyph_y_ = row_y + glyph_dy;
    word_y_ = row_y + word_dy;
    if (!read_glyph(theme, "hud_survival_fire_glyph_smoke", glyph_, failed)) {
        return false;
    }
    std::vector<HudRun> runs;
    if (!theme.words("survival.air.toxic", runs)) {
        failed = "survival.air.toxic";
        return false;
    }
    if (!word_.set(runs, failed)) {
        return false;
    }
    theme_ = &theme;
    return true;
}

bool SurvivalAirMark::set(const SurvivalAirFrame& air, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_air.unbound";
        return false;
    }
    // st.air ? `<g class="fade">…</g>` : '': the mark stands while the air is worse than normal.
    toxic_ = air.toxic;
    opened_ = air.opened;
    // The facet Rauch of PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP (symbol Rauchfahne, D2500): the smoke glyph of this mark
    // also stands while soot hangs in the air of the seat's own cell; the boundary is the writer's zero (no fire smoked
    // into the cell), never a threshold of the adapter. The word AR TÓXICO stays the owner's grade of the air alone.
    if (std::isnan(air.soot) || air.soot < 0.0) {
        failed = "hud.survival_air.soot";
        return false;
    }
    // The figure smells the smoke the wind carried into the sphere of its nose (PER_SMELL_SMOKE, ARCH_ASE_ECO_GIS
    // "Scent: Particles the Wind Carries"): beside the fire it stands in the next raster cell, where no soot is filed.
    if (std::isnan(air.smell) || air.smell < 0.0) {
        failed = "hud.survival_air.smell";
        return false;
    }
    smoky_ = air.soot > 0.0 || air.smell > 0.0;
    return true;
}

void SurvivalAirMark::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    drawn_.clear();
    if (theme_ == nullptr || !(toxic_ || smoky_)) {
        return;
    }
    const double share = fade_.progress(elapsed, 0.0, still);
    canvas.draw_set_transform_matrix(frame);

    // GL.smoke(276, 64, 5, DOM.alert): the path data is written for k = 1 about the origin; the mockup scales it by
    // k about (x, y) and keeps the stroke width 1, so the points move and the width stays; stroke-linecap round.
    const ::godot::Vector2 centre = at(glyph_x_, glyph_y_);
    const float scale = static_cast<float>(glyph_size_);
    const ::godot::Color ink = faded(alert_, share);
    for (const UiSvgOutline& outline : glyph_) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t index = 0; index < outline.points.size(); ++index) {
            placed.points.push_back(centre + outline.points[index] * scale);
        }
        svg_stroke_round(canvas, frame, placed, ink, glyph_line_);
    }
    // the glyph keeps the square of its size about its centre, grown by half its stroke
    drawn_.push_back(::godot::Rect2(centre - at(glyph_size_, glyph_size_), at(glyph_size_ + glyph_size_,
                                                                              glyph_size_ + glyph_size_))
                         .grow(static_cast<float>(glyph_line_ * GODOT_HALF)));

    // T(286, 67, 'AR TÓXICO', {z: 6.4, col: DOM.alert}): only while the owner grades the air worse than normal AND
    // the mark's flag is open; AT REST THE GLYPH ALONE (EXT_2 Anhang A R1: an alarm colours the pictogram, no flag)
    if (!toxic_ || !opened_) {
        canvas.draw_set_transform_matrix(frame);
        return;
    }
    UiTextPlace word;
    word.at = at(word_x_, word_y_);
    word.size = word_size_;
    word.anchor = GODOT_TEXT_ANCHOR_START;
    word.bare = true;  // s.html T writes class o.c without sh: no outline
    word.color = alert_;
    word.opacity = 1.0;
    word.fade = true;
    word.elapsed = elapsed;
    word.still = still;
    word_.draw(canvas, frame, word);
    canvas.draw_set_transform_matrix(frame);
    // the word keeps its box as drawn: its run from the anchor over the cap height above the baseline
    const double wide = word_.width(canvas, frame, word.size);
    drawn_.push_back(::godot::Rect2(static_cast<float>(word.at.x - wide * word.anchor),
                                    static_cast<float>(word.at.y - word.size), static_cast<float>(wide),
                                    static_cast<float>(word.size)));
}

bool SurvivalAirMark::hit(const ::godot::Vector2& point) const {
    return !drawn_.empty() && drawn_.front().has_point(point);
}

void SurvivalAirMark::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

}  // namespace ase::adp::godot
