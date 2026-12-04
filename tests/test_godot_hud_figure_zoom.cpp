/**
 * ASE ADAPTER TESTS - THE ZOOM RAIL AND THE CALENDAR ROWS THE BAND GAVE UP, WITHOUT GODOT
 *
 * @file        test_godot_hud_figure_zoom.cpp
 * @design      DSGN_067
 * @brief       Pins where the zoom rail cam.zoom stands and how it is drawn, and that the band carries no chain, no
 *              calendar line and no season word, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 4a, 7, 8a and 17 to 17e
 *              order them
 * @description Host test ase-adp-godot-figzoom-test. The zoom rail cam.zoom (FigureZoom::draw,
 *              godot_hud_figure_zoom.cpp) stands under CORPO with 16 lg between and runs at least 124 units (rows 17,
 *              17a), its line is a pearl chain around the knob (row 17b, figure_zoom_pieces), its metres stand only
 *              while the slider moves (row 17d, figure_zoom_label_share) and a symbol of the field of view names it in
 *              place of a word (row 17e). The band of the sky carries no chain of the periods, no line VEC LUN TUM
 *              HOR and no season word; the day ring and the year ring show them (rows 4a, 7, 8a). Every measure is
 *              read from SHA's theme.css in the tree, the one source the stage turns into design_tokens.json, so a
 *              moved token fails here and never only in the window. The tap the zoom rail takes is tested in
 *              test_godot_hud_figure_switch_hit.cpp, the other display rows of the body in
 *              test_godot_hud_figure_layout.cpp. Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-04
 * @version     00.00.02.00004 [refine]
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

// one source file of the adapter by its path under the adapter's folder
std::string adapter_text(const std::string& relative) {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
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
    const FigureZoomPieces middle = figure_zoom_pieces(470.0, 594.0, 530.0, 5.5, gap, 0.0);
    CHECK(middle.upper.from == doctest::Approx(470.0));
    CHECK(middle.upper.to == doctest::Approx(519.0));
    CHECK(middle.lower.from == doctest::Approx(541.0));
    CHECK(middle.lower.to == doctest::Approx(594.0));
    // held, the knob is larger and the gap with it
    const FigureZoomPieces held = figure_zoom_pieces(470.0, 594.0, 530.0, 7.0, gap, 0.0);
    CHECK(held.upper.to == doctest::Approx(516.0));
    CHECK(held.lower.from == doctest::Approx(544.0));
    // the gap moves with the knob: at the near end no upper piece is drawn, at the far end no lower one
    const FigureZoomPieces near = figure_zoom_pieces(470.0, 594.0, 470.0, 5.5, gap, 0.0);
    CHECK_FALSE(near.upper.to > near.upper.from);
    CHECK(near.lower.from == doctest::Approx(481.0));
    const FigureZoomPieces far = figure_zoom_pieces(470.0, 594.0, 594.0, 5.5, gap, 0.0);
    CHECK_FALSE(far.lower.to > far.lower.from);
    CHECK(far.upper.to == doctest::Approx(583.0));
    // counter-check: without a gap the line would touch the knob's edge
    const FigureZoomPieces touching = figure_zoom_pieces(470.0, 594.0, 530.0, 5.5, 0.0, 0.0);
    CHECK(touching.upper.to == doctest::Approx(524.5));
}

TEST_CASE("EXT_2 row 17b and T03, B1130: the round end of the stroke keeps the gap, not only the axis") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    bool found = false;
    const double gap = token(theme, "hud-figure-zoom-pearl-gap", found);
    REQUIRE(found);
    const double line = token(theme, "hud-figure-zoom-line", found);
    REQUIRE(found);
    const double radius = token(theme, "hud-figure-zoom-knob-radius", found);
    REQUIRE(found);
    REQUIRE(line > 0.0);

    using ase::adp::godot::figure_zoom_pieces;
    using ase::adp::godot::FigureZoomPieces;
    const double cap = line * 0.5;  // draw_capsule's half circle at each end of a piece
    const double knob_y = 530.0;
    const FigureZoomPieces kept = figure_zoom_pieces(470.0, 594.0, knob_y, radius, gap, cap);
    // the ink ends where the axis ends plus the cap: half a diameter (gap radii) before the knob's edge, and after it
    CHECK(kept.upper.to + cap == doctest::Approx(knob_y - radius * (1.0 + gap)));
    CHECK(kept.lower.from - cap == doctest::Approx(knob_y + radius * (1.0 + gap)));
    // counter-check: the pieces of the axis alone (cap 0) let the round end reach into the gap
    const FigureZoomPieces axis = figure_zoom_pieces(470.0, 594.0, knob_y, radius, gap, 0.0);
    CHECK(axis.upper.to + cap > knob_y - radius * (1.0 + gap));
    CHECK(axis.lower.from - cap < knob_y + radius * (1.0 + gap));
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

TEST_CASE("EXT_2 row 17c, List 1.4: the place zoomends names the near and the far sign the rail drew last") {
    const std::string zoom = adapter_text("src/godot_hud_figure_zoom.cpp");
    // the place lines of the figure stand in their own unit since the split of the place (32e6a67)
    const std::string place = adapter_text("src/godot_vivarium_hud_place_figure.cpp");
    REQUIRE_MESSAGE(!zoom.empty(), "src/godot_hud_figure_zoom.cpp");
    REQUIRE_MESSAGE(!place.empty(), "src/godot_vivarium_hud_place_figure.cpp");
    // the box is the near and the far sign together, laid right after the far sign keeps its box
    const std::size_t far_kept = zoom.find("keep(far_, text);");
    const std::size_t ends_set = zoom.find("ends_ = drawn_[drawn_.size() - 2].merge(drawn_.back());");
    REQUIRE(far_kept != std::string::npos);
    REQUIRE(ends_set != std::string::npos);
    CHECK(zoom.find("keep(near_, text);") < far_kept);
    CHECK(far_kept < ends_set);
    // counter-check: the metres, kept after the signs, are no part of the box
    CHECK(zoom.find("keep(metres_, text);") > ends_set);
    // a rail not drawn names no ends, and the place line stands only while ends_place answers
    const std::size_t rest = zoom.find("void FigureZoom::rest()");
    REQUIRE(rest != std::string::npos);
    CHECK(zoom.find("ends_ = ::godot::Rect2();", rest) != std::string::npos);
    CHECK(zoom.find("if (!ends_.has_area()) {") != std::string::npos);
    const std::size_t drawn = place.find("if (figure.camera_drawn) {");
    const std::size_t line = place.find("place_line(\"zoomends\"");
    REQUIRE(drawn != std::string::npos);
    REQUIRE(line != std::string::npos);
    CHECK(drawn < line);
    CHECK(place.find("figure.zoom.ends_place(zoom_ends)") < line);
}
