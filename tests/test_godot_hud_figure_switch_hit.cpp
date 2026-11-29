/**
 * ASE ADAPTER TESTS - THE TAP SQUARE OF THE FIGURE SWITCH STANDS CLEAR OF THE BAND
 *
 * @file        test_godot_hud_figure_switch_hit.cpp
 * @design      DSGN_021
 * @brief       Pins that the tap square of cam.mode covers no row of the Phase 06 band: not the sky field, not
 *              the season word, not the debug switch above it
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.1, register B0352, host test ase-adp-godot-figswitch-test.
 *              cam.mode (fig.cam) stands right under the debug button of the band (VivariumFigureSwitch,
 *              godot_hud_figure_switch.cpp) and takes a tap inside the square of half side hud-figure-switch-hit
 *              around its centre. The band of VIVARIUM_PHASE_06_HUD_V2 holds, at the right of the head, the sky
 *              field a tap opens the calendar sheet with (hud-band-hit-x/y/w/h) and the debug switch whose square
 *              of full side hud-band-debug-hit stands around hud-band-debug-x/y. Every measure is read from SHA's
 *              theme.css in the tree, the one source the stage turns into design_tokens.json, so a moved token
 *              fails here and never only in the window. The turn arc a finger turns the figure with
 *              (FigureTurn::draw, godot_hud_figure_turn.cpp) stays visible at rest opacity and is drawn full
 *              while the focus a tap on the figure opens is open (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 148).
 *              The zoom rail cam.zoom (FigureZoom::draw, godot_hud_figure_zoom.cpp) stands under CORPO with 16 lg
 *              between and runs at least 124 units (rows 17, 17a), its line is a pearl chain around the knob (row 17b,
 *              figure_zoom_pieces), its metres stand only while the slider moves (row 17d, figure_zoom_label_share)
 *              and a symbol of the field of view names it in place of a word (row 17e).
 *              Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-11-28
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_figure_zoom_pure.hpp>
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

}  // namespace

TEST_CASE("07.1 B0352: the tap square of cam.mode covers no row of the band") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double switch_x = token(theme, "hud-figure-switch-x", found);
    REQUIRE(found);
    const double switch_y = token(theme, "hud-figure-switch-y", found);
    REQUIRE(found);
    const double switch_hit = token(theme, "hud-figure-switch-hit", found);  // half the side of its tap square
    REQUIRE(found);
    const double sky_x = token(theme, "hud-band-hit-x", found);
    REQUIRE(found);
    const double sky_y = token(theme, "hud-band-hit-y", found);
    REQUIRE(found);
    const double sky_w = token(theme, "hud-band-hit-w", found);
    REQUIRE(found);
    const double sky_h = token(theme, "hud-band-hit-h", found);
    REQUIRE(found);
    const double debug_y = token(theme, "hud-band-debug-y", found);
    REQUIRE(found);
    const double debug_hit = token(theme, "hud-band-debug-hit", found);  // the full side of its tap square
    REQUIRE(found);

    const double left = switch_x - switch_hit;
    const double top = switch_y - switch_hit;

    // positive control: the measures are read, a square of no side would pass every check below
    CHECK(switch_hit > 0.0);

    // the season word of the band is gone (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 8a): the year ring shows it
    // the sky field reaches to sky_x + sky_w; the square begins right of it or stands below it
    CHECK((left >= sky_x + sky_w || top >= sky_y + sky_h));
    // the debug switch's square ends half its side under its centre; the square of cam.mode begins under it
    CHECK(top >= debug_y + debug_hit * 0.5);
}

TEST_CASE("EXT_2 row 148: the turn arc stays visible at rest opacity and is drawn full after a tap on the figure") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double rest = token(theme, "hud-figure-turn-rest-alpha", found);
    REQUIRE(found);  // positive control
    const double lit = token(theme, "hud-figure-turn-lit-alpha", found);
    REQUIRE(found);
    const double held = token(theme, "hud-figure-turn-held-alpha", found);
    REQUIRE(found);
    // Jan 27.11. 19:43: at rest the arc stays, at TURN.rest 0.28 of the mockup, never hidden
    CHECK(rest == doctest::Approx(0.28));
    CHECK(rest > 0.0);
    // after a tap on the figure the focus is open (FigureTurn::draw takes it as lit) and the arc is drawn full
    CHECK(lit == doctest::Approx(1.0));
    // a finger drawing along it lies between rest and full, so a tap, a drag and the rest stay apart
    CHECK(held > rest);
    CHECK(held <= lit);
}

TEST_CASE("EXT_2 rows 17 and 17a: cam.zoom stands under CORPO with 16 lg between and runs at least 124 units") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double body_foot = token(theme, "hud-survival-rail-bottom", found);
    REQUIRE(found);
    const double top = token(theme, "hud-figure-zoom-top", found);
    REQUIRE(found);
    const double length = token(theme, "hud-figure-zoom-length", found);
    REQUIRE(found);
    const double plus_dy = token(theme, "hud-figure-zoom-plus-dy", found);
    REQUIRE(found);
    const double sign_size = token(theme, "hud-figure-zoom-sign-size", found);
    REQUIRE(found);
    const double minus_dy = token(theme, "hud-figure-zoom-minus-dy", found);
    REQUIRE(found);
    const double symbol_dy = token(theme, "hud-figure-zoom-symbol-dy", found);
    REQUIRE(found);
    const double symbol_size = token(theme, "hud-figure-zoom-symbol-size", found);
    REQUIRE(found);
    const double frame_h = token(theme, "hud-frame-height", found);
    REQUIRE(found);
    const double rail_x = token(theme, "hud-survival-rail-x", found);
    REQUIRE(found);
    const double zoom_x = token(theme, "hud-figure-zoom-x", found);
    REQUIRE(found);

    // 16 lg are 8 units (row 17b: 30 units = 60 lg); the box of the + sign reaches sign_size above its baseline
    const double clear = 8.0;
    const auto plus_box_top = [&](double rail_top) { return rail_top + plus_dy - sign_size; };
    CHECK(plus_box_top(top) - body_foot >= clear);
    CHECK(plus_box_top(372.5) - body_foot < clear);  // counter-check: the rail of 27.11. (top 372.5) lay on CORPO
    CHECK(length >= 124.0);
    CHECK(length < 146.1);                            // shorter than before (row 17: the rail grows shorter)
    const double foot = top + length;
    CHECK(foot + minus_dy <= foot + symbol_dy - symbol_size);  // the - sign stays clear of the symbol under it
    CHECK(foot + symbol_dy + symbol_size <= frame_h);           // everything stays in the picture
    CHECK(rail_x - zoom_x == doctest::Approx(2.0));             // the line's x stays (Jan 27.11. 18:04)
}

TEST_CASE("EXT_2 rows 4a, 7 and 8a: the band carries no chain, no calendar line, no season word; the rings show them") {
    const std::string theme = theme_text();
    REQUIRE_FALSE(theme.empty());
    // positive control: the band's own measures are still read from the same file
    CHECK(theme.find("--ase-hud-band-") != std::string::npos);
    // row 4a: the chain of the six periods with its daylight piece, row 7: the line VEC LUN TUM HOR, row 8a: the
    // season word; none of their measures stands any more (Jan 27.11. 18:39)
    CHECK(theme.find("--ase-hud-band-chain-") == std::string::npos);
    CHECK(theme.find("--ase-hud-band-phase-") == std::string::npos);
    CHECK(theme.find("--ase-hud-band-date") == std::string::npos);
    CHECK(theme.find("--ase-hud-band-season") == std::string::npos);
    // the places that serve them: the day ring names the periods in full and draws the daylight (DayRing::draw_day),
    // carries TUM, LUN and HOR (DayRing::draw_date), the year ring the season with its colour (YearRing::draw_seasons)
    bool found = false;
    CHECK(token(theme, "hud-day-phase-size", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-day-light-width", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-day-tum-size", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-day-lun-size", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-day-hour-size", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-year-season-width", found) > 0.0);
    CHECK(found);
}

TEST_CASE("EXT_2 row 17: the zoom rail moved down never takes the tap of put away") {
    const std::string theme = theme_text();
    REQUIRE_FALSE(theme.empty());
    bool found = false;
    const double hit_x = token(theme, "hud-figure-zoom-hit-x", found);
    REQUIRE(found);
    const double pad = token(theme, "hud-figure-zoom-hit-pad", found);
    REQUIRE(found);
    const double top = token(theme, "hud-figure-zoom-top", found);
    REQUIRE(found);
    const double length = token(theme, "hud-figure-zoom-length", found);
    REQUIRE(found);
    const double zoom_x = token(theme, "hud-figure-zoom-x", found);
    REQUIRE(found);
    const double held = token(theme, "hud-figure-zoom-knob-held-radius", found);
    REQUIRE(found);
    const double away_x = token(theme, "hud-hand-put-away-hit-x", found);
    REQUIRE(found);
    const double away_y = token(theme, "hud-hand-put-away-hit-y", found);
    REQUIRE(found);
    const double away_w = token(theme, "hud-hand-put-away-hit-w", found);
    REQUIRE(found);
    const double away_h = token(theme, "hud-hand-put-away-hit-h", found);
    REQUIRE(found);
    // FigureZoom::hit takes x >= hit_x on top - pad .. top + length + pad; the two share no point
    const auto overlaps = [&](double rail_left) {
        const bool rows = top - pad <= away_y + away_h && top + length + pad >= away_y;
        return rows && rail_left < away_x + away_w;
    };
    CHECK_FALSE(overlaps(hit_x));
    CHECK(overlaps(330.0));                 // counter-check: the former 330 took 6 units of put away's square
    CHECK(hit_x <= zoom_x - held);          // the held knob stays inside what the finger takes
}

TEST_CASE("EXT_2 row 17b: the zoom rail is a pearl chain whose gap moves with the knob") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    bool found = false;
    const double gap = token(theme, "hud-figure-zoom-pearl-gap", found);
    REQUIRE(found);
    CHECK(gap == doctest::Approx(1.0));  // half a diameter, as at 10 and 11

    using ase::adp::godot::figure_zoom_pieces;
    using ase::adp::godot::FigureZoomPieces;
    // the knob in the middle: the line ends 2 radii above its centre and goes on 2 radii under it
    const FigureZoomPieces middle = figure_zoom_pieces(470.0, 594.0, 530.0, 5.5, gap);
    CHECK(middle.upper.from == doctest::Approx(470.0));
    CHECK(middle.upper.to == doctest::Approx(519.0));
    CHECK(middle.lower.from == doctest::Approx(541.0));
    CHECK(middle.lower.to == doctest::Approx(594.0));
    // held, the knob is larger and the gap with it
    const FigureZoomPieces held = figure_zoom_pieces(470.0, 594.0, 530.0, 7.0, gap);
    CHECK(held.upper.to == doctest::Approx(516.0));
    CHECK(held.lower.from == doctest::Approx(544.0));
    // the gap moves with the knob: at the near end no upper piece is drawn, at the far end no lower one
    const FigureZoomPieces near = figure_zoom_pieces(470.0, 594.0, 470.0, 5.5, gap);
    CHECK_FALSE(near.upper.to > near.upper.from);
    CHECK(near.lower.from == doctest::Approx(481.0));
    const FigureZoomPieces far = figure_zoom_pieces(470.0, 594.0, 594.0, 5.5, gap);
    CHECK_FALSE(far.lower.to > far.lower.from);
    CHECK(far.upper.to == doctest::Approx(583.0));
    // counter-check: without a gap the line would touch the knob's edge
    const FigureZoomPieces touching = figure_zoom_pieces(470.0, 594.0, 530.0, 5.5, 0.0);
    CHECK(touching.upper.to == doctest::Approx(524.5));
}

TEST_CASE("EXT_2 row 17d: the metres stand only while the slider moves and are gone 3 to 4 s after it") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    bool found = false;
    const double hold = token(theme, "hud-figure-zoom-label-hold", found);
    REQUIRE(found);
    const double fade = token(theme, "hud-figure-zoom-label-fade", found);
    REQUIRE(found);
    CHECK(hold >= 3.0);
    CHECK(hold + fade <= 4.0);
    CHECK(fade > 0.0);

    using ase::adp::godot::figure_zoom_label_share;
    CHECK(figure_zoom_label_share(0.0, hold, fade) == doctest::Approx(1.0));          // at the move
    CHECK(figure_zoom_label_share(hold, hold, fade) == doctest::Approx(1.0));         // still standing
    CHECK(figure_zoom_label_share(hold + fade * 0.5, hold, fade) == doctest::Approx(0.5));
    CHECK(figure_zoom_label_share(hold + fade, hold, fade) == doctest::Approx(0.0));  // gone
    CHECK(figure_zoom_label_share(60.0, hold, fade) == doctest::Approx(0.0));
    CHECK(figure_zoom_label_share(-1.0, hold, fade) == doctest::Approx(0.0));         // before any move
}

TEST_CASE("EXT_2 row 17e: a symbol of the field of view names the zoom rail, no word") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string key = "--ase-hud-figure-zoom-symbol: '";
    const std::size_t at = theme.find(key);
    REQUIRE(at != std::string::npos);
    const std::size_t end = theme.find('\'', at + key.size());
    REQUIRE(end != std::string::npos);
    const std::string path = theme.substr(at + key.size(), end - at - key.size());
    REQUIRE(!path.empty());
    CHECK(path[0] == 'M');
    // path data only: commands of a path and numbers, no letter of a word
    for (const char ch : path) {
        const bool command = ch == 'M' || ch == 'L' || ch == 'A' || ch == 'Z';
        const bool number = (ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == ' ';
        CHECK_MESSAGE((command || number), path);
    }
    bool found = false;
    CHECK(token(theme, "hud-figure-zoom-symbol-size", found) > 0.0);
    CHECK(found);
}
