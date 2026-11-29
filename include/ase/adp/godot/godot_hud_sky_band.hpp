#pragma once

/**
 * ASE GODOT ADAPTER - HUD SKY BAND
 *
 * @file        godot_hud_sky_band.hpp
 * @brief       The band at the top of the care view: clock, battery, the day's chain, weather, date, season, debug
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, block SkyBand (the mockup's band()).
 *
 *              THE STATUS LINE. texts.hud.band_clock with the device's wall hour and minute, each padded to
 *              hud_band_clock_digits, in class d at (hud_band_clock_x, hud_band_clock_y), size
 *              hud_band_clock_size, opacity hud_band_clock_alpha. The battery a rect of hud_band_battery_w by
 *              hud_band_battery_h with corner hud_band_battery_radius at (hud_band_battery_x,
 *              hud_band_battery_y), stroked in OVERLAY_INK_FRAME at hud_line_frame, and its level a rect of
 *              hud_band_battery_fill_w by hud_band_battery_fill_h hud_band_battery_fill_inset inside it in
 *              OVERLAY_INK_LEVEL.
 *
 *              THE SUN. ICON_SUN in DOMAIN_CUT, at night ICON_MOON in DOMAIN_SKY, at the clock's hour on the
 *              band's hour axis: (hud_band_sun_x + hour * hud_band_sun_step, hud_band_sun_y), size
 *              hud_band_sun_size (EXT_2 row 4b). The phase chain (row 4a), the date line (row 7) and the season
 *              word (row 8a) are gone: the sky arc's day ring, the SURA date and the year ring show them, and
 *              their place stays free.
 *
 *              THE WEATHER. The glyph texts.hud.weather_glyph.<kind>.day or .night in DOMAIN_SKY centred at
 *              (hud_band_weather_x, hud_band_weather_y), size hud_band_weather_size. From perception
 *              levels[1] on texts.hud.band_temp with the temperature to hud_band_decimals in class d at
 *              (hud_band_temp_x, hud_band_temp_y), size hud_band_temp_size; from levels[2] on the glyph
 *              texts.hud.band_wind_glyph in DOMAIN_FLOW at (hud_band_wind_x, hud_band_wind_y), size
 *              hud_band_wind_size, and texts.hud.band_wind with the wind to hud_band_decimals in class d at
 *              (hud_band_wind_text_x, hud_band_wind_text_y), size hud_band_wind_text_size, in DOMAIN_FLOW.
 *
 *              THE DEBUG SWITCH. The glyph texts.hud.band_debug_glyph centred at (hud_band_debug_x,
 *              hud_band_debug_y), size hud_band_debug_size: while the debug layer is on in DEBUG_INK_ON over a
 *              hexagon of hud_band_debug_radius filled DEBUG_BUTTON_ON and stroked DEBUG_LINE at hud_line_chip,
 *              while it is off in OVERLAY_INK at hud_band_debug_off_alpha.
 *
 *              THE TOUCH. hit() names GODOT_HUD_ACT_DEBUG inside the square of hud_band_debug_hit round the
 *              switch and GODOT_HUD_ACT_SKY inside the rect hud_band_hit_*, the calendar sheet's opener.
 *
 *              THE WALL CLOCK. The mockup's status line reads 18:24 and never follows the simulation's hour;
 *              it is the device's clock, so the unit reads it from Godot's Time, never from the clock record.
 *              The battery is drawn as the mockup draws it: the level rect of its tokens.
 *
 *              BRIDGE GAP N0460. The clock's hour comes from the clock record, the night from the sky port's
 *              sun_y. The sun is always drawn in full from that frame: while a port files no record the bridge
 *              writes the mockup's values from hud_bridge_clock_* of SHA and logs the gap once on its edge
 *              (godot_vivarium_hud_bridge.cpp, bridge_clock); the band never asks whether a port delivered.
 *
 *              BRIDGE GAP N0449. The kind of weather, the temperature and the wind come from sky.weather.v1.
 *              The glyph, the temperature and the wind are always drawn in full from weather_kind, temperature
 *              and wind: while the port files no record the bridge writes the mockup's weather from
 *              hud_bridge_weather_* of SHA and logs the gap once on its edge (godot_vivarium_hud_bridge.cpp,
 *              bridge_weather); the band never asks whether a port delivered.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:5606 - observe the sky
 * @actor       Sky Watch Guide (SKYWATGUI)
 * @register    N0460 (flora.day.v1: light hours, season; flora.phase.v1: phase starts), N0449 (sky.weather.v1), carrier N0448
 * @created     2026-11-10
 * @modified    2026-11-28
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_icon_class.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** What the band shows this frame. */
struct SkyBandFrame {
    uint32_t vec = 0;                   // the year of the clock record (VEC)
    uint32_t lun = 0;                    // the month of the clock record (LUN)
    uint32_t tum = 0;                    // the day of the month of the clock record (TUM)
    double hour = 0.0;                   // the clock's hour (HOR)
    int32_t period = 0;                  // the current phase, GODOT_PERIOD_FIRST .. GODOT_PERIOD_LAST

