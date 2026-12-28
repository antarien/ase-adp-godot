/**
 * ASE GODOT ADAPTER - HUD SURVIVAL WARMTH SCALE
 *
 * @file        godot_hud_survival_warmth_scale.cpp
 * @brief       Draws the warmth scale CONFORTO over the heat row of the body rail as the survival mockup's corpo(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U03, see godot_hud_survival_warmth_scale.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-28
 * @version     00.00.23.00024 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_warmth_scale.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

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
 * The heat's colour at `degrees` over the comfort band's high end `high`: DOMAIN_CUT (orange) at `high`, lerped to
 * DOMAIN_ALERT (red) by (degrees - high) / red and red from high + red on; without a ramp the heat is red at once.
 */
::godot::Color heat_tone(const ::godot::Color& cut, const ::godot::Color& alert, double degrees, double high,
                         double red) {
    const double share = red > 0.0 ? ase::math::clamp((degrees - high) / red, 0.0, 1.0) : 1.0;
    return cut.lerp(alert, static_cast<float>(share));
}

}  // namespace

bool SurvivalWarmthScale::bind(const UiTheme& theme, std::string& failed) {
    if (!line_.bind(theme, failed) || !flag_.bind(theme, failed) || !fade_.bind(theme, "hud_anim_fade", failed) ||
        !label_.bind_label(theme, failed) || !low_.bind_data(theme, failed) || !high_.bind_data(theme, failed)) {
        return false;
    }
    if (!read_color(theme, "OVERLAY_INK", ink_, failed) || !read_color(theme, "OVERLAY_INK_FAINT", faint_, failed) ||
        !read_color(theme, "OVERLAY_INK_SOFT", soft_, failed) || !read_color(theme, "DOMAIN_CUT", cut_, failed) ||
        !read_color(theme, "DOMAIN_LIFE", life_, failed) || !read_color(theme, "DOMAIN_SKY", sky_, failed) ||
        !read_color(theme, "DOMAIN_ALERT", alert_, failed) ||
        !read_token(theme, "hud_survival_comfort_red", red_, failed)) {
        return false;
    }
    if (!read_token(theme, "hud_survival_rail_row_y", row_y_, failed) ||
        !read_token(theme, "hud_survival_comfort_left", left_, failed) ||
        !read_token(theme, "hud_survival_comfort_right", right_, failed) ||
        !read_token(theme, "hud_survival_comfort_span", span_, failed) ||
        !read_token(theme, "hud_survival_comfort_rise", rise_, failed) ||
        !read_token(theme, "hud_survival_comfort_leader_x", leader_x_, failed) ||
        !read_token(theme, "hud_survival_comfort_leader_opacity", leader_opacity_, failed) ||
        !read_token(theme, "hud_survival_comfort_band_line", band_line_, failed) ||
        !read_token(theme, "hud_survival_comfort_marker_gap", marker_gap_, failed) ||
        !read_token(theme, "hud_survival_comfort_marker_h", marker_h_, failed) ||
        !read_token(theme, "hud_survival_comfort_marker_half", marker_half_, failed) ||
        !read_token(theme, "hud_survival_comfort_tick_dy", tick_dy_, failed) ||
        !read_token(theme, "hud_survival_comfort_tick_size", tick_size_, failed) ||
        !read_token(theme, "hud_survival_comfort_label_dy", label_dy_, failed) ||
        !read_token(theme, "hud_survival_comfort_label_size", label_size_, failed)) {
        return false;
    }
    if (!(span_ > 0.0)) {
        failed = "hud_survival_comfort_span: above 0";
        return false;
    }
    std::vector<HudRun> word;
    if (!theme.words("survival.body.comfort", word)) {
        failed = "survival.body.comfort";
        return false;
    }
    if (!label_.set(word, failed)) {
        return false;
    }
    if (!theme.words("survival.body.bound", bound_)) {
        failed = "survival.body.bound";
        return false;
    }
    theme_ = &theme;
    bounded_ = false;
    return true;
}

bool SurvivalWarmthScale::set_bound(UiTextBlock& block, double degrees, std::string& failed) {
    std::vector<HudRun> runs = bound_;
    if (!fill_words(runs, {HudPortValue{"value", hud_rounded(degrees, 0)}}, failed)) {
        return false;
    }
    return block.set(runs, failed);
}

double SurvivalWarmthScale::place_of(double degrees, double x0, double x1) const {
    // t2x = t => x0 + (t - 0) / 40 * (x1 - x0)
    return x0 + degrees / span_ * (x1 - x0);
}

