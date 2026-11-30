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
 *              Anhang A R1: at rest the rail CORPO draws its pictograms alone and CONFORTO stays shut; a tap on a row
 *              opens the one flag, which closes after hud-flag-hold-s untouched (SurvivalBodyRail, VivariumView).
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

TEST_CASE("EXT_2 Anhang A R1: at rest CORPO draws its pictograms alone and CONFORTO stays shut until a tap opens the flag") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    // R1 point 2: the six seconds an untouched flag stays open are SHA's, never a number of the code
    bool found = false;
    const double hold = token(theme, "hud-flag-hold-s", found);
    REQUIRE(found);
    CHECK(hold == doctest::Approx(6.0));

    // R1 point 1: the rail CORPO keeps glyph and tone at rest; bar, word and number follow only an open flag
    const std::string rail = tree_text("src/godot_hud_survival_body_rail.cpp");
    const std::string draw = tree_text("src/godot_hud_survival_body_rail_draw.cpp");
    REQUIRE(!rail.empty());
    REQUIRE(!draw.empty());
    // one tap, one flag (operator 2026-11-30): only the row at the tapped place opens, every other row stays a pictogram
    CHECK(rail.find("const bool open = row->shown && (all || (body.opened && shown_ == body.open_row));") !=
          std::string::npos);
    CHECK(rail.find("opened_ = body.opened || all;") == std::string::npos);
    // a bar under an open flag stands: a new number lights the number, never the bar again (no blink as the weather)
    CHECK(rail.find("row.moved = row.moved || text != row.text;") != std::string::npos);
    CHECK(rail.find("row.changed = row.changed || text != row.text;") == std::string::npos);
    CHECK(rail.find("if (still || !(bar_rise_ > 0.0) || age >= bar_rise_) {") != std::string::npos);
    CHECK(draw.find("number.color = soft_.lerp(ink_, static_cast<float>(change_cover(row, elapsed, still)));") !=
          std::string::npos);
    const std::size_t glyph = draw.find("stroke_glyph(canvas, frame, row.glyph, centre, glyph_size_, tone, glyph_line_, row.joined);");
    const std::size_t rest = draw.find("if (!opened_ || (!row.open && !row.closing)) {");
    const std::size_t bar = draw.find("if (row.changed) {");
    REQUIRE(glyph != std::string::npos);
    REQUIRE(rest != std::string::npos);
    REQUIRE(bar != std::string::npos);
    CHECK(glyph < rest);  // the pictogram is drawn in every state, an alarm colours it (R1 point 3)
    CHECK(rest < bar);    // the bar, the word and the number stand behind the closed flag

    // CONFORTO is a flag of the rail: outside the comfort band it opens only with the rail's flag, or in "all"
    const std::string warmth = tree_text("src/godot_hud_survival_warmth_scale.cpp");
    REQUIRE(!warmth.empty());
    CHECK(warmth.find("shown_ = body.temp.counts && ((outside && body.opened) || all);") != std::string::npos);
    CHECK(warmth.find("shown_ = body.temp.counts && (outside || all);") == std::string::npos);

    // the tap on a row is its own act, the bridge hands the open flag to both paths of the body, the clock closes it
    const std::string hit = tree_text("src/godot_hud_compose_hit.cpp");
    const std::string bridge = tree_text("src/godot_vivarium_hud_bridge_survival.cpp");
    const std::string input = tree_text("src/godot_vivarium_hud_input.cpp");
    REQUIRE(!hit.empty());
    REQUIRE(!bridge.empty());
    REQUIRE(!input.empty());
    CHECK(hit.find("out.act = GODOT_HUD_ACT_BODY_ROW;") != std::string::npos);
    const std::string handed = "body.opened = hud_state_.hud_body_open_;";
    const std::size_t first = bridge.find(handed);
    REQUIRE(first != std::string::npos);
    CHECK(bridge.find(handed, first + handed.size()) != std::string::npos);
    CHECK(bridge.find("theme.measure(\"hud_flag_hold_s\", hud_state_.hud_flag_hold_s_)") != std::string::npos);
    CHECK(bridge.find("hud_state_.hud_clock_ - hud_state_.hud_flag_since_ >= hud_state_.hud_flag_hold_s_") !=
          std::string::npos);
    // R1 point 2: at most one flag is open, a new one closes the old; every flag closes on a tap beside, on a swipe
    // down longer than SHA's swipe from the press, and untouched after the hold - in both views
    const std::string flag = tree_text("src/godot_vivarium_hud_flag.cpp");
    const std::string figure = tree_text("src/godot_vivarium_figure_input.cpp");
    REQUIRE(!flag.empty());
    REQUIRE(!figure.empty());
    CHECK(input.find("hud_flag_press(hit, at, point);") != std::string::npos);
    CHECK(input.find("hud_flag_release(point);") != std::string::npos);
    CHECK(flag.find("hud_state_.hud_rest_open_ = now_rest;") != std::string::npos);
    CHECK(flag.find("hud_state_.hud_body_open_ = now_body;") != std::string::npos);
    CHECK(flag.find("hud_state_.hud_air_open_ = now_air;") != std::string::npos);
    CHECK(flag.find("hud_state_.hud_water_open_ = now_water;") != std::string::npos);
    CHECK(flag.find("hud_state_.hud_fire_open_ = now_fire;") != std::string::npos);
    CHECK(flag.find("hud_flags_close(\"by a tap beside\");") != std::string::npos);
    CHECK(flag.find("point.y - hud_state_.hud_press_point_.y > hud_state_.hud_flag_swipe_") != std::string::npos);
    CHECK(flag.find("hud_flags_close(\"by a swipe down\");") != std::string::npos);
    CHECK(figure.find("hud_flag_toggle(on_rest, on_body, on_air, on_water, false, on_body ? over.index : UINT32_MAX);") !=
          std::string::npos);
    CHECK(figure.find("hud_flag_toggle(false, false, false, false, true, UINT32_MAX);") != std::string::npos);
    // the hit names the tapped row, the toggle keeps it, the bridge hands it on, CONFORTO follows the heat row alone
    CHECK(hit.find("out.index = body_row;") != std::string::npos);
    CHECK(flag.find("hud_flag_toggle(on_rest, on_body, on_air, on_water, on_fire, on_body ? hit.index : UINT32_MAX);") !=
          std::string::npos);
    CHECK(flag.find("hud_state_.hud_body_open_ && hud_state_.hud_body_row_ == body_row") != std::string::npos);
    CHECK(bridge.find("body.open_row = hud_state_.hud_body_row_;") != std::string::npos);
    const std::string survival_view = tree_text("src/godot_hud_survival_view.cpp");
    REQUIRE(!survival_view.empty());
    CHECK(survival_view.find("heat.opened = body_.heat_open();") != std::string::npos);
    CHECK(figure.find("hud_flags_close(\"by a tap beside in the figure view\");") != std::string::npos);
    // the swipe is SHA's own swipe down, the hold closes all five flags
    const double swipe = token(theme, "hud-gesture-put-away-swipe", found);
    REQUIRE(found);
    CHECK(swipe > 0.0);
    CHECK(bridge.find("theme.measure(\"hud_gesture_put_away_swipe\", hud_state_.hud_flag_swipe_)") != std::string::npos);
    CHECK(bridge.find("hud_state_.hud_air_open_ = false;") != std::string::npos);
    CHECK(bridge.find("hud_state_.hud_water_open_ = false;") != std::string::npos);

    // R1 point 1: AR TÓXICO and ÁGUA TURVA stand only in the flag a tap on the air glyph or a water drop opens
    const std::string air = tree_text("src/godot_hud_survival_air_mark.cpp");
    const std::string water = tree_text("src/godot_hud_survival_water_mark.cpp");
    const std::string camp = tree_text("src/godot_vivarium_hud_bridge_camp.cpp");
    REQUIRE(!air.empty());
    REQUIRE(!water.empty());
    REQUIRE(!camp.empty());
    CHECK(hit.find("out.act = GODOT_HUD_ACT_AIR_MARK;") != std::string::npos);
    CHECK(hit.find("out.act = GODOT_HUD_ACT_WATER_MARK;") != std::string::npos);
    CHECK(air.find("if (!toxic_ || !opened_) {") != std::string::npos);
    CHECK(water.find("if (!opened_) {") != std::string::npos);
    CHECK(camp.find("air.opened = hud_state_.hud_air_open_;") != std::string::npos);
    CHECK(camp.find("water.opened = hud_state_.hud_water_open_;") != std::string::npos);
    const std::string survival = tree_text("src/godot_hud_survival_view.cpp");
    REQUIRE(!survival.empty());
    CHECK(survival.find("air.opened = air.opened || now.all;") != std::string::npos);
    CHECK(survival.find("water.opened = water.opened || now.all;") != std::string::npos);

    // R1 point 1, "Ringe ohne Text": the spoil ring stands at rest, its word ESTRAGO only with the bag's flag
    const std::string spoil = tree_text("src/godot_hud_survival_spoil_ring.cpp");
    const std::string view = tree_text("src/godot_hud_survival_view.cpp");
    const std::string compose = tree_text("src/godot_hud_compose_draw.cpp");
    REQUIRE(!spoil.empty());
    REQUIRE(!view.empty());
    REQUIRE(!compose.empty());
    const std::size_t arc = spoil.find("ring_.arc(canvas, at(centre_x_, centre_y_), radius_, 0.0, spoil_ * GODOT_RING_TURN_DEG");
    const std::size_t shut = spoil.find("if (!opened_) {");
    const std::size_t word = spoil.find("word_.draw(canvas, frame, word);");
    REQUIRE(arc != std::string::npos);
    REQUIRE(shut != std::string::npos);
    REQUIRE(word != std::string::npos);
    CHECK(arc < shut);
    CHECK(shut < word);
    CHECK(view.find("!food_.set(*now.food, now.bag_open || now.all, failed)") != std::string::npos);
    CHECK(compose.find("view.bag_open = window_.pack_open();") != std::string::npos);
}
