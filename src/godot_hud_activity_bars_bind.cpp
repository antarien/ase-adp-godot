/**
 * ASE GODOT ADAPTER - HUD ACTIVITY BARS BINDING
 *
 * @file        godot_hud_activity_bars_bind.cpp
 * @brief       ActivityBars::bind: reads hud.bars, the tokens hud_bars_* and hud_band_bars_*, the switch and the shade
 * @description The binding half of ActivityBars (godot_hud_activity_bars_draw.hpp): every token and colour the bars
 *              draw with, the words of the band switch, the actions of hud.bars with their tone, tools and measure,
 *              the shader of a bar, and the number of places of the band row. Split from
 *              godot_hud_activity_bars_draw.cpp, which steps, draws and hits the bars, when the band row took its
 *              places from the surface width (PLAN_ASE_VIVARIUM_LANDSCAPE E29, operator 2026-12-09 14:15): binding the
 *              configuration once is a responsibility of its own beside the drawing of every frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-09
 * @modified    2026-12-10
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_bars_draw.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_hud_place_formula.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/rsm/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/** Reads every token of `slots`; false with the first missing name in `failed`. */
bool read_tokens(const UiTheme& theme, std::initializer_list<std::pair<const char*, double*>> slots,
                 std::string& failed) {
    for (const std::pair<const char*, double*>& slot : slots) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    return true;
}

/** The items of hud.bars.`code`.items into `out`, each an item hud.items names; false with the bad one in `failed`. */
bool read_items(const UiTheme& theme, const ::godot::Dictionary& entry, const std::string& code,
                std::vector<std::string>& out, std::string& failed) {
    const ::godot::Variant value = entry.get("items", ::godot::Variant());
    if (value.get_type() != ::godot::Variant::ARRAY) {
        failed = "hud.bars." + code + ".items";
        return false;
    }
    const ::godot::Array list = value;
    out.clear();
    for (int64_t index = 0; index < list.size(); ++index) {
        const ::godot::Variant item = list[index];
        std::string widget;
        std::string id;
        if (item.get_type() == ::godot::Variant::STRING) {
            const ::godot::String text = item;
            id = utf8_of(text);
        }
        if (id.empty() || !theme.item_widget_class(id, widget)) {
            failed = "hud.bars." + code + ".items[" + std::to_string(index) + "]: no item of hud.items";
            return false;
        }
        out.push_back(id);
    }
    return true;
}

}  // namespace

