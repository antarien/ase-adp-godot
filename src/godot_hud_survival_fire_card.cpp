/**
 * ASE GODOT ADAPTER - HUD SURVIVAL FIRE CARD
 *
 * @file        godot_hud_survival_fire_card.cpp
 * @brief       Binds the fire card FOGUEIRA to its tokens, glyphs and words and takes the frame of the camp fire, as
 *              the survival mockup's fireCard(st) reads st
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U04, see godot_hud_survival_fire_card.hpp. The
 *              drawing of the card stands in godot_hud_survival_fire_card_draw.cpp, its width and depth as one flag
 *              in godot_hud_survival_fire_card_measure.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, B0657, carrier N0448, B1111
 * @created     2026-11-20
 * @modified    2026-11-29
 * @version     00.00.22.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_fire_card.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/rect2.hpp>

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

/** Reads the word texts.hud.<key> into `block`; false with the key in `failed`. */
bool read_word(const UiTheme& theme, const char* key, UiTextBlock& block, std::string& failed) {
    std::vector<HudRun> runs;
    if (!theme.words(key, runs)) {
        failed = key;
        return false;
    }
    return block.set(runs, failed);
}

}  // namespace

bool SurvivalFireCard::bind(const UiTheme& theme, std::string& failed) {
    if (!line_.bind(theme, failed) || !flag_.bind(theme, failed) || !fade_.bind(theme, "hud_anim_fade", failed) ||
        !title_.bind_label(theme, failed) || !fuel_.bind_data(theme, failed) || !air_.bind_label(theme, failed) ||
        !smoke_.bind_label(theme, failed) || !ash_word_.bind_label(theme, failed) ||
        !ash_kg_.bind_data(theme, failed) || !burn_.bind_data(theme, failed)) {
        return false;
    }
    if (!read_color(theme, "OVERLAY_INK_FAINT", faint_, failed) || !read_color(theme, "OVERLAY_INK_SOFT", soft_, failed) ||
        !read_color(theme, "DOMAIN_CUT", cut_, failed) || !read_color(theme, "DOMAIN_GROUND", ground_, failed) ||
        !read_color(theme, "DOMAIN_FLOW", flow_, failed) || !read_color(theme, "DOMAIN_ALERT", alert_, failed)) {
        return false;
    }
    if (!read_token(theme, "hud_survival_fire_anchor_y", anchor_y_, failed) ||
        !read_token(theme, "hud_survival_fire_elbow_y", elbow_y_, failed) ||
        !read_token(theme, "hud_survival_fire_title_dy", title_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_title_size", title_size_, failed) ||
        !read_token(theme, "hud_survival_fire_stage_dx", stage_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_stage_step", stage_step_, failed) ||
        !read_token(theme, "hud_survival_fire_stage_dy", stage_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_stage_size", stage_size_, failed) ||
        !read_token(theme, "hud_survival_fire_ring_radius", ring_radius_, failed) ||
        !read_token(theme, "hud_survival_fire_ring_line", ring_line_, failed) ||
        !read_token(theme, "hud_survival_fire_log_dy", log_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_log_top", log_top_, failed) ||
        !read_token(theme, "hud_survival_fire_log_w", log_w_, failed) ||
        !read_token(theme, "hud_survival_fire_log_h", log_h_, failed) ||
        !read_token(theme, "hud_survival_fire_log_round", log_round_, failed) ||
        !read_token(theme, "hud_survival_fire_log_line", log_line_, failed) ||
        !read_token(theme, "hud_survival_fire_fill_inset", fill_inset_, failed) ||
        !read_token(theme, "hud_survival_fire_fill_w", fill_w_, failed) ||
        !read_token(theme, "hud_survival_fire_fill_h", fill_h_, failed) ||
        !read_token(theme, "hud_survival_fire_fill_round", fill_round_, failed) ||
        !read_token(theme, "hud_survival_fire_fuel_dx", fuel_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_fuel_dy", fuel_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_fuel_size", fuel_size_, failed) ||
        !read_token(theme, "hud_survival_fire_row_glyph_dy", row_glyph_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_row_word_dy", row_word_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_row_word_size", row_word_size_, failed) ||
        !read_token(theme, "hud_survival_fire_air_dx", air_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_air_size", air_size_, failed) ||
        !read_token(theme, "hud_survival_fire_air_word_dx", air_word_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_smoke_dx", smoke_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_smoke_size", smoke_size_, failed) ||
        !read_token(theme, "hud_survival_fire_smoke_word_dx", smoke_word_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_dx", ash_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_dy", ash_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_size", ash_size_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_word_dx", ash_word_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_kg_dx", ash_kg_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_kg_decimals", ash_kg_decimals_, failed) ||
        !read_token(theme, "hud_survival_fire_ash_empty", ash_empty_, failed) ||
        !read_token(theme, "hud_survival_fire_burn_dx", burn_dx_, failed) ||
        !read_token(theme, "hud_survival_fire_burn_dy", burn_dy_, failed) ||
        !read_token(theme, "hud_survival_fire_burn_unit_s", burn_unit_s_, failed) ||
        !read_token(theme, "hud_survival_fire_burn_decimals", burn_decimals_, failed) ||
        !read_token(theme, "hud_survival_glyph_line", glyph_line_, failed) ||
        !read_token(theme, "hud_survival_fire_glyph_air_line", air_line_, failed) ||
        !read_token(theme, "hud_survival_fire_glyph_dot_line", dot_line_, failed) ||
        !read_token(theme, "hud_survival_fire_glyph_ember_dot_radius", ember_dot_, failed) ||
        !read_token(theme, "hud_survival_fire_glyph_ash_dot_radius", ash_dot_, failed)) {
        return false;
    }
    // STG = [['ignite','ACENDER'], ['flame','CHAMA'], ['charcoal','CARVÃO'], ['ember','BRASA'], ['ash','CINZA']]
    stages_.assign(STAGES, Stage());
    if (!bind_stage(theme, stages_[0], "hud_survival_fire_glyph_ignite", "hud_survival_fire_glyph_ignite_line",
                    "survival.fire.stage.0", failed) ||
        !bind_stage(theme, stages_[1], "hud_survival_fire_glyph_flame", nullptr, "survival.fire.stage.1", failed) ||
        !bind_stage(theme, stages_[2], "hud_survival_fire_glyph_charcoal", nullptr, "survival.fire.stage.2", failed) ||
        !bind_stage(theme, stages_[3], "hud_survival_fire_glyph_ember", nullptr, "survival.fire.stage.3", failed) ||
        !bind_stage(theme, stages_[4], "hud_survival_fire_glyph_ash", nullptr, "survival.fire.stage.4", failed)) {
        return false;
    }
    double mark_line = 0.0;
    if (!read_glyph(theme, "hud_survival_fire_glyph_charcoal_mark", stages_[2].mark, failed) ||
        !read_token(theme, "hud_survival_fire_glyph_charcoal_mark_line", mark_line, failed) ||
        !read_glyph(theme, "hud_survival_fire_glyph_ember_dots", stages_[3].dots, failed) ||
        !read_glyph(theme, "hud_survival_fire_glyph_ash_dots", stages_[4].dots, failed) ||
        !read_glyph(theme, "hud_survival_fire_glyph_air", air_glyph_, failed) ||
        !read_glyph(theme, "hud_survival_fire_glyph_smoke", smoke_glyph_, failed)) {
        return false;
    }
    stages_[2].mark_line = mark_line;
    stages_[3].dot_radius = ember_dot_;
    stages_[4].dot_radius = ash_dot_;
    if (!theme.words("survival.fire.title", title_runs_)) {
        failed = "survival.fire.title";
        return false;
    }
    if (!theme.words("survival.fire.fuel", fuel_runs_)) {
        failed = "survival.fire.fuel";
        return false;
    }
    if (!read_word(theme, "survival.fire.air", air_, failed) || !read_word(theme, "survival.fire.smoke", smoke_, failed) ||
        !read_word(theme, "survival.fire.ash", ash_word_, failed)) {
        return false;
    }
    if (!theme.words("survival.fire.ash_kg", ash_kg_runs_)) {
        failed = "survival.fire.ash_kg";
        return false;
    }
    if (!theme.words("survival.fire.burn", burn_runs_)) {
        failed = "survival.fire.burn";
        return false;
    }
    // The burn time is drawn in a unit of the word (seconds per unit); a unit of none would divide by zero.
    if (!(burn_unit_s_ > 0.0)) {
        failed = "hud_survival_fire_burn_unit_s: above 0";
        return false;
    }
    theme_ = &theme;
    return true;
}

bool SurvivalFireCard::bind_stage(const UiTheme& theme, Stage& stage, const char* glyph, const char* line,
                                  const char* word, std::string& failed) {
    if (!read_glyph(theme, glyph, stage.glyph, failed)) {
        return false;
    }
    stage.line = glyph_line_;
    if (line != nullptr && !read_token(theme, line, stage.line, failed)) {
        return false;
    }
    return plain_word(theme, word, stage.word, failed);
}

bool SurvivalFireCard::set(const SurvivalFireFrame& fire, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.survival_fire.unbound";
        return false;
    }
    // if (!st.fire) return '': the card stands while a camp fire stands by the figure.
    shown_ = fire.shown;
    // EXT_2 row 16: the card stands only where its fire was projected this frame.
    placed_ = fire.placed;
    // EXT_2 row 15: the resting stick's place the card keeps 16 lg clear of; R6 (T02, B1111): context stands only on
    // free ground, so the chips of the action fan are kept clear the same way
    keeps_ = fire.keeps;
    // EXT_2 row 16: and only after a tap on the fire; otherwise nothing of the card is visible.
    opened_ = fire.opened;
    fire_ = fire.fire;
    if (!shown_) {
        return true;
    }
    if (fire.stage < 0 || fire.stage >= static_cast<int32_t>(stages_.size())) {
        failed = "hud.survival_fire.stage: 0 to 4";
        return false;
    }
    stage_ = fire.stage;
    fuel_share_ = fire.fuel < 0.0 ? 0.0 : (fire.fuel > 1.0 ? 1.0 : fire.fuel);
    toxic_ = fire.toxic;
    oxygen_ = fire.oxygen < 0.0 ? 0.0 : (fire.oxygen > 1.0 ? 1.0 : fire.oxygen);
    graded_ = fire.graded;
    aired_ = fire.aired;
    // 'FOGUEIRA · ' + STG[st.stage][1]
    std::vector<HudRun> title = title_runs_;
    if (!fill_words(title, {HudPortValue{"stage", stages_[static_cast<size_t>(stage_)].word}}, failed) ||
        !title_.set(title, failed)) {
        return false;
    }
    // 'LENHA ' + Math.round(st.fuel * 100) + ' %'
    std::vector<HudRun> fuel = fuel_runs_;
    if (!fill_words(fuel, {HudPortValue{"value", hud_rounded(fuel_share_ * GODOT_PERCENT, 0)}}, failed) ||
        !fuel_.set(fuel, failed)) {
        return false;
    }
    // What the fire leaves (ingle.left.v1 ash_kg): the kg of ash right of CINZA; the heap inks with it.
    ash_kg_value_ = fire.ash_kg < 0.0 ? 0.0 : fire.ash_kg;
    std::vector<HudRun> ash_kg = ash_kg_runs_;
    if (!fill_words(ash_kg,
                    {HudPortValue{"value", hud_rounded(ash_kg_value_, static_cast<int32_t>(ash_kg_decimals_))}},
                    failed) ||
        !ash_kg_.set(ash_kg, failed)) {
        return false;
    }
    // How long the fire lasts (ingle.left.v1 burn_left): the burn time under LENHA, shown while the cell burns at a
    // rate; a cell that heats or is ash has none.
    burning_ = fire.burning;
    if (!burning_) {
        return true;
    }
    const double left = fire.burn_left < 0.0 ? 0.0 : fire.burn_left;
    std::vector<HudRun> burn = burn_runs_;
    if (!fill_words(burn,
                    {HudPortValue{"value",
                                  hud_rounded(left / burn_unit_s_, static_cast<int32_t>(burn_decimals_))}},
                    failed)) {
        return false;
    }
    return burn_.set(burn, failed);
}

}  // namespace ase::adp::godot
