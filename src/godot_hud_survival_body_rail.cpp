/**
 * ASE GODOT ADAPTER - HUD SURVIVAL BODY RAIL
 *
 * @file        godot_hud_survival_body_rail.cpp
 * @brief       Binds the body rail CORPO at the right edge of the care view, takes the body's values, answers its rows
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U01, see godot_hud_survival_body_rail.hpp. The
 *              unit reads the hud_survival_rail_* tokens, the colours, words and glyphs, turns the body's values of
 *              each frame into the rows' numbers, tones and scales, and answers the row targets a tap is asked on;
 *              godot_hud_survival_body_rail_draw.cpp draws the rail as the survival mockup's corpo(st) does.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-09
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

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

}  // namespace

bool SurvivalBodyRail::bind(const UiTheme& theme, std::string& failed) {
    if (!line_.bind(theme, failed) || !fade_.bind(theme, "hud_anim_fade", failed) || !ring_.bind(theme, failed) ||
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
    // The number as shown is the value the player reads. A new text moves the number and the triangle in place and
    // never takes the bar back (operator order 2026-11-30: the bars blinked on every step of a value, as the weather
    // group did); the change shows as the number's own light under the open flag (change_cover), and only the flag
    // that opens lights the bar (set).
    row.moved = row.moved || text != row.text;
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
    // A BAR STANDS WHILE ITS FLAG IS OPEN (operator order 2026-11-30): it rises once over bar_rise_ when the row's
    // flag opens and then stands, because a bar that faded under an open flag and lit again on the next value would
    // appear and vanish as the weather group did; a change of the value lights the number instead (change_cover).
    const double age = elapsed - row.lit_at;
    if (still || !(bar_rise_ > 0.0) || age >= bar_rise_) {
        return 1.0;
    }
    return age / bar_rise_;
}

double SurvivalBodyRail::change_cover(const Row& row, double elapsed, bool still) const {
    // The change of a value shows on its number, never on the bar's presence: the number stands in the full ink for
    // bar_hold_ after the change and goes back to the soft ink over bar_fade_; its place and its word never move.
    if (!row.marked) {
        return 0.0;
    }
    const double age = elapsed - row.moved_at;
    if (age < bar_hold_) {
        return 1.0;
    }
    if (still || !(bar_fade_ > 0.0) || age >= bar_hold_ + bar_fade_) {
        return 0.0;
    }
    return 1.0 - (age - bar_hold_) / bar_fade_;
}

double SurvivalBodyRail::close_cover(const Row& row, double elapsed, bool still) const {
    // A closing flag goes softly: bar, word and number of its row fade out together over bar_fade_.
    if (still || !(bar_fade_ > 0.0)) {
        return 0.0;
    }
    const double age = elapsed - row.closed_at;
    return age >= bar_fade_ ? 0.0 : 1.0 - age / bar_fade_;
}

bool SurvivalBodyRail::set(const SurvivalBodyFrame& body, bool all, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_body.unbound";
        return false;
    }
    shown_ = 0;
    rows_ = 0;
    all_ = all;
    const double full = level_full_;
    // heat: v.temp.stress > onset ? (v.temp.v < comfort_low ? sky : cut) : life, v.toFixed(1)+'°'; its bar is the
    // scale of CONFORTO, 0 to hud_survival_comfort_span degrees (EXT_2 row 11c, "Wohlfühlbereich wie CONFORTO")
    Row& heat = heat_;
    heat.shown = body.temp.counts;
    if (heat.shown) {
        // cold is under the figure's own comfort zone, which the bridge writes per figure (EXT_2 row 11)
        heat.tone = body.temp_stress > stress_onset_ ? (body.temp.value < body.temp.band.good_low ? sky_ : cut_) : life_;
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
        health.alert = body.health.value * full < health_alert_;
        health.tone = health.alert ? alert_ : life_;
        set_scale(health, body.health, 1.0);
        if (!set_number(health, hud_percent(body.health.value), failed)) {
            return false;
        }
    }
    // EXT_2 Anhang A R1: at rest the rail draws its pictograms alone; bar, word and number of a row are its flag.
    // ONE FLAG PER TAP (operator order 2026-11-30): only the row whose pictogram was tapped opens, at the place among
    // the shown rows that hit_row answered (body.open_row); "show everything" opens every row. The flag that opens
    // lights its bar once (bar_cover), a row that stays open keeps its bar standing, and a row whose flag closes fades
    // out over bar_fade_ (close_cover). The opening itself is no change of the value: its number does not light.
    opened_ = false;
    for (Row* row : {&heat_, &hunger_, &thirst_, &energy_, &fatigue_, &health_}) {
        const bool open = row->shown && (all || (body.opened && shown_ == body.open_row));
        row->changed = open && !row->open;
        row->closed = !open && row->open && row->shown;
        row->closing = !open && (row->closing || row->closed) && row->shown;
        row->moved = open && !row->changed && row->moved;
        row->open = open;
        opened_ = opened_ || open || row->closing;
        shown_ += row->shown ? 1 : 0;
        rows_ += 1u;
    }
    return true;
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

void SurvivalBodyRail::align(const std::vector<double>& left, double pulse) {
    left_at_ = left;
    pulse_at_ = pulse;
}

double SurvivalBodyRail::row_at(size_t place) const {
    // THE ROWS STAND EVENLY BETWEEN TWO BOUNDS (Jan 16:41 to 16:55, Vigilus 16:54 and 16:58): the first glyph on
    // hud_survival_rail_row_y, the height of the left rail's first pearl, and the pulse rows_ steps of
    // hud_survival_rail_row_step below it, on the height of the left rail's system glyph (rule P; the step is their
    // distance over the rows). The shown glyphs share that span in equal steps and the pulse takes the place after the
    // last; the left rail's middle pearls carry meaning of their own and never place a row here
    // (align): the upper bound is the left rail's first pearl, the lower its system glyph, read this frame; without a
    // left rail the place table holds both, the first glyph on row_y_ and the pulse rows_ steps below it
    const bool left = !left_at_.empty();
    const double top = left ? left_at_.front() : row_y_;
    const double bottom = left ? pulse_at_ : row_y_ + row_step_ * static_cast<double>(rows_);
    const double parts = static_cast<double>(shown_ > 0u ? shown_ : 1u);
    return top + (bottom - top) * static_cast<double>(place) / parts;
}

bool SurvivalBodyRail::row_place(size_t index, ::godot::Rect2& place) const {
    // rect x=track_left y=row-hit_h/2 width=hit_w height=hit_h: centred on the row's y.
    if (index >= shown_) {
        return false;
    }
    const double y = row_at(index);
    const double half = hit_h_ * GODOT_HALF;
    place = ::godot::Rect2(static_cast<float>(track_left_), static_cast<float>(y - half), static_cast<float>(hit_w_),
                           static_cast<float>(hit_h_));
    return true;
}

}  // namespace ase::adp::godot
