/**
 * ASE GODOT ADAPTER - HUD SURVIVAL WATER MARK
 *
 * @file        godot_hud_survival_water_mark.cpp
 * @brief       Draws the water mark at the bag as the survival mockup's water(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U08, see godot_hud_survival_water_mark.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, N0639, carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-01
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_water_mark.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <godot_cpp/variant/vector2.hpp>

#include <string>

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

/** Reads the colour `name` into `out`; false with `name` in `failed`. */
bool read_color(const UiTheme& theme, const char* name, ::godot::Color& out, std::string& failed) {
    if (!theme.color(name, out)) {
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

/**
 * Strokes `outlines`, written for k = 1 about the origin, scaled by `size` about `centre` at `width` in `ink`, laid in
 * the units of `frame`.
 */
void stroke_placed(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiSvgOutline>& outlines,
                   const ::godot::Vector2& centre, double size, const ::godot::Color& ink, double width) {
    const float scale = static_cast<float>(size);
    for (const UiSvgOutline& outline : outlines) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t index = 0; index < outline.points.size(); ++index) {
            placed.points.push_back(centre + outline.points[index] * scale);
        }
        // The poison cross is two L() lines, stroke-linecap round; the closed drop has no end.
        svg_stroke_round(canvas, frame, placed, ink, width);
    }
}

/**
 * Fills the lower `share` (0 to 1) of every closed outline, written for k = 1 about the origin and scaled by `size`
 * about `centre`, in `ink`: the outline cut by the level line at that height of its own span (one pass of
 * Sutherland-Hodgman against the half-plane below it). The drop is convex, so the kept part stays one polygon.
 */
void fill_share(UiPen& canvas, const std::vector<UiSvgOutline>& outlines, const ::godot::Vector2& centre, double size,
                double share, const ::godot::Color& ink) {
    if (!(share > 0.0)) {
        return;
    }
    const float scale = static_cast<float>(size);
    const float part = static_cast<float>(share > 1.0 ? 1.0 : share);
    for (const UiSvgOutline& outline : outlines) {
        const int64_t count = outline.points.size();
        if (!outline.closed || count < 3) {
            continue;
        }
        ::godot::PackedVector2Array placed;
        float top = centre.y + outline.points[0].y * scale;
        float bottom = top;
        for (int64_t index = 0; index < count; ++index) {
            const ::godot::Vector2 point = centre + outline.points[index] * scale;
            placed.push_back(point);
            top = point.y < top ? point.y : top;
            bottom = point.y > bottom ? point.y : bottom;
        }
        const float cut = bottom - (bottom - top) * part;
        ::godot::PackedVector2Array kept;
        for (int64_t index = 0; index < count; ++index) {
            const ::godot::Vector2 from = placed[index];
            const ::godot::Vector2 to = placed[(index + 1) % count];
            const bool from_in = from.y >= cut;
            const bool to_in = to.y >= cut;
            if (from_in) {
                kept.push_back(from);
            }
            if (from_in != to_in) {
                kept.push_back(from + (to - from) * ((cut - from.y) / (to.y - from.y)));
            }
        }
        if (kept.size() >= 3) {
            canvas.draw_colored_polygon(kept, ink);
        }
    }
}

}  // namespace

bool SurvivalWaterMark::bind(const UiTheme& theme, std::string& failed) {
    if (!fade_.bind(theme, "hud_anim_fade", failed) || !word_.bind_label(theme, failed)) {
        return false;
    }
    if (!read_color(theme, "OVERLAY_INK_FAINT", faint_, failed) || !read_color(theme, "DOMAIN_ALERT", alert_, failed) ||
        !read_color(theme, "DOMAIN_WATER", water_, failed)) {
        return false;
    }
    if (!read_token(theme, "hud_survival_water_drop_size", drop_size_, failed) ||
        !read_token(theme, "hud_survival_water_poison_size", poison_size_, failed) ||
        !read_token(theme, "hud_survival_water_word_dx", word_dx_, failed) ||
        !read_token(theme, "hud_survival_water_word_dy", word_dy_, failed) ||
        !read_token(theme, "hud_survival_water_word_size", word_size_, failed) ||
        !read_token(theme, "hud_survival_glyph_line", drop_line_, failed) ||
        !read_token(theme, "hud_rail_state_poison_mark_line", cross_line_, failed)) {
        return false;
    }
    if (!read_glyph(theme, "hud_survival_glyph_thirst", drop_, failed) ||
        !read_glyph(theme, "hud_rail_state_poison_mark", cross_, failed)) {
        return false;
    }
    // Z8: one fill per perception stage, rows hud_survival_water_known_1, _2, ... as SHA states them; the rows end
    // at the first stage SHA names none for, and a theme without stage 1 is refused
    known_.clear();
    double share = 0.0;
    while (theme.measure(("hud_survival_water_known_" + std::to_string(known_.size() + 1u)).c_str(), share)) {
        known_.push_back(share);
    }
    if (known_.empty()) {
        failed = "hud_survival_water_known_1";
        return false;
    }
    std::vector<HudRun> runs;
    if (!theme.words("survival.water.murky", runs)) {
        failed = "survival.water.murky";
        return false;
    }
    if (!word_.set(runs, failed)) {
        return false;
    }
    theme_ = &theme;
    return true;
}