bool SurvivalWarmthScale::set(const SurvivalBodyFrame& body, bool all, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_warmth.unbound";
        return false;
    }
    // The flag stands only while the felt temperature leaves the comfort band (EXT_2 row 9, Jan 27.11. 17:31);
    // inside it the heat row CALOR alone shows the warmth. A temperature that does not count is no reading.
    felt_ = body.temp.value;
    // THE COMFORT ZONE OF THIS FIGURE (EXT_2 rows 9 and 11): good_low to good_high of the felt temperature's ranges,
    // which the bridge writes per figure and skill (VivariumView::bridge_body). T(t2x(low), y-14, low) and
    // T(t2x(high), y-14, high): a changed zone sets its two numbers anew.
    const SurvivalBodyBand& band = body.temp.band;
    if (!bounded_ || ase::math::abs(band.good_low - comfort_low_) > 0.0 ||
        ase::math::abs(band.good_high - comfort_high_) > 0.0) {
        comfort_low_ = band.good_low;
        comfort_high_ = band.good_high;
        if (!set_bound(low_, comfort_low_, failed) || !set_bound(high_, comfort_high_, failed)) {
            bounded_ = false;
            return false;
        }
        bounded_ = true;
    }
    const bool outside = felt_ < comfort_low_ || felt_ > comfort_high_;
    outside_ = body.temp.counts && outside;  // the verdict the place line names (T08)
    // CONFORTO is a flag of the rail (EXT_2 Anhang A R1, R5): it stands only while the rail's flag is open
    shown_ = body.temp.counts && ((outside && body.opened) || all);
    return true;
}

::godot::Color SurvivalWarmthScale::tone() const {
    if (felt_ < comfort_low_) {
        return sky_;
    }
    if (felt_ <= comfort_high_) {
        return life_;
    }
    return heat_tone(cut_, alert_, felt_, comfort_high_, red_);
}

