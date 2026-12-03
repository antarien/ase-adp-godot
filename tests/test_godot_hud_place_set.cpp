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
 *              place_settle (F1488, F1720): a place moving a pixel a frame keeps its told line and is counted while
 *              the inner half of the told place, where the reader taps (figure_free_point), lies on it and its size
 *              changed less than a quarter of the smaller size; it is told anew when it leaves that bound or comes to
 *              rest, and the next end line names the frames held as drift=N. A chain line 1 px wide is held as well
 *              while it grows (F1676): its unchanged x still counts as near. A rest is a span of
 *              kPlaceRestS seconds of the HUD clock, never one equal frame (F1689): a place creeping a pixel a
 *              second stays held between its steps and is told once it stood still that long. place_on_surface
 *              (F1720): a world-anchored mark wholly outside the drawn surface gets no line, so a mark the camera
 *              carries off the window is told gone once, writes nothing while it stays off however far it moves, and
 *              is told came once when it enters again; the counter-check without the cut writes a gone, a came and
 *              an end line at every step off the window. The lines are texts of the test, never a value of the
 *              adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B1448
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.00.00006 [seed]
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

constexpr double kTestFrameS = 1.0 / 60.0;  // one frame of the HUD clock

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

TEST_CASE("F1488: a place covering the told inner half is held and counted, told anew past it or at rest") {
    // Entry: the reach is told where it stands, the switch beside it
    const std::string sw = "debug place part=switch x=1 y=2 w=3 h=4";
    const std::string told_reach = "debug place part=figure index=7 x=100 y=540 w=40 h=40";
    std::string told = noted({sw, told_reach}, "");
    std::string seen = told;
    std::vector<double> since;
    uint32_t drift = 0;

    // Repeat: the reach walks a pixel a frame, ten pixels in all, the told inner half x=110 to 130 still on it - held
    for (int step = 1; step <= 10; ++step) {
        std::vector<std::string> lines = {
            sw, "debug place part=figure index=7 x=" + std::to_string(100 + step) + " y=540 w=40 h=40"};
        drift += place_settle(told, seen, since, step * kTestFrameS, lines);
        CHECK(lines[1] == told_reach);
        std::vector<std::string> notes;
        CHECK_FALSE(place_change_notes(told, lines, "", notes, drift));
        CHECK(notes.empty());
        told = noted(lines, "");
    }
    CHECK(drift == 10u);

    // Change: the 11th pixel leaves the told x=110 behind - the reach is told where it stands, with the drift
    std::vector<std::string> lines = {sw, "debug place part=figure index=7 x=111 y=540 w=40 h=40"};
    drift += place_settle(told, seen, since, 11 * kTestFrameS, lines);
    CHECK(lines[1] == "debug place part=figure index=7 x=111 y=540 w=40 h=40");
    std::vector<std::string> notes;
    place_change_notes(told, lines, "", notes, drift);
    REQUIRE(notes.size() == 3u);
    CHECK(notes[0] == "debug place gone part=" + told_reach.substr(std::string("debug place part=").size()));
    CHECK(notes[2] == "debug place end count=2 came=1 gone=1 held=1 drift=10");
    CHECK(drift == 0u);
    told = noted(lines, "");

    // End of the walk: one pixel on, held while it moves and the frame after; once it stood still for kPlaceRestS
    // it is told where it rests
    const double stop_s = 12 * kTestFrameS;
    std::vector<std::string> moving = {sw, "debug place part=figure index=7 x=112 y=540 w=40 h=40"};
    CHECK(place_settle(told, seen, since, stop_s, moving) == 1u);
    CHECK(moving[1] == lines[1]);
    std::vector<std::string> paused = {sw, "debug place part=figure index=7 x=112 y=540 w=40 h=40"};
    CHECK(place_settle(told, seen, since, stop_s + kTestFrameS, paused) == 1u);
    CHECK(paused[1] == lines[1]);
    std::vector<std::string> resting = {sw, "debug place part=figure index=7 x=112 y=540 w=40 h=40"};
    CHECK(place_settle(told, seen, since, stop_s + kPlaceRestS + kTestFrameS, resting) == 0u);
    CHECK(resting[1] == "debug place part=figure index=7 x=112 y=540 w=40 h=40");
}

