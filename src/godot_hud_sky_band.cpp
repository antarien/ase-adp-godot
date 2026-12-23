/**
 * ASE GODOT ADAPTER - HUD SKY BAND
 *
 * @file        godot_hud_sky_band.cpp
 * @brief       The band at the top of the care view: clock, battery, the day's chain, weather, date, season, debug
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4; the lines keyed by the values they write and the glyphs
 *              readied ahead of their show (PLAN_ASE_TICK T.7 point 5), see godot_hud_sky_band.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:5606 - observe the sky
 * @actor       Sky Watch Guide (SKYWATGUI)
 * @register    N0460 (flora.day.v1: light hours, season; flora.phase.v1: phase starts), N0449 (sky.weather.v1), carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-07
 * @version     00.00.23.00026 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_sky_band.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_chip.hpp>
#include <ase/adp/godot/godot_hud_ui_raster.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>
#include <ase/adp/godot/hud/weather/types.hpp>
#include <ase/adp/godot/hud/window/types.hpp>

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {


bool SkyBand::bind(const UiTheme& theme, std::string& failed) {
    // Operator order 2026-11-30 (PLAN EXT_2 row 5): the weather group stands left of the calendar's needle, right
    // aligned to it as the time stands right of it left aligned, and in the type sizes of the time. Its lines are
    // therefore read from the readout of the needle (ArcReadout::bind) and never set twice: cloud and temperature
    // take the date line, the wind the line below, both end as far left of the needle as the readout starts right
    // of it. Each glyph is its words' size times hud_band_weather_glyph_scale, its centre stands
    // hud_band_weather_glyph_lift of that size above their baseline, and the draw places it left of its words.
    double needle_x = 0.0;
    double readout_x = 0.0;
    double glyph_scale = 0.0;
    double glyph_lift = 0.0;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_arc_needle_x", &needle_x},
             {"hud_arc_readout_x", &readout_x},
             {"hud_arc_date_y", &temp_y_},
             {"hud_arc_date_size", &temp_size_},
             {"hud_arc_next_y", &wind_text_y_},
             {"hud_arc_next_size", &wind_text_size_},
             {"hud_band_weather_glyph_scale", &glyph_scale},
             {"hud_band_weather_glyph_lift", &glyph_lift},
             {"hud_band_weather_rise", &weather_rise_},
             {"hud_band_weather_hold", &weather_hold_},
             {"hud_band_weather_fade", &weather_fade_},
             {"hud_band_hit_x", &hit_x_},
             {"hud_band_hit_y", &hit_y_},
             {"hud_band_hit_w", &hit_w_},
             {"hud_band_hit_h", &hit_h_},
             {"hud_band_debug_x", &debug_x_},
             {"hud_band_debug_y", &debug_y_},
             {"hud_band_debug_radius", &debug_radius_},
             {"hud_band_debug_size", &debug_size_},
             {"hud_band_debug_off_alpha", &debug_off_alpha_},
             {"hud_band_debug_hit", &debug_hit_},
             {"hud_band_sun_x", &sun_x_},
             {"hud_band_sun_step", &sun_step_},
             {"hud_band_sun_y", &sun_y_},
             {"hud_band_sun_size", &sun_size_},
             {"hud_band_decimals", &decimals_},
             {"hud_line_frame", &line_frame_},
             {"hud_line_chip", &line_chip_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    temp_x_ = needle_x - (readout_x - needle_x);
    wind_text_x_ = temp_x_;
    weather_size_ = temp_size_ * glyph_scale;
    wind_size_ = wind_text_size_ * glyph_scale;
    weather_y_ = temp_y_ - temp_size_ * glyph_lift;
    wind_y_ = wind_text_y_ - wind_text_size_ * glyph_lift;
    weather_x_ = temp_x_ - weather_size_ * GODOT_HALF;  // until the first draw measures the words
    wind_x_ = wind_text_x_ - wind_size_ * GODOT_HALF;
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{{"OVERLAY_INK", &ink_},
                                                                       {"OVERLAY_INK_SOFT", &soft_},
                                                                       {"DOMAIN_SKY", &sky_},
                                                                       {"DOMAIN_FLOW", &flow_},
                                                                       {"DOMAIN_CUT", &cut_},
                                                                       {"DEBUG_INK_ON", &debug_ink_},
                                                                       {"DEBUG_LINE", &debug_edge_},
                                                                       {"DEBUG_BUTTON_ON", &debug_fill_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{{"band_temp", &temp_words_},
                                                                            {"band_wind", &wind_words_}}) {
        if (!theme.words(slot.first, *slot.second)) {
            failed = std::string("texts.hud.") + slot.first;
            return false;
        }
    }

    // One day and one night glyph per kind of weather the port names.
    weather_.clear();
    for (const char* kind : {GODOT_HUD_WEATHER_CLEAR, GODOT_HUD_WEATHER_PCLOUD, GODOT_HUD_WEATHER_CLOUDY,
                             GODOT_HUD_WEATHER_DRIZZLE, GODOT_HUD_WEATHER_RAIN, GODOT_HUD_WEATHER_SNOW,
                             GODOT_HUD_WEATHER_FOG}) {
        SkyBandWeatherGlyph glyph;
        glyph.kind = kind;
        const std::string key = std::string("weather_glyph.") + kind;
        if (!bind_word_icon(theme, key + ".day", glyph.day, failed) ||
            !bind_word_icon(theme, key + ".night", glyph.night, failed)) {
            return false;
        }
        weather_.push_back(glyph);
    }
    if (!bind_word_icon(theme, "band_wind_glyph", wind_glyph_, failed) ||
        !bind_word_icon(theme, "band_debug_glyph", debug_glyph_, failed) || !sun_.bind(theme, "ICON_SUN", failed) ||
        !moon_.bind(theme, "ICON_MOON", failed)) {
        return false;
    }

    // The thresholds of perception are the spec's levels, never a number of this unit.
    const std::vector<uint32_t>& levels = theme.spec().levels;
    if (levels.size() < 3) {
        failed = "hud.perception.levels";
        return false;
    }
    level_temp_ = levels[1];
    level_wind_ = levels[2];

    // The debug switch is missing only in the release build; every other build keeps it, the test group's Play
    // Store deployments too (EXT_2 row 6, Jan 27.11. 18:44). The release preset alone names the custom feature.
    debug_kept_ = !::godot::OS::get_singleton()->has_feature(GODOT_FEATURE_RELEASE);

    temp_set_.clear();
    wind_set_.clear();
    build_ = HudBuild();
    icons_key_ = 0u;
    icons_next_ = 0u;
    return temp_.bind_data(theme, failed) && wind_.bind_data(theme, failed);
}

void SkyBand::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // THE BAND READIES BEFORE IT SHOWS AND AGAIN ONLY FOR CHANGED LINES (T.7 point 5): the window run 1130ze built the
    // band in its first frame, 67.2 ms, and draw_band stood at 66.6 ms in the second of fps=45 of 2026-12-05. As
    // HandSlot::ready does for the hand, every glyph the band can draw is asked for its advance at its raster first,
    // one unit each (UiIcon::advance shapes and rasters it there once per size); then the faces of both lines are
    // warmed at their rasters (the digits and the theme's alphabet, so a new temperature finds its glyphs rastered)
    // and the lines as set are readied whole. The key names the lines and their rasters; while it stands readied,
    // nothing runs.
    const ::godot::Transform2D device = canvas.screen() * frame;
    const int64_t temp_raster = hud_raster(device, temp_size_);
    const int64_t wind_raster = hud_raster(device, wind_text_size_);
    uint64_t key = hud_build_text(hud_build_text(0u, temp_set_), wind_set_);
    key = hud_build_number(hud_build_number(key, temp_raster), wind_raster);
    if (!hud_build_open(build_, key)) {
        return;
    }
    const int64_t before = budget;
    std::vector<std::pair<const UiIcon*, double>> icons = {
        {&sun_, sun_size_}, {&moon_, sun_size_}, {&wind_glyph_, wind_size_}, {&debug_glyph_, debug_size_}};
    for (const SkyBandWeatherGlyph& glyph : weather_) {
        icons.push_back({&glyph.day, weather_size_});
        icons.push_back({&glyph.night, weather_size_});
    }
    uint64_t scale = 0u;
    for (const std::pair<const UiIcon*, double>& icon : icons) {
        scale = hud_build_number(scale, hud_raster(device, icon.second));
    }
    if (scale != icons_key_) {
        icons_key_ = scale;  // a new scale of the band: every glyph is readied again at its new raster
        icons_next_ = 0u;
    }
    while (icons_next_ < icons.size() && budget > 0) {
        const std::pair<const UiIcon*, double>& icon = icons[icons_next_];
        (void)icon.first->advance(static_cast<double>(hud_raster(device, icon.second)));
        --budget;
        ++icons_next_;
    }
    temp_.warm(canvas, frame, temp_size_, budget);
    wind_.warm(canvas, frame, wind_text_size_, budget);
    bool lines = temp_.ready(canvas, frame, temp_size_, budget);
    lines = wind_.ready(canvas, frame, wind_text_size_, budget) && lines;
    hud_build_spend(build_, before - budget);
    // a warm that still had budget after it ended its pass: the faces stand warm at both rasters
    hud_build_close(build_, icons_next_ >= icons.size() && lines && budget > 0);
}

std::string SkyBand::decimal(double value) const {
    const int decimals = static_cast<int>(decimals_);
    return hud_decimals(value, decimals);
}

double SkyBand::weather_opacity(const SkyBandFrame& now) const {
    if (!weather_lit_) {
        return 0.0;
    }
    const double age = now.elapsed - weather_lit_at_;
    if (now.still) {
        return age < weather_rise_ + weather_hold_ ? 1.0 : 0.0;  // held motion: whole, then gone at once
    }
    if (age < weather_rise_) {
        return weather_rise_ > 0.0 ? age / weather_rise_ : 1.0;
    }
    if (age < weather_rise_ + weather_hold_) {
        return 1.0;
    }
    if (!(weather_fade_ > 0.0) || age >= weather_rise_ + weather_hold_ + weather_fade_) {
        return 0.0;
    }
    return 1.0 - (age - weather_rise_ - weather_hold_) / weather_fade_;
}

void SkyBand::keep_word(const UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                        const UiTextPlace& place) {
    const double wide = block.width(canvas, frame, place.size);
    drawn_.push_back(::godot::Rect2(static_cast<float>(place.at.x - wide * place.anchor),
                                    static_cast<float>(place.at.y - place.size), static_cast<float>(wide),
                                    static_cast<float>(place.size)));
}

void SkyBand::keep_glyph(const ::godot::Vector2& centre, double size) {
    const float half = static_cast<float>(size * GODOT_HALF);
    drawn_.push_back(::godot::Rect2(centre - ::godot::Vector2(half, half), ::godot::Vector2(half + half, half + half)));
}

void SkyBand::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

bool SkyBand::weather_place(::godot::Rect2& out, std::string& key) const {
    if (!weather_shown_) {
        return false;
    }
    const float half = static_cast<float>(weather_size_ * GODOT_HALF);
    out = ::godot::Rect2(static_cast<float>(weather_x_) - half, static_cast<float>(weather_y_) - half, half + half,
                         half + half);
    key = weather_seen_ + "_" + wind_seen_;
    return true;
}

bool SkyBand::draw_day(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                       std::string& failed) {
    (void)failed;
    // Row 4b of EXT_2 stays (Jan 27.11. 17:24): the sun, at night the moon, at the clock's hour on the band's
    // hour axis x(h) = hud_band_sun_x + h * hud_band_sun_step; the chain under it is gone (row 4a).
    const ::godot::Vector2 body(static_cast<float>(sun_x_ + now.hour * sun_step_), static_cast<float>(sun_y_));
    if (now.night) {
        moon_.draw(canvas, frame, body, sun_size_, sky_, 1.0);
    } else {
        sun_.draw(canvas, frame, body, sun_size_, cut_, 1.0);
    }
    keep_glyph(body, sun_size_);
    return true;
}

bool SkyBand::draw_weather(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                           std::string& failed) {
    // The frame always carries a kind of weather: sky.weather.v1's, or the mockup's the bridge writes while the
    // port is silent (bridge_weather). A frame without one is a broken frame, never a picture to leave out.
    if (now.weather_kind == nullptr) {
        failed = "the sky band's frame: weather_kind";
        return false;
    }

    // The glyph's day or night is ase-pl-sky's sun, under the horizon or above it (the frame's night).
    const SkyBandWeatherGlyph* glyph = nullptr;
    for (const SkyBandWeatherGlyph& entry : weather_) {
        if (entry.kind == now.weather_kind) {
            glyph = &entry;
        }
    }
    if (glyph == nullptr) {
        failed = std::string("texts.hud.weather_glyph.") + now.weather_kind;
        return false;
    }

    // The group is lit by a change of the kind or of the wind as written, the first weather the band learns
    // included; it shows only while lit (rows 5a to 5c, Jan 27.11. 18:47) at the needle's lines set in bind.
    // A change never takes the cover back (operator order 2026-11-30: the group blinked on every step of the wind):
    // the light starts where the cover stands now, so a group that stands updates its values in place and holds
    // again, one that rises or fades goes on from its cover, and one that is out rises from nothing.
    const std::string wind_shown = decimal(now.wind);
    if (weather_seen_ != now.weather_kind || wind_seen_ != wind_shown) {
        const double before = weather_opacity(now);
        weather_seen_ = now.weather_kind;
        wind_seen_ = wind_shown;
        weather_lit_ = true;
        weather_lit_at_ = now.elapsed - before * weather_rise_;
    }
    const double cover = now.all ? 1.0 : weather_opacity(now);
    weather_shown_ = cover > 0.0;
    if (!weather_shown_) {
        return true;
    }

    // Line one: the temperature ends at the right edge (text-anchor end), the cloud stands left of it, one half of
    // its own size off the words; without the temperature (under hud.perception.levels[1]) the cloud ends there.
    double temp_wide = 0.0;
    UiTextPlace temp_text;
    const bool temp_seen = now.level >= level_temp_;
    if (temp_seen) {
        // THE LINE IS SET ONLY FOR A NEW TEXT (T.7 point 5): a frame that writes the same temperature fills nothing
        const std::string temp_shown = decimal(now.temperature);
        if (temp_shown != temp_set_) {
            std::vector<HudRun> runs = temp_words_;
            if (!fill_words(runs, {HudPortValue{"t", temp_shown}}, failed) || !temp_.set(runs, failed)) {
                return false;
            }
            temp_set_ = temp_shown;
        }
        temp_text.at = ::godot::Vector2(static_cast<float>(temp_x_), static_cast<float>(temp_y_));
        temp_text.size = temp_size_;
        temp_text.anchor = GODOT_TEXT_ANCHOR_END;
        temp_text.color = temp_.ink();
        temp_text.opacity = cover;
        temp_text.elapsed = now.elapsed;
        temp_text.still = now.still;
        temp_wide = temp_.width(canvas, frame, temp_size_) + weather_size_ * GODOT_HALF;
    }
    weather_x_ = temp_x_ - temp_wide - weather_size_ * GODOT_HALF;
    (now.night ? glyph->night : glyph->day)
        .draw(canvas, frame, ::godot::Vector2(static_cast<float>(weather_x_), static_cast<float>(weather_y_)),
              weather_size_, sky_, cover);
    keep_glyph(::godot::Vector2(static_cast<float>(weather_x_), static_cast<float>(weather_y_)), weather_size_);
    if (temp_seen) {
        temp_.draw(canvas, frame, temp_text);
        keep_word(canvas, frame, temp_, temp_text);
    }

    // Line two: the wind's words end at the same edge on the line below, its glyph left of them the same way.
    if (now.level >= level_wind_) {
        if (wind_shown != wind_set_) {  // set only for a new text, as the temperature (T.7 point 5)
            std::vector<HudRun> runs = wind_words_;
            if (!fill_words(runs, {HudPortValue{"wind", wind_shown}}, failed) || !wind_.set(runs, failed)) {
                return false;
            }
            wind_set_ = wind_shown;
        }
        UiTextPlace text;
        text.at = ::godot::Vector2(static_cast<float>(wind_text_x_), static_cast<float>(wind_text_y_));
        text.size = wind_text_size_;
        text.anchor = GODOT_TEXT_ANCHOR_END;
        text.color = flow_;
        text.opacity = cover;
        text.elapsed = now.elapsed;
        text.still = now.still;
        wind_x_ = wind_text_x_ - wind_.width(canvas, frame, wind_text_size_) - wind_size_;
        wind_glyph_.draw(canvas, frame, ::godot::Vector2(static_cast<float>(wind_x_), static_cast<float>(wind_y_)),
                         wind_size_, flow_, cover);
        keep_glyph(::godot::Vector2(static_cast<float>(wind_x_), static_cast<float>(wind_y_)), wind_size_);
        wind_.draw(canvas, frame, text);
        keep_word(canvas, frame, wind_, text);
    }
    return true;
}

void SkyBand::draw_debug(UiPen& canvas, const ::godot::Transform2D& frame,
                         const SkyBandFrame& now) const {
    const ::godot::Vector2 centre(static_cast<float>(debug_x_), static_cast<float>(debug_y_));
    if (now.debug_on) {
        ::godot::PackedVector2Array corners = hud_hex_points(centre, debug_radius_);
        canvas.draw_colored_polygon(corners, debug_fill_);
        corners.push_back(corners[0]);
        canvas.draw_polyline(corners, debug_edge_, static_cast<float>(line_chip_), true);
    }
    debug_glyph_.draw(canvas, frame, centre, debug_size_, now.debug_on ? debug_ink_ : ink_,
                      now.debug_on ? 1.0 : debug_off_alpha_);
}

bool SkyBand::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                   std::string& failed) {
    canvas.draw_set_transform_matrix(frame);
    drawn_.clear();
    // No clock and no battery: the Android status bar carries the device's own (show_system_bars, EXT_2 1a/1b).
    const bool drawn = draw_day(canvas, frame, now, failed) && draw_weather(canvas, frame, now, failed);
    if (drawn && debug_kept_) {
        draw_debug(canvas, frame, now);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    return drawn;
}

::godot::Rect2 SkyBand::debug_switch() const {
    if (!debug_kept_) {
        return ::godot::Rect2();
    }
    const float half = static_cast<float>(debug_hit_ / 2.0);
    return ::godot::Rect2(static_cast<float>(debug_x_) - half, static_cast<float>(debug_y_) - half,
                          static_cast<float>(debug_hit_), static_cast<float>(debug_hit_));
}

::godot::Rect2 SkyBand::sky_place() const {
    return ::godot::Rect2(static_cast<float>(hit_x_), static_cast<float>(hit_y_), static_cast<float>(hit_w_),
                          static_cast<float>(hit_h_));
}

const char* SkyBand::hit(const ::godot::Vector2& point) const {
    if (debug_switch().has_point(point)) {
        return GODOT_HUD_ACT_DEBUG;
    }
    if (sky_place().has_point(point)) {
        return GODOT_HUD_ACT_SKY;
    }
    return nullptr;
}

}  // namespace ase::adp::godot