void SurvivalWarmthScale::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    if (theme_ == nullptr || !shown_) {
        laid_ = false;
        return;
    }
    const double share = fade_.progress(elapsed, 0.0, still);
    const double y = row_y_;

    // ONE FLAG (EXT_2 R2): the elbow keeps the mockup's distance to the heat row's foot and turns to the side with
    // more room; the bar runs over the widest member, the scale at its least length or the word CONFORTO (R2.2,
    // R2.4), moved back and up or down until the flag stands inside the world region (R2.5, R3).
    const double widest = ase::math::max(right_ - left_, label_.width(canvas, frame, label_size_));
    const double above = ase::math::max(label_dy_ + label_size_, marker_gap_ + marker_h_);
    const double dir = flag_.side(leader_x_);
    const double elbow_y = y - rise_;
    const double run = flag_.run(widest);
    const double scale_y = elbow_y + flag_.squeeze(elbow_y - above);  // K10: squeezed under the top, never lifted
    // The leader line bends at 45° into the scale (UiFlag::bend, R2.1), from the rail at leader_x to scale_y.
    const double ex = flag_.bend(leader_x_, y, scale_y, dir);
    const double column = flag_.fit(ex, dir, run);
    double x0 = 0.0;
    double x1 = 0.0;
    flag_.box(column, dir, run, x0, x1);
    const double near = dir > 0.0 ? x0 : x1;
    const double far = column + dir * run;
    const double top = scale_y - above;
    const double bottom = ase::math::max(y, scale_y + tick_dy_);
    const double left = ase::math::min(ase::math::min(near, far), leader_x_);
    const double right = ase::math::max(ase::math::max(near, far), leader_x_);
    box_ = ::godot::Rect2(static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left),
                          static_cast<float>(bottom - top));
    laid_ = true;
    canvas.draw_set_transform_matrix(frame);

    // The leader line to the near end of the scale, which is the flag's bar (UiFlag::leader), {col: DOM.cut, op: .7}
    const ::godot::PackedVector2Array leader = flag_.leader(at(leader_x_, y), scale_y, dir, near);
    const ::godot::Color state = tone();  // cold, comfort or heat: the leader and the mark (rows 9 and 9e)
    svg_polyline_round(canvas, frame, leader, faded(state, share * leader_opacity_), line_.width());

    // L([[x0, y-22], [x1, y-22]], {col: --hud3})
    ::godot::PackedVector2Array scale;
    scale.push_back(at(x0, scale_y));
    scale.push_back(at(x1, scale_y));
    svg_polyline_round(canvas, frame, scale, faded(faint_, share), line_.width());

    // THE THREE ZONES OF THE SCALE (EXT_2 rows 9 and 9b, Jan 27.11. 17:31): the cold under the comfort band in
    // DOMAIN_SKY, the band in DOMAIN_LIFE (below, drawn last, its round ends over the joints) and the heat over it from
    // DOMAIN_CUT to DOMAIN_ALERT, red from hud_survival_comfort_red degrees over the band's high end on. Each zone
    // takes the band's line; the part of a zone outside the scale's 0 to span is not drawn.
    const double cold_end = ase::math::clamp(comfort_low_, 0.0, span_);
    if (cold_end > 0.0) {
        ::godot::PackedVector2Array cold;
        cold.push_back(at(x0, scale_y));
        cold.push_back(at(place_of(cold_end, x0, x1), scale_y));
        svg_polyline_round(canvas, frame, cold, faded(sky_, share), band_line_);
    }
    const double heat_start = ase::math::clamp(comfort_high_, 0.0, span_);
    if (heat_start < span_) {
        // the stations of the ramp: the zone's start, where it turns red (when on the scale) and the scale's end
        ::godot::PackedVector2Array heat;
        ::godot::PackedColorArray heat_colors;
        const auto station = [&](double degrees) {
            heat.push_back(at(place_of(degrees, x0, x1), scale_y));
            heat_colors.push_back(faded(heat_tone(cut_, alert_, degrees, comfort_high_, red_), share));
        };
        station(heat_start);
        const double reddened = comfort_high_ + ase::math::max(red_, 0.0);
        if (reddened > heat_start && reddened < span_) {
            station(reddened);
        }
        station(span_);
        canvas.draw_polyline_colors(heat, heat_colors, static_cast<float>(band_line_));
    }

    // L([[t2x(18), y-22], [t2x(26), y-22]], {col: DOM.life, w: 2})
    ::godot::PackedVector2Array band;
    band.push_back(at(place_of(comfort_low_, x0, x1), scale_y));
    band.push_back(at(place_of(comfort_high_, x0, x1), scale_y));
    svg_polyline_round(canvas, frame, band, faded(life_, share), band_line_);

    // polygon t2x(v),y-25  t2x(v)-2.4,y-29  t2x(v)+2.4,y-29, fill --hud
    // A felt temperature beyond the scale's ends stands at the end it passed: the shortened scale keeps its mark.
    const double marker_x = ase::math::clamp(place_of(felt_, x0, x1), x0, x1);
    const double tip_y = scale_y - marker_gap_;
    ::godot::PackedVector2Array marker;
    marker.push_back(at(marker_x, tip_y));
    marker.push_back(at(marker_x - marker_half_, tip_y - marker_h_));
    marker.push_back(at(marker_x + marker_half_, tip_y - marker_h_));
    canvas.draw_colored_polygon(marker, faded(state, share));

    // T(t2x(18), y-14, '18', {c: d, z: 5.6, a: middle, col: --hud3}) and the same for 26
    UiTextPlace tick;
    tick.size = tick_size_;
    tick.anchor = GODOT_TEXT_ANCHOR_MIDDLE;
    tick.bare = true;  // s.html T writes class o.c without sh: no outline
    tick.color = faint_;
    tick.opacity = 1.0;
    tick.fade = true;
    tick.elapsed = elapsed;
    tick.still = still;
    tick.at = at(place_of(comfort_low_, x0, x1), scale_y + tick_dy_);
    low_.draw(canvas, frame, tick);
    tick.at = at(place_of(comfort_high_, x0, x1), scale_y + tick_dy_);
    high_.draw(canvas, frame, tick);

    // T(x0, y-30, 'CONFORTO', {z: 6.2, col: --hud2})
    UiTextPlace word;
    word.at = at(x0, scale_y - label_dy_);
    word.size = label_size_;
    word.anchor = GODOT_TEXT_ANCHOR_START;
    word.bare = true;  // s.html T writes class o.c without sh: no outline
    word.color = soft_;
    word.opacity = 1.0;
    word.fade = true;
    word.elapsed = elapsed;
    word.still = still;
    label_.draw(canvas, frame, word);
}

bool SurvivalWarmthScale::place(::godot::Rect2& out) const {
    if (theme_ == nullptr || !shown_ || !laid_) {
        return false;
    }
    // the flag as SurvivalWarmthScale::draw laid it: from the word's cap or the marker's base over the scale down to
    // the bounds under it and the leader's foot on the heat row; from the flag's far end to the leader's foot
    out = box_;
    return true;
}

}  // namespace ase::adp::godot
