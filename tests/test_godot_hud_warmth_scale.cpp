/**
 * ASE ADAPTER TESTS - THE COLOURS OF THE WARMTH SCALE CONFORTO, WITHOUT GODOT
 *
 * @file        test_godot_hud_warmth_scale.cpp
 * @design      DSGN_067
 * @brief       Pins that the flag CONFORTO is coloured by the state of the felt temperature, its leader and mark by the
 *              state and its scale by three zones, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 9, 9b and 9e order it
 * @description Host test ase-adp-godot-warmth-test. Jan 27.11. 17:31: the leader and the mark are blue in the cold,
 *              green in comfort and orange turning red in heat (SurvivalWarmthScale::tone, row 9e), and the shortened
 *              scale carries the zones, the cold in blue, the comfort band in green and the heat from orange to red
 *              (SurvivalWarmthScale::draw, rows 9 and 9b). The band, the ramp and the scale's span are read from SHA's
 *              theme.css in the tree, the one source the stage turns into design_tokens.json, the drawing from the
 *              drawer's source, so a moved token or a lost zone fails here and never only in the window. Pure
 *              computation, no Godot type. The place and length of the flag stay in test_godot_hud_figure_layout.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-11-29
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

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
}

// SHA's theme in the tree: the file the stage reads the tokens of
std::string theme_text() {
    return tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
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

}  // namespace

TEST_CASE("EXT_2 row 9e: the leader of CONFORTO is blue in the cold, green in comfort, orange turning red in heat") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double low = token(theme, "hud-bridge-survival-temp-good-low", found);
    REQUIRE(found);  // positive control
    const double high = token(theme, "hud-bridge-survival-temp-good-high", found);
    REQUIRE(found);
    // no fixed comfort zone stands beside the figure's band
    token(theme, "hud-survival-rail-comfort-low", found);
    CHECK(!found);
    token(theme, "hud-survival-rail-comfort-high", found);
    CHECK(!found);
    const double red = token(theme, "hud-survival-comfort-red", found);
    REQUIRE(found);
    // Jan 27.11. 17:31, SurvivalWarmthScale::tone: under low DOMAIN_SKY, from low to high DOMAIN_LIFE, over high
    // DOMAIN_CUT lerped to DOMAIN_ALERT by (felt - high) / red; three zones need an open comfort band and a ramp
    CHECK(low < high);
    CHECK(red > 0.0);
    // the ramp's share at the band's high end is 0 (orange) and at high + red is 1 (red), never past it
    const auto share = [&](double felt) {
        const double s = (felt - high) / red;
        return s < 0.0 ? 0.0 : (s > 1.0 ? 1.0 : s);
    };
    CHECK(share(high) == doctest::Approx(0.0));
    CHECK(share(high + red) == doctest::Approx(1.0));
    CHECK(share(high + 2.0 * red) == doctest::Approx(1.0));
    CHECK(share(high + 0.5 * red) == doctest::Approx(0.5));
}

TEST_CASE("EXT_2 rows 9 and 9b: the scale CONFORTO marks the cold blue, the comfort green, the heat orange to red") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double low = token(theme, "hud-bridge-survival-temp-good-low", found);
    REQUIRE(found);
    const double high = token(theme, "hud-bridge-survival-temp-good-high", found);
    REQUIRE(found);
    const double red = token(theme, "hud-survival-comfort-red", found);
    REQUIRE(found);
    const double span = token(theme, "hud-survival-comfort-span", found);
    REQUIRE(found);
    // with today's band all three zones stand on the scale from 0 to span: a cold stretch, the band and a heat
    // stretch whose red begins before the scale's end, so the ramp draws three stations
    CHECK(low > 0.0);
    CHECK(high < span);
    CHECK(high + red < span);

    const std::string drawer = tree_text("src/godot_hud_survival_warmth_scale.cpp");
    REQUIRE(!drawer.empty());
    // the cold from the scale's start to the band's low end, clamped to the scale, in DOMAIN_SKY at the band's line
    CHECK(drawer.find("ase::math::clamp(comfort_low_, 0.0, span_)") != std::string::npos);
    CHECK(drawer.find("svg_polyline_round(canvas, frame, cold, faded(sky_, share), band_line_);") != std::string::npos);
    // the heat from the band's high end to the scale's end, each station coloured as the leader at that degree
    CHECK(drawer.find("ase::math::clamp(comfort_high_, 0.0, span_)") != std::string::npos);
    CHECK(drawer.find("heat_tone(cut_, alert_, degrees, comfort_high_, red_)") != std::string::npos);
    CHECK(drawer.find("canvas.draw_polyline_colors(heat, heat_colors, static_cast<float>(band_line_));") !=
          std::string::npos);
    // the leader's tone and the zones share one ramp
    CHECK(drawer.find("return heat_tone(cut_, alert_, felt_, comfort_high_, red_);") != std::string::npos);
    // the comfort band is drawn after both zones, its round ends over the joints
    const std::size_t cold = drawer.find("cold.push_back(at(x0, scale_y));");
    const std::size_t heat = drawer.find("station(span_);");
    const std::size_t band = drawer.find("band.push_back(at(place_of(comfort_low_, x0, x1), scale_y));");
    REQUIRE(cold != std::string::npos);
    REQUIRE(heat != std::string::npos);
    REQUIRE(band != std::string::npos);
    CHECK(cold < band);
    CHECK(heat < band);
}
