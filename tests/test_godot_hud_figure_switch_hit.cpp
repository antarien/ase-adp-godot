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
 *              The zoom rail moved down (row 17) never takes the tap of put away (FigureZoom::hit). Where the zoom
 *              rail stands and how it is drawn is tested in test_godot_hud_figure_zoom.cpp.
 *              Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-11-28
 * @modified    2026-12-03
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_figure_focus_pure.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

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

TEST_CASE("B1827: a figure walking out beside the frame writes one gone line, not a set change per step") {
    // RED-WHEN: FigureFocus::reach_place tells the reach square wherever it lies (godot_hud_figure_focus.cpp before
    // B1827): the square stood at x 38384 to 3990885 in the VM100 window run 20261203-095330 and wrote 243 of the
    // 515 debug place lines, a gone, a came and an end line per step
    using namespace ase::adp::godot;
    const double frame_w = 720.0;   // hud_frame_width of the mockup
    const double frame_h = 1280.0;  // hud_frame_height of the mockup
    const double side = 440.0;      // the edge of the run's first figure square
    const double y = 304.0;         // its top
    CHECK(figure_reach_meets_frame(100.0, y, side, frame_w, frame_h));
    CHECK(figure_reach_meets_frame(-side, y, side, frame_w, frame_h));         // touches the left edge
    CHECK(figure_reach_meets_frame(frame_w, y, side, frame_w, frame_h));       // touches the right edge
    CHECK_FALSE(figure_reach_meets_frame(65340.0, y, side, frame_w, frame_h)); // the run's square
    CHECK_FALSE(figure_reach_meets_frame(100.0, y, 0.0, frame_w, frame_h));    // no edge, no place

    const auto text_of = [](const std::vector<std::string>& lines) {
        std::string text;
        for (const std::string& line : lines) {
            text += line + "\n";
        }
        return text;
    };
    const auto count = [](const std::vector<std::string>& notes, const std::string& part) {
        uint32_t found = 0u;
        for (const std::string& note : notes) {
            found += note.find(part) != std::string::npos ? 1u : 0u;
        }
        return found;
    };
    std::string told;      // the set as the fixed focus tells it
    std::string told_all;  // the set as the focus before B1827 told it
    std::vector<std::string> notes;
    std::vector<std::string> notes_all;
    uint32_t steps = 0u;
    for (double x = 500.0; x < 70000.0; x += 2000.0) {
        const std::string figure =
            "debug place part=figure index=1 x=" + std::to_string(static_cast<int>(x)) + " y=304 w=440 h=440";
        std::vector<std::string> lines{"debug place part=play x=320 y=1120 w=80 h=80"};
        std::vector<std::string> lines_all = lines;
        lines_all.push_back(figure);
        if (figure_reach_meets_frame(x, y, side, frame_w, frame_h)) {
            lines.push_back(figure);
        }
        (void)place_change_notes(told, lines, "", notes);
        (void)place_change_notes(told_all, lines_all, "", notes_all);
        told = text_of(lines);
        told_all = text_of(lines_all);
        steps += 1u;
    }
    REQUIRE(steps > 2u);
    // entry: the first step tells the set whole, play, figure and the end line
    // change: the step that leaves the frame tells the figure gone once, with its end line
    // repetition: every later step beside the frame tells nothing
    CHECK(notes.size() == 5u);
    CHECK(count(notes, "debug place gone part=figure") == 1u);
    CHECK(count(notes, "debug place end ") == 2u);
    // end: the figure no longer stands in the set the reader rebuilds
    CHECK(told.find("part=figure") == std::string::npos);
    // counter-check: told wherever it lies, every step after the first writes gone, came and end
    CHECK(notes_all.size() == 3u + 3u * (steps - 1u));
}