bool SurvivalWaterMark::set(const SurvivalBodyFrame& body, const SurvivalWaterFrame& water, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_water.unbound";
        return false;
    }
    // st.sign.includes('poison') ? the poison group : the calm drop.
    poisoned_ = body.poisoned;
    opened_ = water.opened;
    // EXT_2 row 13f: the marks stand where the bridge projected the brook's places this frame, never on a fixed point.
    places_ = water.places;
    // Z8: the fill of every drop is the row of the stage ase-skill filed for the seat's figure, never a number of the view
    const double known = water_known_share(known_, water.level);
    for (SurvivalWaterPlace& place : places_) {
        place.known = known;
    }
    return true;
}

void SurvivalWaterMark::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    drawn_.clear();
    if (theme_ == nullptr) {
        return;
    }
    // every drop keeps the square of its size about its place, grown by half its stroke
    const auto square = [&](const ::godot::Vector2& centre, double size) {
        drawn_.push_back(::godot::Rect2(centre - at(size, size), at(size + size, size + size))
                             .grow(static_cast<float>(drop_line_ * GODOT_HALF)));
    };
    canvas.draw_set_transform_matrix(frame);
    const double share = fade_.progress(elapsed, 0.0, still);
    const ::godot::Color ink = faded(alert_, share);
    for (const SurvivalWaterPlace& place : places_) {
        const ::godot::Vector2& centre = place.centre;
        if (!poisoned_) {
            // GL.thirst(x, y, 4.5, ...): outside any fade group. The drop takes the hue of the water at its place and
            // keeps DOMAIN_WATER's saturation and value (plant_water.gdshader); --hud3 where no cell answered a hue.
            const ::godot::Color calm = place.hued ? ::godot::Color::from_hsv(static_cast<float>(place.turn),
                                                                               water_.get_s(), water_.get_v(), water_.a)
                                                   : faint_;
            // EXT_2 13f (Jan 27.11. 19:11): how much of the water's grade the figure sees follows its skill and is never
            // shown by itself, so the drop stands empty, half or full: its lower share `known` filled in the water's
            // hue, its outline in that hue once anything is known and in --hud3 while nothing is.
            canvas.draw_set_transform_matrix(frame);
            fill_share(canvas, drop_, centre, drop_size_, place.known, calm);
            stroke_placed(canvas, frame, drop_, centre, drop_size_, place.known > 0.0 ? calm : faint_, drop_line_);
            square(centre, drop_size_);
            continue;
        }

        // <g class="fade">GL.poison(x, y, 5, DOM.alert) T(x + 10, y - 4, 'ÁGUA TURVA', {z: 6.4, col: DOM.alert})</g>
        stroke_placed(canvas, frame, drop_, centre, poison_size_, ink, drop_line_);
        stroke_placed(canvas, frame, cross_, centre, poison_size_, ink, cross_line_);
        square(centre, poison_size_);
        // AT REST THE POISONED DROP ALONE (EXT_2 Anhang A R1: an alarm colours the pictogram and opens no flag): the
        // word belongs to the flag a tap on a drop opens
        if (!opened_) {
            continue;
        }

        UiTextPlace word;
        word.at = centre + at(word_dx_, word_dy_);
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
}

bool SurvivalWaterMark::hit(const ::godot::Vector2& point) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_point(point)) {
            return true;
        }
    }
    return false;
}

void SurvivalWaterMark::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

}  // namespace ase::adp::godot
