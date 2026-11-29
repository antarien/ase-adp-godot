/**
 * ASE ADAPTER TESTS - THE WEATHER GROUP OF THE SKY BAND, WITHOUT GODOT
 *
 * @file        test_godot_hud_sky_band_weather.cpp
 * @design      DSGN_071
 * @brief       Holds that the weather group of the sky band keeps place and size and is lit, held and faded by its times
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 5a to 5c (Jan 27.11. 18:47), host test
 *              ase-adp-godot-skyweather-test. Cloud, temperature and wind of the sky band (SkyBand::draw_weather) stay
 *              exactly at their place, size unchanged, and are not shown for good: a change of the weather's kind or of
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
 * @modified    2026-11-28
 * @version     00.00.01.00001 [init]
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

TEST_CASE("EXT_2 rows 5a to 5c: the weather group keeps place and size and is lit, held and faded by its times") {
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

    // cloud, temperature and wind stay exactly at their place, size unchanged: the values of theme.css before the
    // times were written (sha-web-styles c77ea3f~1)
    struct Kept {
        const char* name;
        double value;
    };
    for (const Kept& kept : {Kept{"hud-band-weather-x", 222.0}, Kept{"hud-band-weather-y", 128.0},
                             Kept{"hud-band-weather-size", 13.0}, Kept{"hud-band-temp-x", 234.0},
                             Kept{"hud-band-temp-y", 132.0}, Kept{"hud-band-temp-size", 10.0},
                             Kept{"hud-band-wind-x", 275.0}, Kept{"hud-band-wind-y", 128.0},
                             Kept{"hud-band-wind-size", 9.0}, Kept{"hud-band-wind-text-x", 283.0},
                             Kept{"hud-band-wind-text-y", 131.5}, Kept{"hud-band-wind-text-size", 6.6}}) {
        check_kept(theme, kept.name, kept.value);
    }
}

TEST_CASE("EXT_2 row 132: the air mark AR TOXICO under the wind moves with the weather row and keeps its place") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double weather_y = token(theme, "hud-band-weather-y", found);
    REQUIRE(found);  // positive control
    const double glyph_dy = token(theme, "hud-survival-air-glyph-dy", found);
    REQUIRE(found);
    const double word_dy = token(theme, "hud-survival-air-word-dy", found);
    REQUIRE(found);
    // Jan 27.11. 19:43: standing in the band the mark moves with the weather row, so its heights are offsets below
    // the row (SurvivalAirMark::bind) and no absolute height of its own is left that could stay behind
    token(theme, "hud-survival-air-glyph-y", found);
    CHECK_FALSE(found);
    token(theme, "hud-survival-air-word-y", found);
    CHECK_FALSE(found);
    // the mark stands below the row, the word's baseline below the glyph's centre
    CHECK(glyph_dy > 0.0);
    CHECK(word_dy > glyph_dy);
    // nothing moved: smoke at 148 and AR TOXICO at 151 as before the offsets were written (sha-web-styles theme.css)
    CHECK(weather_y + glyph_dy == doctest::Approx(148.0));
    CHECK(weather_y + word_dy == doctest::Approx(151.0));
}
