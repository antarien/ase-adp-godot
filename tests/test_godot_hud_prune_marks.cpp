/**
 * ASE ADAPTER TESTS - THE CUT MARK A TAP TAKES, WITHOUT GODOT
 *
 * @file        test_godot_hud_prune_marks.cpp
 * @design      DSGN_066
 * @brief       Pins that the nearer cut mark wins where the hit circles of two marks overlap, as
 *              PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 135 orders it
 * @description Host test ase-adp-godot-prunemarks-test. PruneMarks::hit asks prune_nearest
 *              (godot_hud_prune_marks_pure.cpp) with the marks it drew last: of every mark whose centre lies within
 *              hud_prune_hit_radius of the tap, the nearest names the internode, no longer the first in drawing order
 *              (row 135, Jan 27.11. 19:43). The hit radius is read from SHA's theme.css in the tree. Pure computation,
 *              no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100365 - prune a branch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_prune_marks_pure.hpp>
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

namespace ase::adp::godot {

TEST_CASE("EXT_2 row 135: where two cut marks overlap, the mark nearer to the finger's centre wins") {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    bool found = false;
    const double radius = token(theme, "hud-prune-hit-radius", found);
    REQUIRE(found);
    REQUIRE(radius > 0.0);

    // two marks closer than twice the hit radius: their circles overlap between them
    const std::vector<PruneMarkSpot> spots{{7u, 100.0, 200.0}, {9u, 100.0 + radius, 200.0}};
    uint32_t internode = 0u;

    // a tap in both circles, nearer to the second mark drawn: the second wins, not the first in drawing order
    REQUIRE(prune_nearest(spots, 100.0 + radius * 0.75, 200.0, radius, internode));
    CHECK(internode == 9u);
    // nearer to the first: the first wins
    REQUIRE(prune_nearest(spots, 100.0 + radius * 0.25, 200.0, radius, internode));
    CHECK(internode == 7u);
    // in the middle, at the same distance from both: the one drawn first keeps the tap
    REQUIRE(prune_nearest(spots, 100.0 + radius * 0.5, 200.0, radius, internode));
    CHECK(internode == 7u);
    // in one circle only
    REQUIRE(prune_nearest(spots, 100.0 - radius * 0.5, 200.0, radius, internode));
    CHECK(internode == 7u);

    // outside every circle: no mark, the internode is left as it was
    internode = 42u;
    CHECK_FALSE(prune_nearest(spots, 100.0, 200.0 + radius * 1.01, radius, internode));
    CHECK(internode == 42u);
    CHECK_FALSE(prune_nearest({}, 100.0, 200.0, radius, internode));

    // on the edge of the circle the mark is hit
    REQUIRE(prune_nearest(spots, 100.0, 200.0 + radius, radius, internode));
    CHECK(internode == 7u);
}

}  // namespace ase::adp::godot