TEST_CASE("F1689: a place creeping a pixel a second stays held between its steps and is told once it rests") {
    /* RED when: one equal frame counts as a rest, so every pause between two pixel steps of a place creeping with
     * the camera is told as gone, came and end - 342 figure moves told, 462 end lines in the window run of
     * 2026-12-03 09:38. */
    const std::string told_reach = "debug place part=figure index=7 x=0 y=387 w=378 h=378";
    std::string told = noted({told_reach}, "");
    std::string seen = told;
    std::vector<double> since;
    uint32_t drift = 0;
    double now = 0.0;

    // Entry and repeat: a pixel a second, sixty frames on each pixel, five pixels in all - every frame held
    for (int step = 1; step <= 5; ++step) {
        for (int frame = 0; frame < 60; ++frame) {
            now += kTestFrameS;
            std::vector<std::string> lines = {"debug place part=figure index=7 x=" + std::to_string(-step) +
                                              " y=387 w=377 h=377"};
            drift += place_settle(told, seen, since, now, lines);
            CHECK(lines[0] == told_reach);
            std::vector<std::string> notes;
            CHECK_FALSE(place_change_notes(told, lines, "", notes, drift));
            CHECK(notes.empty());
            told = noted(lines, "");
        }
    }
    CHECK(drift == 300u);

    // End: the place stops at x=-5; held until it stood kPlaceRestS, then told once where it rests, with the drift
    const std::string rests = "debug place part=figure index=7 x=-5 y=387 w=377 h=377";
    uint32_t told_lines = 0;
    for (int frame = 0; frame < 150; ++frame) {
        now += kTestFrameS;
        std::vector<std::string> lines = {rests};
        drift += place_settle(told, seen, since, now, lines);
        std::vector<std::string> notes;
        place_change_notes(told, lines, "", notes, drift);
        told_lines += static_cast<uint32_t>(notes.size());
        told = noted(lines, "");
    }
    CHECK(told_lines == 3u);
    CHECK(told == noted({rests}, ""));
}

TEST_CASE("F1676: a chain line 1 px wide growing a few pixels a frame is held, told past the bound and at rest") {
    /* RED when: the unchanged x of a line 1 px wide counts as far (a quarter of 1 is 0), so every frame of the
     * growing rail is told as gone, came and end - 45 came and 43 gone rail lines in gdunit_20261203-052015. */
    const std::string sw = "debug place part=switch x=1 y=2 w=3 h=4";
    const std::string told_rail = "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=310";
    std::string told = noted({sw, told_rail}, "");
    std::string seen = told;
    std::vector<double> since;
    uint32_t drift = 0;

    // Entry and repeat: the line grows 10 px a frame, under a quarter of 310 - held, nothing told
    for (int step = 1; step <= 7; ++step) {
        std::vector<std::string> lines = {
            sw, "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=" + std::to_string(310 + 10 * step)};
        drift += place_settle(told, seen, since, step * kTestFrameS, lines);
        CHECK(lines[1] == told_rail);
        std::vector<std::string> notes;
        CHECK_FALSE(place_change_notes(told, lines, "", notes, drift));
        CHECK(notes.empty());
        told = noted(lines, "");
    }
    CHECK(drift == 7u);

    // Change: 80 px past the told height reaches the quarter (77) - told where it stands, with the drift
    std::vector<std::string> lines = {sw, "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=390"};
    drift += place_settle(told, seen, since, 8 * kTestFrameS, lines);
    CHECK(lines[1] == "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=390");
    std::vector<std::string> notes;
    place_change_notes(told, lines, "", notes, drift);
    REQUIRE(notes.size() == 3u);
    CHECK(notes[2] == "debug place end count=2 came=1 gone=1 held=1 drift=7");
    told = noted(lines, "");

    // End: the line stops growing at 400; held the frame it moves there, told once it rested there kPlaceRestS
    const double stop_s = 9 * kTestFrameS;
    std::vector<std::string> moving = {sw, "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=400"};
    CHECK(place_settle(told, seen, since, stop_s, moving) == 1u);
    CHECK(moving[1] == lines[1]);
    std::vector<std::string> resting = {sw, "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=400"};
    CHECK(place_settle(told, seen, since, stop_s + kPlaceRestS + kTestFrameS, resting) == 0u);
    CHECK(resting[1] == "debug place part=chainline key=rail_1 x=299 y=415 w=1 h=400");

    // Counter-check: the line moved sideways by its own width is told at once, a thin place keeps no slack across it
    std::vector<std::string> aside = {sw, "debug place part=chainline key=rail_1 x=300 y=415 w=1 h=390"};
    told = noted(lines, "");
    CHECK(place_settle(told, seen, since, stop_s + kPlaceRestS + 2.0 * kTestFrameS, aside) == 0u);
    CHECK(aside[1] == "debug place part=chainline key=rail_1 x=300 y=415 w=1 h=390");
}

