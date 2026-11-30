/**
 * ASE ADAPTER TESTS - THE WEATHER GROUP OF THE SKY BAND, WITHOUT GODOT
 *
 * @file        test_godot_hud_sky_band_weather.cpp
 * @design      DSGN_071
 * @brief       Holds where the weather group of the sky band stands and that it is lit, held and faded by its times
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 5 and 5a to 5c (Jan 27.11. 18:47, operator 2026-11-30), host
 *              test ase-adp-godot-skyweather-test. Cloud, temperature and wind of the sky band (SkyBand::draw_weather)
 *              stand left of the calendar's needle, right aligned to it, on the lines and in the sizes of the needle's
 *              readout (SkyBand::bind), and are not shown for good: a change of the weather's kind or of
 *              the shown wind lights the group, it rises, is held and fades out over the times of SHA's theme.css
 *              (SkyBand::weather_opacity). Every measure is read from theme.css in the tree, the one source the stage
 *              turns into design_tokens.json, so a moved token fails here and never only in the window. Pure
 *              computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:5606 - observe the sky
 * @actor       Sky Watch Guide (SKYWATGUI)
 * @created     2026-11-28
 * @modified    2026-11-30
 * @version     00.00.03.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstdlib>
#include <string>

namespace {

// SHA's theme in the tree, from the adapter's folder: the file the stage reads the tokens of
std::string theme_text() {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(
        ase::fileio::path_join(adapter, "../../clients/sha-client-web/sha-web-styles/src/theme.css"));
}

// the number of the custom property "--ase-<name>: <number>;" in the theme; found is false without it
double token(const std::string& theme, const std::string& name, bool& found) {
    const std::string key = "--ase-" + name + ":";
    const std::size_t at = theme.find(key);
    found = at != std::string::npos;
    if (!found) {
        return 0.0;
    }
    return std::strtod(theme.c_str() + at + key.size(), nullptr);
}

// a place or size the weather group keeps: the theme still carries the token and its number is the one it had
void check_kept(const std::string& theme, const char* name, double kept) {
    bool found = false;
    const double value = token(theme, name, found);
    REQUIRE_MESSAGE(found, name);
    CHECK_MESSAGE(value == doctest::Approx(kept), name);
}

}  // namespace

TEST_CASE("EXT_2 rows 5a to 5c: the weather group is lit, held and faded by its times") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double rise = token(theme, "hud-band-weather-rise", found);
    REQUIRE(found);  // positive control
    const double hold = token(theme, "hud-band-weather-hold", found);
    REQUIRE(found);
    const double fade = token(theme, "hud-band-weather-fade", found);
    REQUIRE(found);
    // Jan 27.11. 18:47: on a change of the weather or the wind the group comes in with motion and goes out again,
    // so it rises and fades over a time of its own (SkyBand::weather_opacity) and is shown longer than either
    CHECK(rise > 0.0);
    CHECK(fade > 0.0);
    CHECK(hold > rise);
    CHECK(hold > fade);

}

TEST_CASE("operator 2026-11-30: the weather group stands left of the needle, right aligned, in the time's sizes") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    const std::string band = ase::fileio::read_text(ase::fileio::path_join(adapter, "src/godot_hud_sky_band.cpp"));
    REQUIRE_MESSAGE(!band.empty(), "src/godot_hud_sky_band.cpp");

    // the lines are the readout's of the calendar's needle, read by SkyBand::bind and never set a second time
    for (const char* name : {"hud_arc_needle_x", "hud_arc_readout_x", "hud_arc_date_y", "hud_arc_date_size",
                             "hud_arc_next_y", "hud_arc_next_size", "hud_band_weather_glyph_scale",
                             "hud_band_weather_glyph_lift"}) {
        CHECK_MESSAGE(band.find(std::string("{\"") + name + "\", &") != std::string::npos, name);
    }
    CHECK(band.find("temp_x_ = needle_x - (readout_x - needle_x);") != std::string::npos);
    CHECK(band.find("temp_text.anchor = GODOT_TEXT_ANCHOR_END;") != std::string::npos);
    CHECK(band.find("text.anchor = GODOT_TEXT_ANCHOR_START;") == std::string::npos);
    // no place of the group of its own is left in the theme that could stand apart from the needle
    bool found = false;
    for (const char* gone : {"hud-band-weather-x", "hud-band-weather-y", "hud-band-weather-size", "hud-band-temp-x",
                             "hud-band-temp-y", "hud-band-temp-size", "hud-band-wind-x", "hud-band-wind-y",
                             "hud-band-wind-size", "hud-band-wind-text-x", "hud-band-wind-text-y",
                             "hud-band-wind-text-size"}) {
        token(theme, gone, found);
        CHECK_FALSE_MESSAGE(found, gone);
    }

    // the right edge stands as far left of the needle as the time starts right of it
    const double needle = token(theme, "hud-arc-needle-x", found);
    REQUIRE(found);  // positive control
    const double readout = token(theme, "hud-arc-readout-x", found);
    REQUIRE(found);
    CHECK(readout > needle);
    CHECK(needle - (readout - needle) == doctest::Approx(175.0));

    // the glyphs keep the pairing the group had before (13 to 10, the centre 4 above the baseline)
    struct Kept {
        const char* name;
        double value;
    };
    for (const Kept& kept : {Kept{"hud-band-weather-glyph-scale", 1.3}, Kept{"hud-band-weather-glyph-lift", 0.4}}) {
        check_kept(theme, kept.name, kept.value);
    }
}

TEST_CASE("operator 2026-11-30: a change of the wind never takes the cover of a shown weather group back") {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    const std::string band = ase::fileio::read_text(ase::fileio::path_join(adapter, "src/godot_hud_sky_band.cpp"));
    REQUIRE_MESSAGE(!band.empty(), "src/godot_hud_sky_band.cpp");
    // the light starts where the cover stands: a shown group holds again and updates its values, it never blinks
    CHECK(band.find("const double before = weather_opacity(now);") != std::string::npos);
    CHECK(band.find("weather_lit_at_ = now.elapsed - before * weather_rise_;") != std::string::npos);
    CHECK(band.find("weather_lit_at_ = now.elapsed;") == std::string::npos);
}

TEST_CASE("EXT_2 row 132: the air mark AR TOXICO stands below its own row and keeps its place") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double row_y = token(theme, "hud-survival-air-row-y", found);
    REQUIRE(found);  // positive control
    const double glyph_dy = token(theme, "hud-survival-air-glyph-dy", found);
    REQUIRE(found);
    const double word_dy = token(theme, "hud-survival-air-word-dy", found);
    REQUIRE(found);
    // Jan 27.11. 19:43: the mark's heights are offsets below its row (SurvivalAirMark::bind), no absolute height of
    // its own is left that could stay behind; its row is its own since the weather group stands left of the needle
    token(theme, "hud-survival-air-glyph-y", found);
    CHECK_FALSE(found);
    token(theme, "hud-survival-air-word-y", found);
    CHECK_FALSE(found);
    // the mark stands below the row, the word's baseline below the glyph's centre
    CHECK(glyph_dy > 0.0);
    CHECK(word_dy > glyph_dy);
    // nothing moved: smoke at 148 and AR TOXICO at 151 as before the weather group went left of the needle
    CHECK(row_y + glyph_dy == doctest::Approx(148.0));
    CHECK(row_y + word_dy == doctest::Approx(151.0));
}
