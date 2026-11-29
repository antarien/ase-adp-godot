/**
 * ASE ADAPTER TESTS - THE SWITCH OF THE FIGURE STANDS CLEAR OF THE BAND
 *
 * @file        test_godot_hud_figure_layout.cpp
 * @design      DSGN_021
 * @brief       Pins that the tap square of cam.mode covers no row of the Phase 06 band: not the sky field, not
 *              the season word, not the debug switch above it
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.1, register B0352. cam.mode (fig.cam) stands right
 *              under the debug button of the band (VivariumFigureSwitch, godot_hud_figure_switch.cpp) and
 *              takes a tap inside the square of half side hud-figure-switch-hit around its centre. The band
 *              of VIVARIUM_PHASE_06_HUD_V2 holds, at the right of the head, the sky field a tap opens the
 *              calendar sheet with (hud-band-hit-x/y/w/h), the season word set right-aligned so it ends at
 *              hud-band-season-x, and the debug switch whose square of full side hud-band-debug-hit
 *              stands around hud-band-debug-x/y. Every measure is read from SHA's theme.css in the tree,
 *              the one source the stage turns into design_tokens.json, so a moved token fails here and
 *              never only in the window. Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-11-21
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

TEST_CASE("EXT_2 rows 9, 9b, 9e: the flag CONFORTO is half as long, anchored at its leader, its numbers apart") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double left = token(theme, "hud-survival-comfort-left", found);
    REQUIRE(found);
    const double right = token(theme, "hud-survival-comfort-right", found);
    REQUIRE(found);
    const double span = token(theme, "hud-survival-comfort-span", found);
    REQUIRE(found);
    const double leader = token(theme, "hud-survival-comfort-leader-x", found);
    REQUIRE(found);
    const double bend = token(theme, "hud-survival-comfort-leader-bend", found);
    REQUIRE(found);
    const double low = token(theme, "hud-survival-rail-comfort-low", found);
    REQUIRE(found);
    const double high = token(theme, "hud-survival-rail-comfort-high", found);
    REQUIRE(found);
    const double tick = token(theme, "hud-survival-comfort-tick-size", found);
    REQUIRE(found);
    const double red = token(theme, "hud-survival-comfort-red", found);
    REQUIRE(found);

    // positive control: a scale of no length would pass the order checks below
    CHECK(right > left);
    // the flag ran from 210 to 343 (133 units); halved from the left it runs from 277 to 343 (Jan 27.11. 18:53)
    CHECK(leader - left == doctest::Approx((343.0 - 210.0) / 2.0).epsilon(0.01));
    // scaled about the leader's start: the bend and the scale's right end keep their order, now at half distance
    CHECK(bend == doctest::Approx(leader - (343.0 - 300.0) / 2.0));
    CHECK(right == doctest::Approx(leader - (343.0 - 286.0) / 2.0));
    CHECK(left < right);
    CHECK(right < bend);
    // the bound numbers 18 and 26 (two digits of the data face, 0.6 of its size each) stand apart on the short scale
    const double place_low = left + low / span * (right - left);
    const double place_high = left + high / span * (right - left);
    CHECK(place_high - place_low >= 2.0 * 0.6 * tick);
    // the heat turns from orange to red over a positive stretch above the band
    CHECK(red > 0.0);
}

TEST_CASE("EXT_2 rows 11, 11c to 11h: the CORPO bars are half as long, their ranges never lie over each other") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double left = token(theme, "hud-survival-rail-track-left", found);
    REQUIRE(found);
    const double right = token(theme, "hud-survival-rail-track-right", found);
    REQUIRE(found);
    const double bar = token(theme, "hud-survival-rail-bar-left", found);
    REQUIRE(found);
    // positive control: a track of no length would pass the halving below
    CHECK(right > left);
    // the bar reaches half as far left as the track did (Jan 27.11. 18:25)
    CHECK(right - bar == doctest::Approx((right - left) / 2.0));
    CHECK(token(theme, "hud-survival-rail-marker-h", found) > 0.0);
    CHECK(found);

    // every quantity's ranges stand in order: bad under bad_low, comfort good_low..good_high, bad over bad_high
    for (const char* quantity : {"temp", "hunger", "thirst", "energy", "fatigue", "health"}) {
        const std::string head = std::string("hud-bridge-survival-") + quantity;
        const double bad_low = token(theme, head + "-bad-low", found);
        REQUIRE_MESSAGE(found, head);
        const double good_low = token(theme, head + "-good-low", found);
        REQUIRE_MESSAGE(found, head);
        const double good_high = token(theme, head + "-good-high", found);
        REQUIRE_MESSAGE(found, head);
        const double bad_high = token(theme, head + "-bad-high", found);
        REQUIRE_MESSAGE(found, head);
        CHECK_MESSAGE(bad_low <= good_low, head);
        CHECK_MESSAGE(good_low <= good_high, head);
        CHECK_MESSAGE(good_high <= bad_high, head);
    }
    // SAÚDE has no comfort zone, only the red range under the rail's health alert (Jan 27.11. 18:34)
    CHECK(token(theme, "hud-bridge-survival-health-good-low", found) ==
          token(theme, "hud-bridge-survival-health-good-high", found));
    CHECK(token(theme, "hud-bridge-survival-health-bad-low", found) ==
          token(theme, "hud-survival-rail-health-alert", found));
}

TEST_CASE("EXT_2 rows 11a, 11b, 11i: CORPO stands as SINAIS on the right edge, its line a pearl chain to the pulse") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double width = 360.0;  // the HUD frame: 720 lg, one unit is two lg
    const double left_x = token(theme, "hud-rail-x", found);
    REQUIRE(found);
    const double left_label_x = token(theme, "hud-rail-label-x", found);
    REQUIRE(found);
    const double left_label_y = token(theme, "hud-rail-label-y", found);
    REQUIRE(found);
    const double right_x = token(theme, "hud-survival-rail-x", found);
    REQUIRE(found);
    const double right_label_x = token(theme, "hud-survival-rail-label-x", found);
    REQUIRE(found);
    const double right_label_y = token(theme, "hud-survival-rail-label-y", found);
    REQUIRE(found);
    // positive control: the left rail stands off its edge
    CHECK(left_x > 0.0);
    // the same distances to the right edge and to the line as SINAIS on the left, at the same height
    CHECK(width - right_x == doctest::Approx(left_x));
    CHECK(width - right_label_x == doctest::Approx(left_label_x));
    CHECK(right_label_y == doctest::Approx(left_label_y));

    // the pearl chain: with every row shown, no piece of line comes within a radius (half a diameter) of a glyph
    const double top = token(theme, "hud-survival-rail-top", found);
    REQUIRE(found);
    const double row_y = token(theme, "hud-survival-rail-row-y", found);
    REQUIRE(found);
    const double step = token(theme, "hud-survival-rail-row-step", found);
    REQUIRE(found);
    const double glyph = token(theme, "hud-survival-rail-glyph-size", found);
    REQUIRE(found);
    const double pulse = token(theme, "hud-survival-rail-pulse-size", found);
    REQUIRE(found);
    const double gap = token(theme, "hud-survival-rail-pearl-gap", found);
    REQUIRE(found);
    CHECK(gap >= 1.0);
    // the first glyph leaves room for a piece of line under the word's start of the line
    CHECK(row_y - glyph - glyph * gap > top);
    // two glyphs one step apart leave a piece of line between their gaps (the plan rule at 10)
    CHECK(step - 2.0 * (glyph + glyph * gap) > 0.0);
    // the pulse closes the chain one step under the last row, its gap clear of the last glyph's gap
    CHECK(step - (glyph + glyph * gap) - (pulse + pulse * gap) > 0.0);
}

TEST_CASE("EXT_2 rows 10, 10c, 10d: the line of SINAIS is a pearl chain, the states follow the signs") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double step = token(theme, "hud-rail-dot-step", found);
    REQUIRE(found);
    const double dot = token(theme, "hud-rail-dot-radius", found);
    REQUIRE(found);
    const double on = token(theme, "hud-rail-dot-on-radius", found);
    REQUIRE(found);
    const double ring = token(theme, "hud-rail-pulse-radius", found);
    REQUIRE(found);
    const double dot_y = token(theme, "hud-rail-dot-y", found);
    REQUIRE(found);
    const double state_y = token(theme, "hud-rail-state-y", found);
    REQUIRE(found);
    const double state_r = token(theme, "hud-rail-state-radius", found);
    REQUIRE(found);
    const double gap = token(theme, "hud-rail-pearl-gap", found);
    REQUIRE(found);
    const double piece = token(theme, "hud-rail-pearl-piece", found);
    REQUIRE(found);
    const double reach = token(theme, "hud-rail-pearl-reach", found);
    REQUIRE(found);
    // positive control: a sign has a radius
    CHECK(dot > 0.0);
    CHECK(gap >= 1.0);  // half a diameter at the least (T03)

    // UiEdgeRail::next: the highest centre under a point above
    const auto next = [&](double above_y, double above_r, double radius) {
        const double clear = above_y + above_r * (1.0 + gap) + piece + radius * (1.0 + gap);
        return clear > above_y + radius * reach ? clear : above_y + radius * reach;
    };
    // the signs keep the rule where they stand, even two opened or alerting signs in a row (row 10: nothing moves)
    const double largest = on > ring ? on : ring;
    CHECK(dot_y + step >= next(dot_y, largest, largest));
    CHECK(dot_y + step >= next(dot_y, dot, dot));
    // the finding of row 10c: three signs reach the first state; the chain moves it below the third sign
    const double third = dot_y + 2.0 * step;
    CHECK(state_y - third < reach * state_r);         // counter-check: its fixed place broke the rule of row 10
    const double moved = next(third, dot, state_r);
    CHECK(moved > state_y);
    CHECK(moved - third >= reach * state_r);          // twice the state's diameter below the sign
    CHECK(moved - state_r * (1.0 + gap) - (third + dot * (1.0 + gap)) >= piece);  // a piece of line between the gaps
    // with two signs the first state keeps its place
    CHECK(next(dot_y + step, dot, state_r) <= state_y);
}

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
    const double value_size = token(theme, "hud-focus-next-value-size", found);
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
    // 12d: smaller than the mockup's 6.8 and 9, the other sizes stay
    CHECK(label < 6.8);
    CHECK(value_size < 9.0);
    CHECK(label / 6.8 == doctest::Approx(value_size / 9.0).epsilon(0.01));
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

TEST_CASE("EXT_2 row 11f: ENERGIA reads \"99 %\" like every other share row, in every language") {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    for (const char* language : {"de", "en", "pt-br"}) {
        const std::string words = ase::fileio::read_text(ase::fileio::path_join(
            adapter, std::string("../../clients/sha-client-web/sha-web-translations/hud/") + language + ".yaml"));
        REQUIRE_MESSAGE(!words.empty(), language);
        // positive control: the share format of the other rows stands in the same file
        CHECK(words.find("survival.body.percent: \"{value} %\"") != std::string::npos);
        CHECK(words.find("survival.body.of_full: \"{value} %\"") != std::string::npos);
        CHECK(words.find("{value} / 100") == std::string::npos);
    }
    const std::string theme = theme_text();
    bool found = false;
    CHECK(token(theme, "hud-survival-rail-text-gap", found) > 0.0);  // the room kept between number and word
    CHECK(found);
}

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
        const double value = token(theme, kept.name, found);
        REQUIRE_MESSAGE(found, kept.name);
        CHECK_MESSAGE(value == doctest::Approx(kept.value), kept.name);
    }
}