    bool night = false;                  // the sun is under the horizon: the moon stands at the hour (row 4b)

    const char* weather_kind = nullptr;  // the weather key of the port or of the bridge (GODOT_HUD_WEATHER_*), N0449
    double temperature = 0.0;            // the temperature of the port
    double wind = 0.0;                   // the wind of the port

    uint32_t level = 0;                  // the perception level (hud.perception.levels)
    bool debug_on = false;               // the debug layer is shown
    bool all = false;                    // the mode "show everything" (EXT_2 U.0): the weather group stands whole
    double elapsed = 0.0;                // seconds since the band appeared
    bool still = false;                  // every motion held
};

/** The day and night glyph of one kind of weather. */
struct SkyBandWeatherGlyph {
    std::string kind;  // the weather key (GODOT_HUD_WEATHER_*)
    UiIcon day;        // texts.hud.weather_glyph.<kind>.day
    UiIcon night;      // texts.hud.weather_glyph.<kind>.night
};

/** The sky band. */
class SkyBand {
public:
    /** Binds measures, colours, words, glyphs and levels; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Draws the band of `now` under `frame`; false with the reason in `failed`. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
              std::string& failed);

    /** The act at `point` (in the mockup's units): GODOT_HUD_ACT_DEBUG, GODOT_HUD_ACT_SKY or nullptr. */
    const char* hit(const ::godot::Vector2& point) const;

    /** The square of the debug switch (in the mockup's units): hud_band_debug_hit round its centre; an empty rect
     *  in the release build, where the switch is neither drawn nor hit (EXT_2 row 6, Jan 27.11. 18:44). */
    ::godot::Rect2 debug_switch() const;

    /** The rect a tap opens the sky sheet through (in the mockup's units): hud_band_hit_x, _y, _w, _h, the same
     *  hit() asks after the debug switch. */
    ::godot::Rect2 sky_place() const;

    /** Appends the box of everything the band drew last (mockup units, unshifted by the band): clock, battery, sun
     *  or moon, and the weather group while it was lit, parts a world sign never covers. */
    void places(std::vector<::godot::Rect2>& out) const;

private:
    /** Keeps the box of `block` as drawn at `place`: its run from the anchor over the cap height. */
    void keep_word(const UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                   const UiTextPlace& place);

    /** Keeps the square of a glyph of `size` centred on `centre`. */
    void keep_glyph(const ::godot::Vector2& centre, double size);

    /** The clock and the battery. */
    bool draw_status(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                     std::string& failed);

    /** The sun or the moon at the clock's hour (EXT_2 row 4b). */
    bool draw_day(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                  std::string& failed);

    /** The weather glyph, the temperature and the wind from the frame; a frame without a kind fails. */
    bool draw_weather(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now,
                      std::string& failed);

    /** The debug switch. */
    void draw_debug(UiPen& canvas, const ::godot::Transform2D& frame, const SkyBandFrame& now) const;

    /** `value` to hud_band_decimals places. */
    std::string decimal(double value) const;
    /** The cover of the weather group at `now`: rising, whole, fading or 0 after the last change lit it. */
    double weather_opacity(const SkyBandFrame& now) const;

    /** `value` padded to hud_band_clock_digits digits. */
    std::string digits(int64_t value) const;

