/**
 * ASE ADAPTER TESTS - THE RULES R1 AND R3 OF THE HUD: THE ALARM OF A PICTOGRAM AND THE REGIONS, WITHOUT GODOT
 *
 * @file        test_godot_hud_rule_bounds.cpp
 * @design      DSGN_067
 * @brief       Pins rule R1 point 3 and rule R3 point 1 of PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A: an alarm
 *              opens no flag but lets the pictogram pulse, and no flag reaches over the world region, beside which
 *              CORPO and the zoom rail stand
 * @description Host test ase-adp-godot-rulebounds-test. The body rail (SurvivalBodyRail,
 *              godot_hud_survival_body_rail.cpp and godot_hud_survival_body_rail_draw.cpp) marks a row that lies in
 *              the alert tone and pulses its glyph with UiRing::pulse before the branch that ends a closed row, so the
 *              pulse stands at rest. The regions of R3 stand in hud.zones of vivarium_start.json; the flag room of
 *              godot_hud_flag_pure.hpp (hud-flag-room-* in SHA's theme.css) is the world region between SINAIS, the
 *              band and the hand, and CORPO (hud-survival-rail-x) and the zoom rail (hud-figure-zoom-x) stand right
 *              of it. Every measure is read from the tree, so a moved token fails here and never only in the window;
 *              the one number of the test is the factor 2 from SHA's mockup units to logical pixels. Pure text and
 *              computation, no Godot type.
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

// the number of the SHA token `name` in `theme`; `found` false when it is missing
double token(const std::string& theme, const std::string& name, bool& found) {
    const std::string key = "--ase-" + name + ":";
    const std::size_t at = theme.find(key);
    found = at != std::string::npos;
    if (!found) {
        return 0.0;
    }
    return std::strtod(theme.c_str() + at + key.size(), nullptr);
}

// the zone `name` of hud.zones in `start` as x, y, w, h in lg; false when it is missing
bool zone(const std::string& start, const char* name, double out[4]) {
    const std::string key = std::string("\"") + name + "\": [";
    const std::size_t at = start.find(key);
    if (at == std::string::npos) {
        return false;
    }
    const char* cursor = start.c_str() + at + key.size();
    for (int i = 0; i < 4; ++i) {
        char* end = nullptr;
        out[i] = std::strtod(cursor, &end);
        if (end == cursor) {
            return false;
        }
        cursor = end + 1;
    }
    return true;
}

}  // namespace

TEST_CASE("EXT_2 rule R1 point 3: an alarm opens no flag, it colours the pictogram and lets it pulse") {
    const std::string set = tree_text("src/godot_hud_survival_body_rail.cpp");
    const std::string draw = tree_text("src/godot_hud_survival_body_rail_draw.cpp");
    REQUIRE_MESSAGE(!set.empty(), "src/godot_hud_survival_body_rail.cpp");
    REQUIRE_MESSAGE(!draw.empty(), "src/godot_hud_survival_body_rail_draw.cpp");
    // the health row alarms under the rail's health alert, and the alarm alone gives it the alert tone
    CHECK(set.find("health.alert = body.health.value * full < health_alert_;") != std::string::npos);
    CHECK(set.find("health.tone = health.alert ? alert_ : life_;") != std::string::npos);
    CHECK(set.find("!ring_.bind(theme, failed)") != std::string::npos);
    // the pulse is drawn before the closed flag returns, so it stands at rest, and it touches no flag state
    const std::size_t pulse = draw.find("ring_.pulse(canvas, centre, glyph_size_, tone, glyph_line_, elapsed, still);");
    const std::size_t rest = draw.find("if (!opened_ || (!row.open && !row.closing)) {");
    REQUIRE(pulse != std::string::npos);
    REQUIRE(rest != std::string::npos);  // positive control: the branch that ends a closed row
    CHECK(pulse < rest);
    CHECK(draw.find("if (row.alert) {") < pulse);
    CHECK(draw.find("opened_ = true") == std::string::npos);  // the alarm never opens the flag
}

TEST_CASE("EXT_2 rule R3: a flag never reaches over the world region, CORPO and the zoom rail stand right of it") {
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string start = tree_text("../../clients/avt-client-android/config/vivarium_start.json");
    REQUIRE_MESSAGE(!start.empty(), "clients/avt-client-android/config/vivarium_start.json");
    double band[4] = {};
    double rail[4] = {};
    double world[4] = {};
    double hand[4] = {};
    REQUIRE(zone(start, "band", band));  // positive control
    REQUIRE(zone(start, "rail", rail));
    REQUIRE(zone(start, "world", world));
    REQUIRE(zone(start, "hand", hand));
    double missing[4] = {};
    CHECK(!zone(start, "no_such_zone", missing));  // counter-check: the reader finds no zone that is not there

    // SHA measures in mockup units, half a logical pixel; the flag's room is the world region of R3
    bool found = false;
    const double left = 2.0 * token(theme, "hud-flag-room-left", found);
    REQUIRE(found);
    const double right = 2.0 * token(theme, "hud-flag-room-right", found);
    REQUIRE(found);
    const double top = 2.0 * token(theme, "hud-flag-room-top", found);
    REQUIRE(found);
    const double bottom = 2.0 * token(theme, "hud-flag-room-bottom", found);
    REQUIRE(found);
    CHECK(left == doctest::Approx(rail[0] + rail[2]));  // beside SINAIS
    CHECK(top == doctest::Approx(band[1] + band[3]));   // below the band
    CHECK(bottom == doctest::Approx(hand[1]));          // above the hand
    CHECK(right > left);
    CHECK(right <= world[0] + world[2]);

    // CORPO and the zoom rail stand in the right column the flags never reach (R3 point 1, the new regions)
    const double corpo_x = 2.0 * token(theme, "hud-survival-rail-x", found);
    REQUIRE(found);
    const double zoom_x = 2.0 * token(theme, "hud-figure-zoom-x", found);
    REQUIRE(found);
    const double width = band[0] + band[2];
    CHECK(corpo_x > right);
    CHECK(corpo_x < width);
    CHECK(zoom_x > right);
    CHECK(zoom_x < width);
}