TEST_CASE("F1488: a new place, a place standing twice and a place without a rect are told as they are") {
    const std::string told = noted({"debug place part=thing key=7 x=1 y=1 w=40 h=40",
                                    "debug place part=thing key=7 x=50 y=1 w=40 h=40"}, "");
    std::string seen = told;
    std::vector<double> since;
    std::vector<std::string> lines = {"debug place part=thing key=7 x=2 y=1 w=40 h=40",
                                      "debug place part=thing key=7 x=51 y=1 w=40 h=40",
                                      "debug place part=toolrack x=5 y=5 w=40 h=37", "debug place part=none"};
    const std::vector<std::string> as_placed = lines;
    CHECK(place_settle(told, seen, since, kTestFrameS, lines) == 0u);
    CHECK(lines == as_placed);
}

TEST_CASE("F1720: a place counts on the surface where it shares area with it, a point where it lies on it") {
    CHECK(place_on_surface(0.0, 0.0, 720.0, 1091.0, 100.0, 50.0, 20.0, 20.0));
    CHECK(place_on_surface(0.0, 0.0, 720.0, 1091.0, -10.0, 50.0, 20.0, 20.0));    // half over the left edge
    CHECK(place_on_surface(0.0, 0.0, 720.0, 1091.0, 710.0, 1080.0, 20.0, 20.0));  // a corner inside
    CHECK_FALSE(place_on_surface(0.0, 0.0, 720.0, 1091.0, -20.0, 50.0, 20.0, 20.0));  // touches the edge, no area
    CHECK_FALSE(place_on_surface(0.0, 0.0, 720.0, 1091.0, -1604.0, 50.0, 20.0, 20.0));
    CHECK_FALSE(place_on_surface(0.0, 0.0, 720.0, 1091.0, 720.0, 50.0, 20.0, 20.0));
    CHECK_FALSE(place_on_surface(0.0, 0.0, 720.0, 1091.0, 100.0, -60.0, 20.0, 20.0));
    CHECK(place_on_surface(0.0, 0.0, 720.0, 1091.0, 720.0, 1091.0, 0.0, 0.0));        // a point on the far corner
    CHECK_FALSE(place_on_surface(0.0, 0.0, 720.0, 1091.0, 721.0, 50.0, 0.0, 0.0));
}

