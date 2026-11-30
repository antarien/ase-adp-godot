/**
 * ASE ADAPTER TESTS - THE PLANT CARD AND THE ACTION FAN OF THE FOCUS, WITHOUT GODOT
 *
 * @file        test_godot_hud_focus_layout.cpp
 * @design      DSGN_066
 * @brief       Pins the plant card's clearance, pearl leader and next sizes and the fan's places beside the focus ring
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 12, 12d, 14 and 13d, host test ase-adp-godot-focuslayout-test.
 *              The card of the focused plant (FocusCluster, godot_hud_focus_cluster.cpp and
 *              godot_hud_focus_cluster_next.cpp) clears CORPO, its leader is a pearl chain with no dot on the knee and
 *              the next sizes are smaller than the mockup's; the action fan (godot_hud_action_fan.cpp) stands 21 lg
 *              further left and the growth number lies on the orbit of the water number of the focus ring. Every
 *              measure is read from SHA's theme.css in the tree, the one source the stage turns into
 *              design_tokens.json, so a moved token fails here and never only in the window. Pure computation, no
 *              Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-28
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

#include <cmath>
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

TEST_CASE("EXT_2 rows 12, 12d: the card clears CORPO, the leader is a pearl chain, no dot on the knee") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double radius = token(theme, "hud-focus-row-dot-radius", found);
    REQUIRE(found);  // positive control
    const double gap = token(theme, "hud-focus-pearl-gap", found);
    REQUIRE(found);
    const double piece = token(theme, "hud-focus-pearl-piece", found);
    REQUIRE(found);
    const double clear = token(theme, "hud-focus-rail-clear", found);
    REQUIRE(found);
    const double share = token(theme, "hud-focus-bar-share", found);
    REQUIRE(found);
    const double tick_to = token(theme, "hud-focus-row-tick-to", found);
    REQUIRE(found);
    const double tick_from = token(theme, "hud-focus-row-tick-from", found);
    REQUIRE(found);
    const double step = token(theme, "hud-focus-row-step", found);
    REQUIRE(found);
    const double label = token(theme, "hud-focus-next-label-size", found);
    REQUIRE(found);
    const double value = token(theme, "hud-focus-next-value-size", found);
    REQUIRE(found);
    const double row_label = token(theme, "hud-focus-row-label-size", found);
    REQUIRE(found);
    const double row_value = token(theme, "hud-focus-row-value-size", found);
    REQUIRE(found);

    // half a diameter before and after every dot, as at row 10
    CHECK(gap * radius == doctest::Approx(radius));
    // the card keeps room from CORPO; the line of a row is at least halved
    CHECK(clear > 0.0);
    CHECK(share <= 0.5);
    CHECK(share > 0.0);
    // the tick ends the cut before the dot's centre and keeps the mockup's length 4
    const double cut = radius * (1.0 + gap);
    CHECK(tick_to == doctest::Approx(-cut));
    CHECK(tick_to - tick_from == doctest::Approx(4.0));
    CHECK(-3.0 > -cut);  // counter-check: the mockup's tick end lay inside the cut
    // one dot at most lies near the knee: the rows are more than two clearances apart, so one lift serves
    CHECK(step > 2.0 * (cut + piece));
    // 12d (29.11.): smaller than the mockup's 6.8 and 9, in the card's own sizes - the label as the row labels,
    // the value as the row values, so no text of the forecast stands larger than the rows of the card
    CHECK(label < 6.8);
    CHECK(value < 9.0);
    CHECK(label == doctest::Approx(row_label));
    CHECK(value == doctest::Approx(row_value));
    CHECK(label < value);  // counter-check: the label stays the smaller of the two, as in the mockup
}

TEST_CASE("EXT_2 rows 14, 13d: the fan 21 lg further left, the growth number on the orbit of the water number") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double fan_radius = token(theme, "hud-fan-radius", found);
    REQUIRE(found);  // positive control
    const double d1 = token(theme, "hud-fan-1-dx", found);
    REQUIRE(found);
    const double d2 = token(theme, "hud-fan-2-dx", found);
    REQUIRE(found);
    const double d3 = token(theme, "hud-fan-3-dx", found);
    REQUIRE(found);
    const double d6 = token(theme, "hud-fan-6-dx", found);
    REQUIRE(found);
    // 21 lg = 10.5 u left of the mockup's -46, -70, -94; the distances between the places stay
    CHECK(d1 == doctest::Approx(-46.0 - 10.5));
    CHECK(d2 == doctest::Approx(d1));
    CHECK(d3 - d1 == doctest::Approx(-24.0));
    CHECK(d6 - d3 == doctest::Approx(-24.0));
    // the water number ends at the ring's left edge plus its gap (13e, it stays): the nearest hexagon's right corner
    // stood exactly there (finding of row 13e) and now clears it by the shift
    const double gap = token(theme, "hud-focus-number-gap", found);
    REQUIRE(found);
    const double radius = token(theme, "hud-focus-radius", found);
    REQUIRE(found);
    CHECK(-46.0 + fan_radius == doctest::Approx(-(radius + gap)));  // counter-check: before, corner on the number
    CHECK(d1 + fan_radius == doctest::Approx(-(radius + gap) - 10.5));

    const double share = token(theme, "hud-focus-number-angle-share", found);
    REQUIRE(found);
    const double rise = token(theme, "hud-focus-number-rise", found);
    REQUIRE(found);
    CHECK(share == doctest::Approx(0.9));
    CHECK(rise > 0.0);
    CHECK(rise < 1.0);
    // on the turn of UiRing (0 at the top, clockwise), 90 % of the right half lies low right: right of and below the
    // centre
    const double degrees = 180.0 * share;
    const double radians = (degrees - 90.0) / 180.0 * 3.14159265358979323846;
    CHECK(std::cos(radians) > 0.0);
    CHECK(std::sin(radians) > 0.0);
}

TEST_CASE("29.11. (Jan): every text of the card keeps 5 lg of ink from every line above and below it") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    // the ink of the faces in shares of the em, measured from the woff2 files the app ships
    // (data/probes/hud_face_ink_probe.py, data/probes/runs/hud_face_ink_1129.txt): rise with an umlaut, fall with g
    const double data_rise = 0.897;     // FiraCodeNerdFont-Regular, class d: values with digits, the source line
    const double data_fall = 0.217;
    const double display_rise = 0.908;  // BarlowCondensed-Medium, class t: labels, words, the forecast
    const double display_fall = 0.109;
    // 5 lg (1 u = 2 lg) plus the half screen pixel a text's baseline snaps by: 0.5 x 1280 / 1080 lg at the 1080 rows of
    // the 9:16 window, 0.296 u (UiTextBlock lays its pen start on a whole screen pixel)
    const double gap = 2.5 + 0.5 * 1280.0 / 1080.0 * 0.5;

    bool found = false;
    const double label = token(theme, "hud-focus-row-label-size", found);
    REQUIRE(found);  // positive control
    const double value = token(theme, "hud-focus-row-value-size", found);
    REQUIRE(found);
    const double strong = token(theme, "hud-focus-row-value-strong-size", found);
    REQUIRE(found);
    const double bar_dy = token(theme, "hud-focus-bar-dy", found);
    REQUIRE(found);
    const double bar_h = token(theme, "hud-focus-bar-h", found);
    REQUIRE(found);
    const double bar_strong_h = token(theme, "hud-focus-bar-strong-h", found);
    REQUIRE(found);
    const double pip_dy = token(theme, "hud-focus-pip-dy", found);
    REQUIRE(found);
    const double pip_h = token(theme, "hud-focus-pip-h", found);
    REQUIRE(found);
    const double debug_dy = token(theme, "hud-focus-debug-dy", found);
    REQUIRE(found);
    const double debug_size = token(theme, "hud-focus-debug-size", found);
    REQUIRE(found);
    const double step = token(theme, "hud-focus-row-step", found);
    REQUIRE(found);

    // a row: label (t), value with digits (d) or as a word (t) on the baseline, bar and pips below, the source under
    // them; every gap from the row's baseline in u
    const double text_foot = std::fmax(std::fmax(label * display_fall, value * data_fall), strong * display_fall);
    const double line_top = std::fmin(bar_dy, pip_dy);
    const double line_foot = std::fmax(bar_dy + std::fmax(bar_h, bar_strong_h), pip_dy + pip_h);
    const double source_top = debug_dy - debug_size * data_rise;
    const double source_foot = debug_dy + debug_size * data_fall;
    CHECK(line_top - text_foot >= gap);
    CHECK(source_top - line_foot >= gap);
    CHECK(step - value * data_rise > source_foot);  // the next row's ink starts below this row's source
    // counter-check: the built stand (pips at 5, source 5 at 10) laid the source's ink onto the pips' foot, and the
    // bar at 4 kept 5 lg only before the snap
    CHECK(10.0 - 5.0 * data_rise - (5.0 + pip_h) < gap);
    CHECK(4.0 - text_foot < gap);

    // the forecast: the label stands over the level line, the value under it; the line is hud-line wide
    const double line = token(theme, "hud-line", found);
    REQUIRE(found);
    const double next_label_dy = token(theme, "hud-focus-next-label-dy", found);
    REQUIRE(found);
    const double next_label = token(theme, "hud-focus-next-label-size", found);
    REQUIRE(found);
    const double next_value_dy = token(theme, "hud-focus-next-value-dy", found);
    REQUIRE(found);
    const double next_value = token(theme, "hud-focus-next-value-size", found);
    REQUIRE(found);
    CHECK(-0.5 * line - (next_label_dy + next_label * display_fall) >= gap);
    CHECK(next_value_dy - next_value * display_rise - 0.5 * line >= gap);

    // the sizes: no word of the card under the house's smallest face 5.2, the species no larger than 9
    const double title = token(theme, "hud-focus-title-size", found);
    REQUIRE(found);
    const double subtitle = token(theme, "hud-focus-subtitle-size", found);
    REQUIRE(found);
    const double smallest = token(theme, "hud-debug-handle-size", found);
    REQUIRE(found);
    CHECK(debug_size >= smallest);
    CHECK(label >= 5.6);  // the reference 3b
    CHECK(subtitle >= 5.6);
    CHECK(title <= 9.0);
    CHECK(title > subtitle);
}
