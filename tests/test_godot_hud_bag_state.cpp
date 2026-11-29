/**
 * ASE ADAPTER TESTS - THE SPOIL RING OF THE BAG, WITHOUT GODOT
 *
 * @file        test_godot_hud_bag_state.cpp
 * @design      DSGN_067
 * @brief       Pins how the spoil ring ESTRAGO around the food of the bag is drawn, as
 *              PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 19b orders it
 * @description Host test ase-adp-godot-bagstate-test. The spoil ring (SurvivalSpoilRing::draw,
 *              godot_hud_survival_spoil_ring.cpp) strokes its arc in DOMAIN_ALERT, as thick as the arcs water and
 *              growth of the FocusRing (hud_focus_arc_width), and its word ESTRAGO stands 6 units (12 lg) higher than
 *              the mockup's cy - 22, size kept (row 19b, Jan 27.11. 18:08). Every measure is read from SHA's theme.css
 *              in the tree, the one source the stage turns into design_tokens.json, and the colour and token names
 *              from the drawer's source, so a moved token or a reverted colour fails here and never only in the
 *              window. Pure computation, no Godot type.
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

TEST_CASE("EXT_2 row 19b: the spoil arc is red and as thick as the FocusRing's arcs, ESTRAGO stands 12 lg higher") {
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string ring = tree_text("src/godot_hud_survival_spoil_ring.cpp");
    REQUIRE_MESSAGE(!ring.empty(), "src/godot_hud_survival_spoil_ring.cpp");

    bool found = false;
    const double centre_y = token(theme, "hud-survival-food-centre-y", found);
    REQUIRE(found);
    const double word_y = token(theme, "hud-survival-food-word-y", found);
    REQUIRE(found);
    const double word_size = token(theme, "hud-survival-food-word-size", found);
    REQUIRE(found);
    const double arc_width = token(theme, "hud-focus-arc-width", found);
    REQUIRE(found);

    // the word: the mockup's cy - 22 raised by at least 5 units, Jan's 12 lg = 6 units; size 6 kept
    CHECK(centre_y - word_y == doctest::Approx(28.0));
    CHECK(centre_y - word_y - 22.0 >= 5.0);
    CHECK(word_size == doctest::Approx(6.0));

    // the arc: as thick as the arcs water and growth (2.4), no own stroke token left beside it
    CHECK(arc_width == doctest::Approx(2.4));
    token(theme, "hud-survival-food-line", found);
    CHECK_FALSE(found);
    CHECK(ring.find("\"hud_focus_arc_width\"") != std::string::npos);
    CHECK(ring.find("\"hud_survival_food_line\"") == std::string::npos);

    // the colour: the arc in DOMAIN_ALERT, the word still in DOMAIN_GROUND
    CHECK(ring.find("theme.color(\"DOMAIN_ALERT\", alert_)") != std::string::npos);
    CHECK(ring.find("spoil_ * GODOT_RING_TURN_DEG, alert_, line_, style)") != std::string::npos);
    CHECK(ring.find("word.color = ground_;") != std::string::npos);
}