TEST_CASE("F1720: a mark the camera carries off the window is told gone once, quiet while off, came once back") {
    // The view's cut for one water mark of 20 px at x (godot_vivarium_hud_place_figure.cpp, figure_place_lines)
    const auto marks = [](int x, bool cut) {
        std::vector<std::string> lines;
        if (!cut || place_on_surface(0.0, 0.0, 720.0, 1091.0, static_cast<double>(x), 50.0, 20.0, 20.0)) {
            lines.push_back("debug place part=watermark index=0 x=" + std::to_string(x) + " y=50 w=20 h=20");
        }
        return lines;
    };
    // Entry: the mark on the window comes with its end line
    std::vector<std::string> notes;
    std::vector<std::string> now = marks(100, true);
    place_change_notes("", now, "", notes);
    REQUIRE(notes.size() == 2u);
    CHECK(notes[0] == "debug place part=watermark index=0 x=100 y=50 w=20 h=20");
    CHECK(notes[1] == "debug place end count=1 came=1 gone=0 held=0");
    // The camera turns: the mark leaves the window and is told gone once
    std::string told = noted(now, "");
    notes.clear();
    now = marks(-40, true);
    place_change_notes(told, now, "", notes);
    REQUIRE(notes.size() == 2u);
    CHECK(notes[0] == "debug place gone part=watermark index=0 x=100 y=50 w=20 h=20");
    CHECK(notes[1] == "debug place end count=0 came=0 gone=1 held=0");
    // Repetition: while it stays off, however far it moves, nothing is written
    told = noted(now, "");
    for (int x : {-200, -800, -1604}) {
        notes.clear();
        now = marks(x, true);
        place_change_notes(told, now, "", notes);
        CHECK(notes.empty());
        told = noted(now, "");
    }
    // End: the mark enters the window again and is told came once
    notes.clear();
    now = marks(700, true);
    place_change_notes(told, now, "", notes);
    REQUIRE(notes.size() == 2u);
    CHECK(notes[0] == "debug place part=watermark index=0 x=700 y=50 w=20 h=20");
    CHECK(notes[1] == "debug place end count=1 came=1 gone=0 held=0");
    // Counter-check without the cut: every step off the window writes a gone, a came and an end line
    told = noted(marks(-200, false), "");
    notes.clear();
    place_change_notes(told, marks(-800, false), "", notes);
    CHECK(notes.size() == 3u);
}

TEST_CASE("F1720: the bound is taken from the smaller of the told and the present size, so the told middle stays hit") {
    /* RED when: the size bound is taken from the told size alone - a reach that shrank with the distance to the
     * camera by a quarter of its present size is held with the told, larger size; the told middle is covered in
     * every case here, so what this case judges is the size, the reader's tap is judged by the case below. */
    const std::string told_reach = "debug place part=figure index=7 x=100 y=540 w=40 h=40";
    const std::string told = noted({told_reach}, "");
    std::string seen = told;
    std::vector<double> since;
    // Entry: moved and shrunk within the share of both sizes - held
    std::vector<std::string> near = {"debug place part=figure index=7 x=104 y=540 w=36 h=36"};
    CHECK(place_settle(told, seen, since, kTestFrameS, near) == 1u);
    CHECK(near[0] == told_reach);
    // Repetition: the same place the next frame - held again
    std::vector<std::string> again = {"debug place part=figure index=7 x=104 y=540 w=36 h=36"};
    CHECK(place_settle(told, seen, since, 2.0 * kTestFrameS, again) == 1u);
    CHECK(again[0] == told_reach);
    // End: shrunk to 32, by the share of the present size but under that of the told one - told as it stands
    const int64_t shift = 32 / kPlaceSettleShare;
    const std::string shrunk = "debug place part=figure index=7 x=" + std::to_string(100 + shift) + " y=540 w=32 h=32";
    std::vector<std::string> past = {shrunk};
    CHECK(place_settle(told, seen, since, 3.0 * kTestFrameS, past) == 0u);
    CHECK(past[0] == shrunk);
}