    double clock_x_ = 0.0;              // hud_band_clock_x
    double clock_y_ = 0.0;              // hud_band_clock_y
    double clock_size_ = 0.0;           // hud_band_clock_size
    double clock_alpha_ = 0.0;          // hud_band_clock_alpha
    double clock_digits_ = 0.0;         // hud_band_clock_digits
    double battery_x_ = 0.0;            // hud_band_battery_x
    double battery_y_ = 0.0;            // hud_band_battery_y
    double battery_w_ = 0.0;            // hud_band_battery_w
    double battery_h_ = 0.0;            // hud_band_battery_h
    double battery_radius_ = 0.0;       // hud_band_battery_radius
    double battery_inset_ = 0.0;        // hud_band_battery_fill_inset
    double battery_fill_w_ = 0.0;       // hud_band_battery_fill_w
    double battery_fill_h_ = 0.0;       // hud_band_battery_fill_h
    double weather_x_ = 0.0;            // hud_band_weather_x
    double weather_y_ = 0.0;            // hud_band_weather_y
    double weather_size_ = 0.0;         // hud_band_weather_size
    double weather_rise_ = 0.0;         // hud_band_weather_rise: the group rises over this many seconds
    double weather_hold_ = 0.0;         // hud_band_weather_hold: then stays whole
    double weather_fade_ = 0.0;         // hud_band_weather_fade: then fades out
    std::string weather_seen_;          // the kind of weather the group last showed
    std::vector<::godot::Rect2> drawn_; // the boxes of everything the band drew last
    std::string wind_seen_;             // the wind it last showed, as written
    bool weather_lit_ = false;          // a change lit the group at least once
    double weather_lit_at_ = 0.0;       // the band's clock when it was lit last
    double temp_x_ = 0.0;               // hud_band_temp_x
    double temp_y_ = 0.0;               // hud_band_temp_y
    double temp_size_ = 0.0;            // hud_band_temp_size
    double wind_x_ = 0.0;               // hud_band_wind_x
    double wind_y_ = 0.0;               // hud_band_wind_y
    double wind_size_ = 0.0;            // hud_band_wind_size
    double wind_text_x_ = 0.0;          // hud_band_wind_text_x
    double wind_text_y_ = 0.0;          // hud_band_wind_text_y
    double wind_text_size_ = 0.0;       // hud_band_wind_text_size
    double hit_x_ = 0.0;                // hud_band_hit_x
    double hit_y_ = 0.0;                // hud_band_hit_y
    double hit_w_ = 0.0;                // hud_band_hit_w
    double hit_h_ = 0.0;                // hud_band_hit_h
    double debug_x_ = 0.0;              // hud_band_debug_x
    double debug_y_ = 0.0;              // hud_band_debug_y
    double debug_radius_ = 0.0;         // hud_band_debug_radius
    double debug_size_ = 0.0;           // hud_band_debug_size
    double debug_off_alpha_ = 0.0;      // hud_band_debug_off_alpha
    double debug_hit_ = 0.0;            // hud_band_debug_hit
    bool debug_kept_ = true;            // the build is no release (no feature GODOT_FEATURE_RELEASE): the switch stands
    double decimals_ = 0.0;             // hud_band_decimals
    double line_frame_ = 0.0;           // hud_line_frame
    double line_chip_ = 0.0;            // hud_line_chip
    uint32_t level_temp_ = 0;           // hud.perception.levels[1]
    uint32_t level_wind_ = 0;           // hud.perception.levels[2]

    ::godot::Color ink_, soft_, frame_ink_, level_ink_, sky_, flow_, debug_ink_, debug_edge_, debug_fill_;

    std::vector<HudRun> clock_words_;          // texts.hud.band_clock
    std::vector<HudRun> temp_words_;           // texts.hud.band_temp
    std::vector<HudRun> wind_words_;           // texts.hud.band_wind
    std::vector<SkyBandWeatherGlyph> weather_; // one per kind of weather

    UiIcon sun_;          // ICON_SUN: the body at the clock's hour while the sun is up (row 4b of EXT_2)
    UiIcon moon_;          // ICON_MOON: the body at the clock's hour while the sun is under the horizon
    double sun_x_ = 0.0;     // hud_band_sun_x: where HORAX 0 stands
    double sun_step_ = 0.0;  // hud_band_sun_step: the distance of one HORAX
    double sun_y_ = 0.0;     // hud_band_sun_y
    double sun_size_ = 0.0;  // hud_band_sun_size
    ::godot::Color cut_;     // DOMAIN_CUT: the sun's ink
    UiIcon wind_glyph_;    // texts.hud.band_wind_glyph
    UiIcon debug_glyph_;   // texts.hud.band_debug_glyph
    UiTextBlock clock_;    // class d
    UiTextBlock temp_;     // class d
    UiTextBlock wind_;     // class d
};

}  // namespace ase::adp::godot