bool ActivityBars::bind(const UiTheme& theme, const ::godot::Dictionary& root, std::string& failed) {
    double text_x = 0.0;
    double text_y = 0.0;
    if (!read_tokens(theme,
                     {{"hud_bars_x", &layout_.x}, {"hud_bars_base", &layout_.base}, {"hud_bars_w", &layout_.w},
                      {"hud_bars_gap", &layout_.gap}, {"hud_bars_unit", &layout_.unit},
                      {"hud_bars_unit_m3", &layout_.unit_m3}, {"hud_bars_h", &layout_.h},
                      {"hud_bars_hit_pad", &layout_.pad}, {"hud_bars_dim_alpha", &dim_}, {"hud_line", &line_},
                      {"hud_bars_text_x", &text_x}, {"hud_bars_text_y", &text_y},
                      {"hud_bars_text_size", &text_size_}, {"hud_bars_text_decimals", &decimals_},
                      {"hud_bars_text_decimals_m3", &decimals_m3_}},
                     failed)) {
        return false;
    }
    double band_text_x = 0.0;
    double band_text_y = 0.0;
    double switch_x = 0.0;
    double switch_y = 0.0;
    double switch_w = 0.0;
    double switch_h = 0.0;
    if (!read_tokens(theme,
                     {{"hud_band_bars_x", &band_layout_.x}, {"hud_band_bars_base", &band_layout_.base},
                      {"hud_band_bars_w", &band_layout_.w}, {"hud_band_bars_gap", &band_layout_.gap},
                      {"hud_band_bars_unit", &band_layout_.unit}, {"hud_band_bars_unit_m3", &band_layout_.unit_m3},
                      {"hud_band_bars_h", &band_layout_.h},
                      {"hud_band_bars_hit_pad", &band_layout_.pad}, {"hud_band_bars_text_x", &band_text_x},
                      {"hud_band_bars_text_y", &band_text_y}, {"hud_band_switch_x", &switch_x},
                      {"hud_band_switch_y", &switch_y}, {"hud_band_switch_w", &switch_w},
                      {"hud_band_switch_h", &switch_h}, {"hud_band_switch_text_size", &switch_text_size_},
                      {"hud_band_switch_text_dy", &switch_text_dy_}, {"hud_band_switch_alpha", &switch_alpha_}},
                     failed)) {
        return false;
    }
    // THE BAND ROW FILLS THE SURFACE SYMMETRICALLY (PLAN_ASE_VIVARIUM_LANDSCAPE E29, operator 2026-12-09 14:15 and
    // 14:25-14:27): the blue glass bar is the row's first bar, the row starts at its left edge x and ends x short of the
    // right edge. hud_band_bars_gap is the ceiling of the gap: the row takes the fewest places whose gap stays at most
    // that ceiling, n = ceil((S.size.x − 2 · x + gap) / (w + gap)), and the gap closes to the one that fills the row
    // exactly, g = (S.size.x − 2 · x − n · w) / (n − 1). S.size.x is the frame width of the drawn surface, surface
    // width / unit, which place_hud_tokens writes under GODOT_HUD_SURFACE_WIDTH (hud_frame_width stays the 360 units
    // of the short side and gave the portrait row on every surface); the half-wide bars of a landscape surface
    // (hud_band_bars_w through vivarium_hud_place.json) give the row more places, portrait keeps its 20 at the gap 6.
    double frame_w = 0.0;
    if (!read_tokens(theme, {{GODOT_HUD_SURFACE_WIDTH, &frame_w}}, failed)) {
        return false;
    }
    if (!activity_bars_row(frame_w, band_layout_.x, band_layout_.w, band_layout_.gap, band_places_, band_layout_.gap)) {
        failed = "hud_band_bars_w";
        return false;
    }
    if (!theme.color("OVERLAY_INK", ink_)) {
        failed = "OVERLAY_INK";
        return false;
    }
    if (!theme.color("OVERLAY_SHADOW", ground_)) {
        failed = "OVERLAY_SHADOW";
        return false;
    }
    ground_.a = static_cast<float>(switch_alpha_);
    text_at_ = ::godot::Vector2(static_cast<float>(text_x), static_cast<float>(text_y));
    band_text_at_ = ::godot::Vector2(static_cast<float>(band_text_x), static_cast<float>(band_text_y));
    // the number belongs to its bar and rises with it (Jan 15:57 to 15:59): at the full bar it stands on
    // band_text_at_, so its offset to the bar's top left is taken against the full bar of the first place
    band_text_off_ = band_text_at_ - ::godot::Vector2(static_cast<float>(band_layout_.x),
                                                      static_cast<float>(band_layout_.base - band_layout_.h));
    switch_ = ::godot::Rect2(static_cast<float>(switch_x), static_cast<float>(switch_y), static_cast<float>(switch_w),
                             static_cast<float>(switch_h));
    // The words of the switch, by GODOT_RSM_BAND_*: the content a tap turns the band to.
    words_.clear();
    words_.resize(2u);
    for (const std::pair<uint32_t, const char*>& word : std::initializer_list<std::pair<uint32_t, const char*>>{
             {GODOT_RSM_BAND_SLOTS, "band.slots"}, {GODOT_RSM_BAND_BARS, "band.bars"}}) {
        std::string text;
        if (!plain_word(theme, word.second, text, failed) || !words_[word.first].bind_label(theme, failed) ||
            !words_[word.first].set(text, failed)) {
            return false;
        }
    }

    // hud.bars: one entry per action code BDI_CONST_ACTION_*, its domain tone and the tools whose holding lights it.
    ::godot::Dictionary hud;
    ::godot::Dictionary bars;
    if (!read_section(root, "hud", hud) || !read_section(hud, "bars", bars)) {
        failed = "hud.bars";
        return false;
    }
    actions_.clear();
    cubic_.clear();
    const ::godot::Array keys = bars.keys();
    for (int64_t index = 0; index < keys.size(); ++index) {
        const ::godot::String key = keys[index];
        if (key.begins_with("_")) {
            continue;
        }
        const std::string code = utf8_of(key);
        ::godot::Dictionary entry;
        ::godot::String tone;
        ActivityBarsAction action;
        if (!key.is_valid_int() || key.to_int() < 0 || key.to_int() >= static_cast<int64_t>(GODOT_RSM_ACTION_NONE)) {
            failed = "hud.bars." + code + ": no action code";
            return false;
        }
        if (!read_section(bars, code.c_str(), entry) || !read_text(entry, "tone", tone) ||
            !theme.tone(utf8_of(tone), action.tone)) {
            failed = "hud.bars." + code + ".tone";
            return false;
        }
        if (!read_items(theme, entry, code, action.items, failed)) {
            return false;
        }
        // THE QUANTITY COMES IN THE UNIT OF THE WORKING MODULE (litres, cuts, cubic metres): measure names it, and
        // the height of one quantity is the SHA token of that measure (hud_bars_unit, hud_bars_unit_m3)
        ::godot::String measure;
        if (!read_text(entry, "measure", measure) || (measure != "units" && measure != "m3")) {
            failed = "hud.bars." + code + ".measure";
            return false;
        }
        action.measure = utf8_of(measure);
        action.code = static_cast<uint32_t>(key.to_int());
        if (measure == "m3") {
            cubic_.push_back(action.code);
        }
        actions_.push_back(action);
    }
    if (actions_.empty()) {
        failed = "hud.bars: no action";
        return false;
    }
    if (!data_.bind_data(theme, failed)) {
        return false;
    }
    // THE LOOK OF A BAR: hud_rsm_bar.gdshader with the uniforms of its tokens. A shader that does not load leaves
    // the shade not ready (load_plant_shader logs it), and the bars are drawn flat through the pen.
    double edge = 0.0;
    double grid_line = 0.0;
    double grid_alpha = 0.0;
    if (!read_tokens(theme,
                     {{"hud_rsm_bar_lift", &lift_}, {"hud_rsm_bar_glow", &glow_}, {"hud_rsm_bar_edge", &edge},
                      {"hud_rsm_bar_grid_line", &grid_line}, {"hud_rsm_bar_grid_alpha", &grid_alpha}},
                     failed)) {
        return false;
    }
    material_.unref();
    const ::godot::Ref<::godot::Shader> shader = load_plant_shader(GODOT_RSM_BAR_SHADER_FILE);
    if (shader.is_valid()) {
        material_.instantiate();
        material_->set_shader(shader);
        material_->set_shader_parameter("bar_edge", edge);
        material_->set_shader_parameter("bar_grid_line", grid_line);
        material_->set_shader_parameter("bar_grid_alpha", grid_alpha);
    }
    // the milestone strip and the record line over the bars of the band (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7)
    if (!goal_.bind(theme, failed) || !sess_.bind(theme, failed)) {
        return false;
    }
    places_.clear();
    drawn_ = false;
    switch_drawn_ = false;
    drawn_layout_ = &layout_;
    return true;
}

}  // namespace ase::adp::godot