TEST_CASE("F1720: a place is held while the tap on its told middle hits it, and told once the tap would miss") {
    /* RED when: the place is held although the tap on its told middle misses it, so the reader taps beside the
     * figure. The middle is the least the rule keeps; the case below pins the inner half a covered centre needs. */
    const std::string told_reach = "debug place part=figure index=7 x=100 y=540 w=40 h=40";
    const std::string told = noted({told_reach}, "");
    std::string seen = told;
    std::vector<double> since;
    // Entry: moved 5 px; the told middle x=120 lies on 105 to 145, and so does the told inner half - held
    std::vector<std::string> near = {"debug place part=figure index=7 x=105 y=545 w=40 h=40"};
    CHECK(place_settle(told, seen, since, kTestFrameS, near) == 1u);
    CHECK(near[0] == told_reach);
    // Repetition: the same place the next frame - held again
    std::vector<std::string> again = {"debug place part=figure index=7 x=105 y=545 w=40 h=40"};
    CHECK(place_settle(told, seen, since, 2.0 * kTestFrameS, again) == 1u);
    CHECK(again[0] == told_reach);
    // End: at x=121 the told middle x=120 lies beside the place - the tap would miss, told as it stands
    const std::string past_line = "debug place part=figure index=7 x=121 y=530 w=40 h=40";
    std::vector<std::string> past = {past_line};
    CHECK(place_settle(told, seen, since, 3.0 * kTestFrameS, past) == 0u);
    CHECK(past[0] == past_line);
    // Counter-check on the size: shrunk by a quarter of the present size, its middle still covered - told as it is
    const std::string shrunk_line = "debug place part=figure index=7 x=100 y=540 w=32 h=32";
    std::vector<std::string> shrunk = {shrunk_line};
    CHECK(place_settle(told, seen, since, 4.0 * kTestFrameS, shrunk) == 0u);
    CHECK(shrunk[0] == shrunk_line);
}

TEST_CASE("F1720: a place is held while every point the reader may tap in the told place lies on it") {
    /* RED when: only the told middle is kept on the place - at a covered centre the reader (figure_free_point)
     * taps a grid point of the inner half of the told box, up to a quarter of the size beside the middle, and a
     * place held past that point is tapped beside the figure. */
    const std::string told_reach = "debug place part=figure index=7 x=100 y=540 w=40 h=40";
    const std::string told = noted({told_reach}, "");
    std::string seen = told;
    std::vector<double> since;
    // Entry: moved 5 px on both axes; the told inner half x=110 to 130, y=550 to 570 lies on it - held
    std::vector<std::string> near = {"debug place part=figure index=7 x=105 y=545 w=40 h=40"};
    CHECK(place_settle(told, seen, since, kTestFrameS, near) == 1u);
    CHECK(near[0] == told_reach);
    // Repetition: the same place the next frame - held again
    std::vector<std::string> again = {"debug place part=figure index=7 x=105 y=545 w=40 h=40"};
    CHECK(place_settle(told, seen, since, 2.0 * kTestFrameS, again) == 1u);
    CHECK(again[0] == told_reach);
    // End, the covered centre: at x=115 the told middle x=120 still lies on the place, the grid point x=110 a
    // covered centre sends the tap to does not - told as it stands
    const std::string past_line = "debug place part=figure index=7 x=115 y=540 w=40 h=40";
    std::vector<std::string> past = {past_line};
    CHECK(place_settle(told, seen, since, 3.0 * kTestFrameS, past) == 0u);
    CHECK(past[0] == past_line);
    // Counter-check on the size: shrunk by a quarter of the present size, the inner half still on it - told as it is
    const std::string shrunk_line = "debug place part=figure index=7 x=100 y=540 w=32 h=32";
    std::vector<std::string> shrunk = {shrunk_line};
    CHECK(place_settle(told, seen, since, 4.0 * kTestFrameS, shrunk) == 0u);
    CHECK(shrunk[0] == shrunk_line);
}

}  // namespace ase::adp::godot
