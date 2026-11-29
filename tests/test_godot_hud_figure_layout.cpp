/**
 * ASE ADAPTER TESTS - THE DISPLAY ROWS OF THE BODY AND THE SIGNS IN THE HUD, WITHOUT GODOT
 *
 * @file        test_godot_hud_figure_layout.cpp
 * @design      DSGN_067
 * @brief       Pins the flag CONFORTO, the CORPO bars, SINAIS on the right edge with its pearl line and the format
 *              of ENERGIA as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 9 to 11i order them
 * @description Host test ase-adp-godot-figlayout-test. The warmth scale (SurvivalWarmthScale,
 *              godot_hud_survival_warmth_scale.cpp), the body rail (SurvivalBodyRail, godot_hud_survival_body_rail.cpp)
 *              and the edge rail of the signs (godot_hud_ui_edge_rail.cpp) grow with the figure's skills: the flag is
 *              half as long and anchored at its leader, the bars are half as long and their ranges never lie over
 *              each other, CORPO stands as SINAIS on the right edge, its line a pearl chain, and every share row
 *              reads "99 %"; the rest card (SurvivalRestCard, godot_hud_survival_rest_card.cpp) shows at rest only its
 *              pictogram above the projected head and opens its flag on a tap (row 131). The zoom rail cam.zoom and the
 *              band's calendar rows are tested in test_godot_hud_figure_zoom.cpp. Every measure is read from
 *              SHA's theme.css in the tree, the one source the stage turns
 *              into design_tokens.json, so a moved token fails here and never only in the window. The tap square of
 *              cam.mode is tested in test_godot_hud_figure_switch_hit.cpp, the plant card and the fan in
 *              test_godot_hud_focus_layout.cpp. Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-21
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
    // the bend is no token: the leader bends at 45° into the scale (UiFlag::bend, EXT_2 R2.1)
    token(theme, "hud-survival-comfort-leader-bend", found);
    CHECK(!found);
    // the comfort zone is the figure's band, today the bridge's stand-in until survival.body.v1 carries it (T0449)
    const double low = token(theme, "hud-bridge-survival-temp-good-low", found);
    REQUIRE(found);
    const double high = token(theme, "hud-bridge-survival-temp-good-high", found);
    REQUIRE(found);
    const double tick = token(theme, "hud-survival-comfort-tick-size", found);
    REQUIRE(found);
    const double red = token(theme, "hud-survival-comfort-red", found);
    REQUIRE(found);

    // positive control: a scale of no length would pass the order checks below
    CHECK(right > left);
    // the flag ran from 210 to 343 (133 units); halved from the left it runs from 277 to 343 (Jan 27.11. 18:53)
    CHECK(leader - left == doctest::Approx((343.0 - 210.0) / 2.0).epsilon(0.01));
    // scaled about the leader's start: the scale's right end at half distance
    CHECK(right == doctest::Approx(leader - (343.0 - 286.0) / 2.0));
    CHECK(left < right);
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
    // rows 11d and 11e (AW 5a): Jan's examples are fills, the bar shows MTB_HUNGER and MTB_THIRST as needs from 0
    // to 100, so a fill of 0 to 8 % and 0 to 15 % is a need of 92 and 85 to 100, SEDE overfull at a fill of 95 to
    // 100 % is a need of 0 to 5, and FOME and SEDE keep the same comfort percents
    const double hunger_bad_high = token(theme, "hud-bridge-survival-hunger-bad-high", found);
    REQUIRE(found);
    const double thirst_bad_high = token(theme, "hud-bridge-survival-thirst-bad-high", found);
    REQUIRE(found);
    const double thirst_bad_low = token(theme, "hud-bridge-survival-thirst-bad-low", found);
    REQUIRE(found);
    CHECK(hunger_bad_high == doctest::Approx(100.0 - 8.0));
    CHECK(thirst_bad_high == doctest::Approx(100.0 - 15.0));
    CHECK(thirst_bad_low == doctest::Approx(100.0 - 95.0));
    CHECK(token(theme, "hud-bridge-survival-hunger-bad-low", found) == doctest::Approx(thirst_bad_low));
    // counter-check: the bad need lies above the comfort band, never below it as a fill would
    CHECK(hunger_bad_high > token(theme, "hud-bridge-survival-hunger-good-high", found));
    CHECK(thirst_bad_low < token(theme, "hud-bridge-survival-thirst-good-low", found));
    CHECK(token(theme, "hud-bridge-survival-hunger-good-low", found) ==
          doctest::Approx(token(theme, "hud-bridge-survival-thirst-good-low", found)));
    CHECK(token(theme, "hud-bridge-survival-hunger-good-high", found) ==
          doctest::Approx(token(theme, "hud-bridge-survival-thirst-good-high", found)));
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

TEST_CASE("EXT_2 row 131: at rest only the pictogram stands above the projected head, a tap near it opens the flag") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    const double pin_dy = token(theme, "hud-survival-rest-pin-dy", found);
    REQUIRE(found);  // positive control
    const double hit = token(theme, "hud-survival-rest-hit", found);
    REQUIRE(found);
    const double glyph = token(theme, "hud-survival-rest-pose-size", found);
    REQUIRE(found);
    // Jan 27.11. 19:46: the pictogram stands over the figure (SurvivalRestCard::draw places it at figure_ + pin_dy)
    // and clears the head by the glyph's reach, so it never covers the face
    CHECK(pin_dy < 0.0);
    CHECK(-pin_dy >= glyph);
    // the finger's circle (SurvivalRestCard::hit) covers the whole pictogram, so a tap on any stroke opens the flag
    CHECK(hit >= glyph);
}

TEST_CASE("EXT_2 rows 11g and 11h: CANSAÇO is bad at both ends, SAÚDE shows only its red range at the low end") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    bool found = false;
    // row 11g (Jan 27.11. 18:33): fatigue is a share 0..1 with a bad range at both ends, sleepless and overtired
    const double fatigue_bad_low = token(theme, "hud-bridge-survival-fatigue-bad-low", found);
    REQUIRE(found);  // positive control
    const double fatigue_bad_high = token(theme, "hud-bridge-survival-fatigue-bad-high", found);
    REQUIRE(found);
    const double fatigue_good_low = token(theme, "hud-bridge-survival-fatigue-good-low", found);
    REQUIRE(found);
    const double fatigue_good_high = token(theme, "hud-bridge-survival-fatigue-good-high", found);
    REQUIRE(found);
    CHECK(fatigue_bad_low > 0.0);
    CHECK(fatigue_bad_high < 1.0);
    CHECK(fatigue_good_low < fatigue_good_high);  // a comfort zone of length, unlike SAÚDE below

    // row 11h (Jan 27.11. 18:34): no comfort zone and no bad high end, so SurvivalBodyRail::stroke_range draws a
    // range of no length nowhere; the red range runs from 0 to the rail's health alert, where the pictogram turns
    // to the alert tone (SurvivalBodyRail::set)
    const double full = token(theme, "hud-survival-rail-level-full", found);
    REQUIRE(found);
    const double alert = token(theme, "hud-survival-rail-health-alert", found);
    REQUIRE(found);
    CHECK(token(theme, "hud-bridge-survival-health-good-low", found) == doctest::Approx(full));
    CHECK(token(theme, "hud-bridge-survival-health-good-high", found) == doctest::Approx(full));
    CHECK(token(theme, "hud-bridge-survival-health-bad-high", found) == doctest::Approx(full));
    CHECK(alert > 0.0);
    CHECK(alert < full);  // counter-check: an alert at full would paint the whole bar red
}

TEST_CASE("EXT_2 rule R1 point 3: an alarm opens no flag, it colours the pictogram and lets it pulse") {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    const auto text = [&adapter](const char* relative) {
        return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
    };
    const std::string set = text("src/godot_hud_survival_body_rail.cpp");
    const std::string draw = text("src/godot_hud_survival_body_rail_draw.cpp");
    REQUIRE_MESSAGE(!set.empty(), "src/godot_hud_survival_body_rail.cpp");
    REQUIRE_MESSAGE(!draw.empty(), "src/godot_hud_survival_body_rail_draw.cpp");
    // the health row alarms under the rail's health alert, and the alarm alone gives it the alert tone
    CHECK(set.find("health.alert = body.health.value * full < health_alert_;") != std::string::npos);
    CHECK(set.find("health.tone = health.alert ? alert_ : life_;") != std::string::npos);
    CHECK(set.find("!ring_.bind(theme, failed)") != std::string::npos);
    // the pulse is drawn before the closed flag returns, so it stands at rest, and it touches no flag state
    const std::size_t pulse = draw.find("ring_.pulse(canvas, centre, glyph_size_, tone, glyph_line_, elapsed, still);");
    const std::size_t rest = draw.find("if (!opened_) {");
    REQUIRE(pulse != std::string::npos);
    REQUIRE(rest != std::string::npos);  // positive control: the branch that ends a closed row
    CHECK(pulse < rest);
    CHECK(draw.find("if (row.alert) {") < pulse);
    CHECK(draw.find("opened_ = true", 0) == std::string::npos);  // the alarm never opens the flag
}

// The colours of CONFORTO, the leader by state (row 9e) and the three zones of its scale (rows 9 and 9b), are pinned in
// test_godot_hud_warmth_scale.cpp.

TEST_CASE("EXT_2 row 127: the weather signs stand at what they name in the world, no fixed screen place") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");

    // Jan 27.11. 19:51: SE02 beside the sun, SE30 at the twinkling stars, SE24 at the fog swath; SignMarker::place
    // adds the offset to the place godot_vivarium_hud_signs.cpp projected this frame
    CHECK(theme.find("--ase-hud-sign-se02-at: sun;") != std::string::npos);
    CHECK(theme.find("--ase-hud-sign-se30-at: stars;") != std::string::npos);
    CHECK(theme.find("--ase-hud-sign-se24-at: fog;") != std::string::npos);
    // no sign keeps a fixed screen place (the mockup's se02 at 600,500 lay in the rows of CORPO)
    std::size_t screens = 0;
    for (std::size_t at = theme.find("--ase-hud-sign-"); at != std::string::npos; at = theme.find("--ase-hud-sign-", at + 1)) {
        const std::size_t end = theme.find(';', at);
        const std::string line = theme.substr(at, end == std::string::npos ? std::string::npos : end - at);
        if (line.find("-at:") != std::string::npos && line.find("screen") != std::string::npos) {
            ++screens;
        }
    }
    CHECK(screens == 0);

    // each marker leaves what it names in sight: its offset reaches at least its own radius
    bool found = false;
    const double radius = token(theme, "hud-sign-radius", found);
    REQUIRE(found);  // positive control
    const double sun_dy = token(theme, "hud-sign-se02-y", found);
    REQUIRE(found);
    const double star_dx = token(theme, "hud-sign-se30-x", found);
    REQUIRE(found);
    const double fog_dy = token(theme, "hud-sign-se24-y", found);
    REQUIRE(found);
    CHECK(sun_dy >= radius);         // below the disc, towards the red horizon
    CHECK(star_dx >= radius);        // beside the brightest star
    CHECK(-fog_dy >= radius);        // above the swath, the way the fog rises
}

TEST_CASE("EXT_2 row 15: the resting words fade after 3 s, a cross rests on the orbit half, the fire flag keeps 16 lg") {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    const auto text = [&adapter](const char* relative) {
        return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
    };
    const auto holds = [](const std::string& source, const char* needle) {
        return source.find(needle) != std::string::npos;
    };
    const std::string theme = theme_text();
    bool found = false;
    CHECK(token(theme, "hud-figure-rest-word-hold-ms", found) == doctest::Approx(3000.0));  // Jan: after 3 s
    REQUIRE(found);
    CHECK(token(theme, "hud-figure-rest-word-fade-ms", found) > 0.0);
    CHECK(found);
    CHECK(token(theme, "hud-figure-flag-keep", found) * 2.0 == doctest::Approx(16.0));  // 1 u = 2 lg
    CHECK(found);
    // the cross stands in the right half where the resting stick stands in the left one, and inside that half
    const double stick_x = token(theme, "hud-figure-stick-rest-x", found) - token(theme, "hud-figure-stick-zone-x", found);
    const double zone_x = token(theme, "hud-figure-orbit-zone-x", found);
    const double zone_w = token(theme, "hud-figure-orbit-zone-w", found);
    const double cross_x = token(theme, "hud-figure-orbit-rest-x", found);
    CHECK(found);
    CHECK(cross_x - zone_x == doctest::Approx(stick_x));
    CHECK(token(theme, "hud-figure-orbit-rest-y", found) == doctest::Approx(token(theme, "hud-figure-stick-rest-y", found)));
    const double gap = token(theme, "hud-figure-orbit-cross-gap", found);
    const double reach = token(theme, "hud-figure-orbit-cross-reach", found);
    CHECK(found);
    CHECK(gap < reach);
    CHECK(cross_x - reach >= zone_x);
    CHECK(cross_x + reach <= zone_x + zone_w);
    // the cross's word stands in all three languages of the hud namespace
    for (const char* language : {"pt-br", "en", "de"}) {
        const std::string words =
            text((std::string("../../clients/sha-client-web/sha-web-translations/hud/") + language + ".yaml").c_str());
        CHECK_MESSAGE(holds(words, "figure.orbit_rest: \""), language);
    }
    // the draw: words only while they fade in, cross at rest, ring and knob under the right thumb; the flag moves back
    const std::string controls = text("src/godot_vivarium_figure_controls.cpp");
    CHECK(holds(controls, "if (word_share > 0.0) {"));
    CHECK(holds(controls, "text.opacity = controls.rest_alpha * word_share;"));
    CHECK(holds(controls, "if (controls.orbit_finger != VivariumFigureControls::NO_FINGER) {"));
    CHECK(holds(controls, "append_circle(ring, controls.orbit_origin, controls.stick_radius);"));
    const std::string input = text("src/godot_vivarium_figure_input.cpp");
    CHECK(holds(input, "controls.orbit_origin = point;"));
    // a tap on a pictogram counts before the stick: a press over a HUD block in the left half never takes the stick
    CHECK(holds(input, "hud_live() && !worldly(hud_state_.hud_.hit(point, hud_state_.hud_now_))) {"));
    CHECK(holds(input, "const bool world = worldly(over);"));
    // the card is placed off the stick (the arithmetic of flag_keep_clear is held in test_godot_hud_flag_keep.cpp)
    CHECK(holds(text("src/godot_hud_survival_fire_card.cpp"), "place(fx, fy, run, elbow_y, dir, ey, column);"));
    const std::string measure = text("src/godot_hud_survival_fire_card_measure.cpp");
    CHECK(holds(measure, "keep_clear(run, dir, ey, column);"));
    CHECK(holds(measure, "flag_.clear(keep_, fire_, run, title_dy_ - title_size_, depth(), dir, ey, column);"));
    CHECK(holds(text("src/godot_vivarium_hud.cpp"), ".grow(static_cast<float>(held.flag_keep))"));
}

TEST_CASE("EXT_2 row 130 (item f): the glyph of a body state on SINAIS stands inside the zone rail of 56 lg") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    const std::string start = ase::fileio::read_text(
        ase::fileio::path_join(adapter, "../../clients/avt-client-android/config/vivarium_start.json"));
    REQUIRE_MESSAGE(!start.empty(), "clients/avt-client-android/config/vivarium_start.json");

    bool found = false;
    const double glyph_x = token(theme, "hud-rail-state-glyph-x", found);
    REQUIRE(found);
    const double glyph_size = token(theme, "hud-rail-state-glyph-size", found);
    REQUIRE(found);
    const double rail_x = token(theme, "hud-rail-x", found);
    REQUIRE(found);
    const double pulse = token(theme, "hud-rail-state-pulse-radius", found);
    REQUIRE(found);
    const double room_left = token(theme, "hud-flag-room-left", found);
    REQUIRE(found);

    // the zone rail reaches 56 lg (28 u), the world and its terrain begin where it ends
    CHECK(start.find("\"rail\": [0, 336, 56, 612]") != std::string::npos);
    CHECK(start.find("\"world\": [56, 336, 664, 760]") != std::string::npos);
    CHECK(start.find("\"world_terrain\": [56, 336, 664, 672]") != std::string::npos);
    // SurvivalRailStates::places spans the glyph from glyph_x - size to glyph_x + size: inside the zone, clear of the
    // dot's pulse ring on the rail's column
    CHECK(glyph_x + glyph_size <= 28.0);
    CHECK(glyph_x - glyph_size > rail_x + pulse);
    // no flag of the world reaches over the zone rail
    CHECK(room_left * 2.0 == doctest::Approx(56.0));
}
