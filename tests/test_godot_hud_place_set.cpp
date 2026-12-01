/**
 * ASE ADAPTER TESTS - THE PLACE SET AS ITS CHANGES
 *
 * @file        test_godot_hud_place_set.cpp
 * @design      DSGN_067
 * @brief       Pins that a place set is written as the lines that came and went, with an end line naming what held
 * @description place_change_notes, the part of VivariumView::note_hud_places without a Godot type
 *              (PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1448): the whole set stood in the log again at every
 *              change (run 16:19 to 16:22 of 2026-12-01: 140 sets, 10477 lines, 10122 equal to the set before).
 *              At entry every line comes and the end line holds 0, a set that did not change writes nothing, a
 *              moved line goes and comes while the others are held, and a set that ends sends every line as gone.
 *              The lines are texts of the test, never a value of the adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B1448
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The text the view notes: every place line with its row end, then the text after the place lines. */
std::string noted(const std::vector<std::string>& lines, const std::string& after) {
    std::string text;
    for (const std::string& line : lines) {
        text += line;
        text += '\n';
    }
    return text + after;
}

}  // namespace

TEST_CASE("B1448: the first set writes every line and an end line that holds nothing") {
    const std::vector<std::string> lines = {"debug place part=switch x=1 y=2 w=3 h=4",
                                            "debug place part=reach x=5 y=6 w=7 h=8"};
    std::vector<std::string> notes;
    const bool after_changed = place_change_notes("", lines, "debug rate size=11.2 digit=8.0", notes);
    CHECK(after_changed);
    REQUIRE(notes.size() == 3u);
    CHECK(notes[0] == lines[0]);
    CHECK(notes[1] == lines[1]);
    CHECK(notes[2] == "debug place end count=2 came=2 gone=0 held=0");
}

TEST_CASE("B1448: a set that did not change writes nothing, a moved line goes and comes, the others are held") {
    const std::vector<std::string> first = {"debug place part=switch x=1 y=2 w=3 h=4",
                                            "debug place part=reach x=5 y=6 w=7 h=8",
                                            "debug place part=chip index=0 x=9 y=9 w=2 h=2"};
    const std::string after = "debug drawn layer=pen x=0 y=0 w=1 h=1\n";
    const std::string before = noted(first, after);

    // Repetition: the same lines in another order and the same text after them write nothing.
    std::vector<std::string> notes;
    const std::vector<std::string> shuffled = {first[2], first[0], first[1]};
    CHECK_FALSE(place_change_notes(before, shuffled, after, notes));
    CHECK(notes.empty());

    // Change: the reach moved with the walking figure; the switch and the chip are held.
    const std::vector<std::string> moved = {first[0], "debug place part=reach x=6 y=6 w=7 h=8", first[2]};
    CHECK_FALSE(place_change_notes(before, moved, after, notes));
    REQUIRE(notes.size() == 3u);
    CHECK(notes[0] == "debug place gone part=reach x=5 y=6 w=7 h=8");
    CHECK(notes[1] == "debug place part=reach x=6 y=6 w=7 h=8");
    CHECK(notes[2] == "debug place end count=3 came=1 gone=1 held=2");
}

TEST_CASE("B1448: a line that stands twice is held twice, and a set that ends sends every line as gone") {
    const std::vector<std::string> twice = {"debug place part=thing key=7 x=1 y=1 w=1 h=1",
                                            "debug place part=thing key=7 x=1 y=1 w=1 h=1"};
    std::vector<std::string> notes;
    const std::vector<std::string> once = {twice[0]};
    CHECK(place_change_notes(noted(twice, ""), once, "debug brook none", notes));
    REQUIRE(notes.size() == 2u);
    CHECK(notes[0] == "debug place gone part=thing key=7 x=1 y=1 w=1 h=1");
    CHECK(notes[1] == "debug place end count=1 came=0 gone=1 held=1");

    // End: no place stands any more; the end line names the empty set.
    notes.clear();
    CHECK_FALSE(place_change_notes(noted(once, ""), {}, "", notes));
    REQUIRE(notes.size() == 2u);
    CHECK(notes[0] == "debug place gone part=thing key=7 x=1 y=1 w=1 h=1");
    CHECK(notes[1] == "debug place end count=0 came=0 gone=1 held=0");
}

}  // namespace ase::adp::godot
