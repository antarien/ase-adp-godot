/**
 * ASE GODOT ADAPTER - HUD SURVIVAL BODY RAIL
 *
 * @file        godot_hud_survival_body_rail.cpp
 * @brief       Draws the body rail CORPO at the right edge of the care view as the survival mockup's corpo(st) does
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U01, see godot_hud_survival_body_rail.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, carrier N0448
 * @created     2026-11-20
 * @modified    2026-11-28
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include <initializer_list>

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

}  // namespace

bool SurvivalBodyRail::bind(const UiTheme& theme, std::string& failed) {
    if (!line_.bind(theme, failed) || !fade_.bind(theme, "hud_anim_fade", failed) ||
        !label_.bind_label(theme, failed)) {
        return false;
    }
    if (!read_color(theme, "OVERLAY_INK", ink_, failed) || !read_color(theme, "OVERLAY_INK_FAINT", faint_, failed) ||
        !read_color(theme, "OVERLAY_INK_SOFT", soft_, failed) || !read_color(theme, "DOMAIN_SKY", sky_, failed) ||
        !read_color(theme, "DOMAIN_CUT", cut_, failed) || !read_color(theme, "DOMAIN_LIFE", life_, failed) ||
        !read_color(theme, "DOMAIN_GROUND", ground_, failed) || !read_color(theme, "DOMAIN_WATER", water_, failed) ||
        !read_color(theme, "DOMAIN_TIME", time_, failed) || !read_color(theme, "DOMAIN_ALERT", alert_, failed)) {
        return false;
    }
    if (!read_token(theme, "hud_survival_rail_x", x_, failed) ||
        !read_token(theme, "hud_survival_rail_top", top_, failed) ||
        !read_token(theme, "hud_survival_rail_bottom", bottom_, failed) ||
        !read_token(theme, "hud_survival_rail_label_x", label_x_, failed) ||
        !read_token(theme, "hud_survival_rail_label_y", label_y_, failed) ||
        !read_token(theme, "hud_survival_rail_label_size", label_size_, failed) ||
        !read_token(theme, "hud_survival_rail_label_turn", label_turn_, failed) ||
        !read_token(theme, "hud_survival_rail_row_y", row_y_, failed) ||
        !read_token(theme, "hud_survival_rail_row_step", row_step_, failed) ||
        !read_token(theme, "hud_survival_rail_row_delay", row_delay_, failed) ||
        !read_token(theme, "hud_survival_rail_glyph_size", glyph_size_, failed) ||
        !read_token(theme, "hud_survival_rail_track_left", track_left_, failed) ||
        !read_token(theme, "hud_survival_rail_track_right", track_right_, failed) ||
        !read_token(theme, "hud_survival_rail_track_dy", track_dy_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_left", bar_left_, failed) ||
        !read_token(theme, "hud_survival_comfort_span", comfort_span_, failed) ||
        !read_token(theme, "hud_survival_rail_marker_gap", marker_gap_, failed) ||
        !read_token(theme, "hud_survival_rail_marker_h", marker_h_, failed) ||
        !read_token(theme, "hud_survival_rail_marker_half", marker_half_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_rise", bar_rise_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_hold", bar_hold_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_fade", bar_fade_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_blink", bar_blink_, failed) ||
        !read_token(theme, "hud_survival_rail_bar_blink_low", bar_blink_low_, failed) ||
        !read_token(theme, "hud_survival_rail_fill_line", fill_line_, failed) ||
        !read_token(theme, "hud_survival_rail_name_x", name_x_, failed) ||
        !read_token(theme, "hud_survival_rail_name_size", name_size_, failed) ||
        !read_token(theme, "hud_survival_rail_text_dy", text_dy_, failed) ||
        !read_token(theme, "hud_survival_rail_number_x", number_x_, failed) ||
        !read_token(theme, "hud_survival_rail_number_size", number_size_, failed) ||
        !read_token(theme, "hud_survival_rail_text_gap", text_gap_, failed) ||
        !read_token(theme, "hud_survival_rail_pearl_gap", pearl_gap_, failed) ||
        !read_token(theme, "hud_survival_rail_pulse_size", pulse_size_, failed) ||
        !read_token(theme, "hud_survival_rail_level_full", level_full_, failed) ||
        !read_token(theme, "hud_survival_rail_stress_onset", stress_onset_, failed) ||
        !read_token(theme, "hud_survival_rail_health_alert", health_alert_, failed) ||
        !read_token(theme, "hud_survival_rail_comfort_low", comfort_low_, failed) ||
        !read_token(theme, "hud_survival_rail_temp_decimals", temp_decimals_, failed) ||
        !read_token(theme, "hud_survival_rail_hit_w", hit_w_, failed) ||
        !read_token(theme, "hud_survival_rail_hit_h", hit_h_, failed) ||
        !read_token(theme, "hud_survival_glyph_line", glyph_line_, failed) ||
        !read_token(theme, "hud_survival_glyph_stem_line", stem_line_, failed)) {
        return false;
    }
    std::vector<HudRun> word;
    if (!theme.words("survival.body.label", word)) {
        failed = "survival.body.label";
        return false;
    }
    if (!label_.set(word, failed) || !read_glyph(theme, "hud_survival_glyph_pulse", pulse_, failed)) {
        return false;
    }
    theme_ = &theme;
    // s.html VIT: heat, hunger, thirst, energy, fatigue, health; draw() walks the rows in this order.
    if (!bind_row(heat_, "survival.body.temp", "hud_survival_glyph_temp", "survival.body.degrees", failed) ||
        !read_glyph(theme, "hud_survival_glyph_temp_stem", heat_.stem, failed) ||
        !bind_row(hunger_, "survival.body.hunger", "hud_survival_glyph_hunger", "survival.body.percent", failed) ||
        !bind_row(thirst_, "survival.body.thirst", "hud_survival_glyph_thirst", "survival.body.percent", failed) ||
        !bind_row(energy_, "survival.body.energy", "hud_survival_glyph_energy", "survival.body.of_full", failed) ||
        !bind_row(fatigue_, "survival.body.fatigue", "hud_survival_glyph_fatigue", "survival.body.percent", failed) ||
        !bind_row(health_, "survival.body.health", "hud_survival_glyph_health", "survival.body.percent", failed)) {
        theme_ = nullptr;
        return false;
    }
    return true;
}

bool SurvivalBodyRail::bind_row(Row& row, const char* word, const char* glyph, const char* format,
                                std::string& failed) {
    if (!row.name.bind_label(*theme_, failed) || !row.number.bind_data(*theme_, failed)) {
        return false;
    }
    std::vector<HudRun> runs;
    if (!theme_->words(word, runs)) {
        failed = word;
        return false;
    }
    if (!row.name.set(runs, failed) || !read_glyph(*theme_, glyph, row.glyph, failed)) {
        return false;
    }
    const std::string joined = std::string(glyph) + "_joined";
    if (!read_token(*theme_, joined.c_str(), row.joined, failed)) {
        return false;
    }
    if (!theme_->words(format, row.format)) {
        failed = format;
        return false;
    }
    return true;
}

bool SurvivalBodyRail::set_number(Row& row, const std::string& text, std::string& failed) {
    // The number as shown is the value the player reads: a new text is a change, and its bar lights (EXT_2 row 11).
    row.changed = row.changed || text != row.text;
    row.text = text;
    std::vector<HudRun> runs = row.format;
    if (!fill_words(runs, {HudPortValue{"value", text}}, failed)) {
        return false;
    }
    return row.number.set(runs, failed);
}

void SurvivalBodyRail::set_scale(Row& row, const SurvivalBodyValue& value, double scale) const {
    // Every bar is a scale from 0 at its low end to `scale` at its high end (EXT_2 row 11): the triangle stands at
    // the value, the comfort zone and the bad ranges at the figure's ranges, all as shares of the bar.
    const auto share = [scale](double units) { return scale > 0.0 ? ase::math::clamp(units / scale, 0.0, 1.0) : 0.0; };
    row.fill = share(value.value);
    row.bad_low = share(value.band.bad_low);
    row.good_low = share(value.band.good_low);
    row.good_high = share(value.band.good_high);
    row.bad_high = share(value.band.bad_high);
}

double SurvivalBodyRail::bar_cover(const Row& row, double elapsed, bool still) const {
    if (all_) {
        return 1.0;
    }
    // In a bad range the bar stays; at the scale's very end in a bad range it blinks (Jan 27.11. 18:33).
    if (row.fill < row.bad_low || row.fill > row.bad_high) {
        const bool end = row.fill <= 0.0 || row.fill >= 1.0;
        if (!end || still || !(bar_blink_ > 0.0)) {
            return 1.0;
        }
        const double phase = ase::math::fmod(static_cast<float>(elapsed), static_cast<float>(bar_blink_));
        return phase < bar_blink_ * GODOT_HALF ? 1.0 : bar_blink_low_;
    }
    if (!row.lit) {
        return 0.0;
    }
    const double age = elapsed - row.lit_at;
    if (still) {
        return age < bar_rise_ + bar_hold_ ? 1.0 : 0.0;  // held motion: whole, then gone at once
    }
    if (age < bar_rise_) {
        return bar_rise_ > 0.0 ? age / bar_rise_ : 1.0;
    }
    if (age < bar_rise_ + bar_hold_) {
        return 1.0;
    }
    if (!(bar_fade_ > 0.0) || age >= bar_rise_ + bar_hold_ + bar_fade_) {
        return 0.0;
    }
    return 1.0 - (age - bar_rise_ - bar_hold_) / bar_fade_;
}

bool SurvivalBodyRail::set(const SurvivalBodyFrame& body, bool all, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_body.unbound";
        return false;
    }
    shown_ = 0;
    all_ = all;
    const double full = level_full_;
    // heat: v.temp.stress > onset ? (v.temp.v < comfort_low ? sky : cut) : life, v.toFixed(1)+'°'; its bar is the
    // scale of CONFORTO, 0 to hud_survival_comfort_span degrees (EXT_2 row 11c, "Wohlfühlbereich wie CONFORTO")
    Row& heat = heat_;
    heat.shown = body.temp.counts;
    if (heat.shown) {
        heat.tone = body.temp_stress > stress_onset_ ? (body.temp.value < comfort_low_ ? sky_ : cut_) : life_;
        set_scale(heat, body.temp, comfort_span_);
        if (!set_number(heat, hud_decimals(body.temp.value, static_cast<int32_t>(temp_decimals_)), failed)) {
            return false;
        }
    }
    // hunger, thirst: of level_full, Math.round(v)+' %'
    Row& hunger = hunger_;
    hunger.shown = body.hunger.counts;
    if (hunger.shown) {
        hunger.tone = ground_;
        set_scale(hunger, body.hunger, full);
        if (!set_number(hunger, hud_percent(body.hunger.value / full), failed)) {
            return false;
        }
    }
    Row& thirst = thirst_;
    thirst.shown = body.thirst.counts;
    if (thirst.shown) {
        thirst.tone = water_;
        set_scale(thirst, body.thirst, full);
        if (!set_number(thirst, hud_percent(body.thirst.value / full), failed)) {
            return false;
        }
    }
    // energy: of level_full, Math.round(v)+' %' (EXT_2 row 11f: "/ 100" is gone)
    Row& energy = energy_;
    energy.shown = body.energy.counts;
    if (energy.shown) {
        energy.tone = time_;
        set_scale(energy, body.energy, full);
        if (!set_number(energy, hud_rounded(body.energy.value, 0), failed)) {
            return false;
        }
    }
    // fatigue: a share, Math.round(f*100)+' %'
    Row& fatigue = fatigue_;
    fatigue.shown = body.fatigue.counts;
    if (fatigue.shown) {
        fatigue.tone = sky_;
        set_scale(fatigue, body.fatigue, 1.0);
        if (!set_number(fatigue, hud_percent(body.fatigue.value), failed)) {
            return false;
        }
    }
    // health: a share 0 to 1 by its owner (MTB_HEALTH in hub_metrics.json), Math.round(v)+' %' on the scale of
    // level_full; alert under health_alert of that scale, otherwise life
    Row& health = health_;
    health.shown = body.health.counts;
    if (health.shown) {
        health.tone = body.health.value * full < health_alert_ ? alert_ : life_;
        set_scale(health, body.health, 1.0);
        if (!set_number(health, hud_percent(body.health.value), failed)) {
            return false;
        }
    }
    for (const Row* row : {&heat_, &hunger_, &thirst_, &energy_, &fatigue_, &health_}) {
        shown_ += row->shown ? 1 : 0;
    }
    return true;
}

void SurvivalBodyRail::stroke_glyph(UiPen& canvas, const ::godot::Transform2D& frame,
                                    const std::vector<UiSvgOutline>& outlines, const ::godot::Vector2& centre,
                                    double size, const ::godot::Color& color, double width, double joined) const {
    // GL[name](x, y, k, c): the path data is written for k = 1 about the origin; the mockup scales it by k about
    // (x, y) and keeps the stroke width, so the points move and the width stays. Its open strokes are L() lines,
    // stroke-linecap round; GL.health names stroke-linejoin round for its closed path.
    const float scale = static_cast<float>(size);
    for (const UiSvgOutline& outline : outlines) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t at = 0; at < outline.points.size(); ++at) {
            placed.points.push_back(centre + outline.points[at] * scale);
        }
        if (joined > 0.0) {
            svg_stroke_joined(canvas, frame, placed, color, width);
        } else {
            svg_stroke_round(canvas, frame, placed, color, width);
        }
    }
}

void SurvivalBodyRail::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    if (theme_ == nullptr) {
        return;
    }
    canvas.draw_set_transform_matrix(frame);
    // THE LINE IS A PEARL CHAIN (EXT_2 rows 11, 11b, 11i, plan rule at 10 and T03): it begins under the word CORPO at
    // top, runs through no symbol and stops hud_survival_rail_pearl_gap radii (half a diameter) before each and
    // goes on as far after it; the symbols are the shown rows' glyphs and, as the lowest pearl, the pulse right
    // under the last row. The gaps follow the rows as they come and go; the line never passes the rail's foot.
    const double pulse_y = row_y_ + row_step_ * static_cast<double>(shown_);
    double cursor = top_;
    const auto pearl = [&](double centre, double radius) {
        const double gap = radius * pearl_gap_;
        const double end = ase::math::min(centre - radius - gap, bottom_);
        if (end > cursor) {
            ::godot::PackedVector2Array piece;
            piece.push_back(::godot::Vector2(static_cast<float>(x_), static_cast<float>(cursor)));
            piece.push_back(::godot::Vector2(static_cast<float>(x_), static_cast<float>(end)));
            svg_polyline_round(canvas, frame, piece, faint_, line_.width());
        }
        cursor = centre + radius + gap;
    };
    for (size_t index = 0; index < shown_; ++index) {
        pearl(row_y_ + row_step_ * static_cast<double>(index), glyph_size_);  // a glyph spans one size about its centre
    }
    pearl(pulse_y, pulse_size_);

    // T(label_x, label_y, 'CORPO', {z, a: start, tr: rotate(turn x label_y), col: --hud2}): the counterpart of SINAIS
    // on the right edge (EXT_2 row 11a): the same height, the same distances to its edge and to its line
    UiTextPlace word;
    word.at = ::godot::Vector2(static_cast<float>(label_x_), static_cast<float>(label_y_));
    word.size = label_size_;
    word.anchor = GODOT_TEXT_ANCHOR_START;
    word.bare = true;  // s.html T writes class o.c without sh: no outline
    word.color = soft_;
    word.opacity = 1.0;
    word.elapsed = elapsed;
    word.still = still;
    word.rotate_deg = label_turn_;
    word.pivot = word.at;
    label_.draw(canvas, frame, word);

    double place = 0.0;
    for (Row* walked : {&heat_, &hunger_, &thirst_, &energy_, &fatigue_, &health_}) {
        Row& row = *walked;
        if (!row.shown) {
            continue;
        }
        const double y = row_y_ + place * row_step_;
        const double delay = row_delay_ * place;
        const double share = fade_.progress(elapsed, delay, still);
        canvas.draw_set_transform_matrix(frame);
        const ::godot::Color tone = faded(row.tone, share);
        const ::godot::Vector2 centre(static_cast<float>(x_), static_cast<float>(y));
        stroke_glyph(canvas, frame, row.stem, centre, glyph_size_, tone, stem_line_, row.joined);
        stroke_glyph(canvas, frame, row.glyph, centre, glyph_size_, tone, glyph_line_, row.joined);

        // The bar is a scale of half the track's length (EXT_2 row 11, Jan 27.11. 18:25): the scale in --hud3, the
        // bad ranges at its ends in the alert tone, the comfort zone in the life tone, never laid over each other
        // (the bridge orders bad_low <= good_low <= good_high <= bad_high), and the triangle at the value.
        // The bar appears on a change of its value and fades again; symbol, word and number stay (bar_cover).
        if (row.changed) {
            row.lit = true;
            row.lit_at = elapsed;
            row.changed = false;
        }
        const double bar = share * bar_cover(row, elapsed, still);
        const double track_y = y + track_dy_;
        if (bar > 0.0) {
            stroke_range(canvas, frame, track_y, 0.0, 1.0, faded(faint_, bar), line_.width());
            stroke_range(canvas, frame, track_y, 0.0, row.bad_low, faded(alert_, bar), fill_line_);
            stroke_range(canvas, frame, track_y, row.bad_high, 1.0, faded(alert_, bar), fill_line_);
            stroke_range(canvas, frame, track_y, row.good_low, row.good_high, faded(life_, bar), fill_line_);
            const float marker_x = static_cast<float>(bar_left_ + (track_right_ - bar_left_) * row.fill);
            const float tip = static_cast<float>(track_y - marker_gap_);
            const float half = static_cast<float>(marker_half_);
            const float top = tip - static_cast<float>(marker_h_);
            ::godot::PackedVector2Array marker;
            marker.push_back(::godot::Vector2(marker_x, tip));
            marker.push_back(::godot::Vector2(marker_x - half, top));
            marker.push_back(::godot::Vector2(marker_x + half, top));
            canvas.draw_colored_polygon(marker, faded(ink_, bar));
        }

        // T(name_x, y+dy, word, {z, a: end, col: tone}) and T(number_x, y+dy, value, {c: d, z, col: --hud2})
        UiTextPlace name;
        name.at = ::godot::Vector2(static_cast<float>(name_x_), static_cast<float>(y + text_dy_));
        name.size = name_size_;
        name.anchor = GODOT_TEXT_ANCHOR_END;
        name.bare = true;  // s.html T writes class o.c without sh: no outline
        name.color = row.tone;
        name.opacity = 1.0;
        name.fade = true;
        name.delay = delay;
        name.elapsed = elapsed;
        name.still = still;
        row.name.draw(canvas, frame, name);
        // Number and word never overlap (EXT_2 row 11f, Jan 27.11. 18:21): both are measured on the face, and a
        // number that would reach into the word stands hud_survival_rail_text_gap left of it instead of at number_x.
        const double word_left = name_x_ - row.name.width(canvas, frame, name_size_);
        const double number_w = row.number.width(canvas, frame, number_size_);
        const double number_at = ase::math::min(number_x_, word_left - text_gap_ - number_w);
        UiTextPlace number;
        number.at = ::godot::Vector2(static_cast<float>(number_at), static_cast<float>(y + text_dy_));
        number.size = number_size_;
        number.anchor = GODOT_TEXT_ANCHOR_START;
        number.bare = true;  // s.html T writes class o.c without sh: no outline
        number.color = soft_;
        number.opacity = 1.0;
        number.fade = true;
        number.delay = delay;
        number.elapsed = elapsed;
        number.still = still;
        row.number.draw(canvas, frame, number);
        place += 1.0;
    }

    // GL.pulse(x, pulse_y, pulse_size, i ? --hud : --hud2): the last pearl, right under the last shown row, no
    // longer on a fixed y (EXT_2 row 11i, Jan 27.11. 18:35)
    canvas.draw_set_transform_matrix(frame);
    // GL.pulse is one open L() line: round ends and round knees, as every open stroke.
    stroke_glyph(canvas, frame, pulse_, ::godot::Vector2(static_cast<float>(x_), static_cast<float>(pulse_y)),
                 pulse_size_, shown_ > 0 ? ink_ : soft_, glyph_line_, 0.0);
}

void SurvivalBodyRail::stroke_range(UiPen& canvas, const ::godot::Transform2D& frame, double track_y, double from,
                                    double to, const ::godot::Color& color, double width) const {
    // A range of no length is no range: a quantity without a comfort zone or without a bad end draws nothing there.
    if (to <= from) {
        return;
    }
    const double span = track_right_ - bar_left_;
    ::godot::PackedVector2Array range;
    range.push_back(::godot::Vector2(static_cast<float>(bar_left_ + span * from), static_cast<float>(track_y)));
    range.push_back(::godot::Vector2(static_cast<float>(bar_left_ + span * to), static_cast<float>(track_y)));
    svg_polyline_round(canvas, frame, range, color, width);
}

bool SurvivalBodyRail::hit_row(const ::godot::Vector2& point, int32_t& index) const {
    // The one target per shown row is row_place(); a tap is asked on the same rect.
    ::godot::Rect2 target;
    for (size_t place = 0; row_place(place, target); ++place) {
        if (point.x >= target.position.x && point.x <= target.get_end().x && point.y >= target.position.y &&
            point.y <= target.get_end().y) {
            index = static_cast<int32_t>(place);
            return true;
        }
    }
    return false;
}

bool SurvivalBodyRail::row_place(size_t index, ::godot::Rect2& place) const {
    // rect x=track_left y=row-hit_h/2 width=hit_w height=hit_h: centred on the row's y.
    if (index >= shown_) {
        return false;
    }
    const double y = row_y_ + row_step_ * static_cast<double>(index);
    const double half = hit_h_ * GODOT_HALF;
    place = ::godot::Rect2(static_cast<float>(track_left_), static_cast<float>(y - half), static_cast<float>(hit_w_),
                           static_cast<float>(hit_h_));
    return true;
}

}  // namespace ase::adp::godot
