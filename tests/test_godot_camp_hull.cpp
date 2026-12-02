/**
 * ASE TEST
 *
 * @file        test_godot_camp_hull.cpp
 * @brief       The hull corners of one camp frame never pass the room of the port queue
 * @description VivariumView::follow_camp filed 33 hull corners per frame against a queue of HostRequestsMax 32, so
 *              every frame ended in a sure refusal (register B1467). The cases fail as soon as a frame holds more
 *              corners than the room, a frame skips or repeats a corner, the last frame is not named last, a frame
 *              passes the last corner, or a camp whose corners were all taken files one more. camp_hull_due fails as
 *              soon as a frame without a host tick since the last filing may file again, or the first frame may not.
 *              camp_hull_make_fits fails as soon as a make that would cross the end of a frame goes into it, the
 *              first make of a frame or the rest of a make begun earlier is held back (register F1446).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:5436 - kindle fire
 * @actor       Funken (FNKN)
 * @register    B1467
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.00.00003 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * doctest CHECK/REQUIRE only - never assert() (Release/NDEBUG no-op).
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_camp_hull.hpp>

#include <cstdint>

using namespace ase::adp::godot;

namespace {

constexpr uint64_t CAMP_QUEUE_ROOM = 32u;    // HostRequestsMax: requests a port queues until the plugin takes them
constexpr uint64_t CAMP_RUN_CORNERS = 33u;   // corners one frame filed in the run of 19:43 (count=1 of 33)
constexpr uint64_t CAMP_MAKE_CORNERS = 32u;  // corners of one make in the run of 19:43
constexpr uint64_t CAMP_MAKES = 5u;          // makes of the camp, five frames of one make each
constexpr uint64_t CAMP_MAKE_FIRST = 24u;    // corners of the first make of the run of 21:38 (2709874315)
constexpr uint64_t CAMP_MAKE_SECOND = 26u;   // corners of its second make, cut 8 and 18 in that run (2693096696)
constexpr uint64_t CAMP_MAKE_THIRD = 25u;    // corners of its third make, cut 14 and 11 in that run (2743429553)
constexpr uint64_t CAMP_MAKE_LARGE = 40u;    // a make larger than the room of the queue
constexpr uint32_t CAMP_BODIES = 18u;        // camp bodies of the window run of 2026-12-02 11:55 (camp body N framed)
constexpr uint32_t CAMP_BODIES_LEVELLED = 8u;  // bodies still waiting after a part of the disc was levelled
constexpr uint64_t CAMP_WAIT_FRAMES = 5u;    // frames the camp waits for its levelled disc in the test

}  // namespace

TEST_CASE("B1467: a frame files at most the room of the queue, the next frame goes on from the first corner left") {
    // Entry: 33 corners, the first frame holds 32 of them and is not the last.
    const CampHullFrame first = camp_hull_frame(0u, CAMP_RUN_CORNERS, CAMP_QUEUE_ROOM);
    CHECK(first.begin == 0u);
    CHECK(first.end == CAMP_QUEUE_ROOM);
    CHECK_FALSE(first.last);

    // Repeat: the next frame begins at the first corner the port did not take and is the last.
    const CampHullFrame second = camp_hull_frame(first.end, CAMP_RUN_CORNERS, CAMP_QUEUE_ROOM);
    CHECK(second.begin == CAMP_QUEUE_ROOM);
    CHECK(second.end == CAMP_RUN_CORNERS);
    CHECK(second.last);

    // End: every corner taken, the window is empty and last; no corner goes out twice.
    const CampHullFrame done = camp_hull_frame(CAMP_RUN_CORNERS, CAMP_RUN_CORNERS, CAMP_QUEUE_ROOM);
    CHECK(done.begin == done.end);
    CHECK(done.last);
}

TEST_CASE("B1467: five makes of 32 corners go out in five frames, each corner once, none past the queue") {
    const uint64_t total = CAMP_MAKES * CAMP_MAKE_CORNERS;
    uint64_t taken = 0u;
    uint64_t frames = 0u;
    bool last = false;
    while (!last) {
        const CampHullFrame frame = camp_hull_frame(taken, total, CAMP_QUEUE_ROOM);
        CHECK(frame.begin == taken);
        CHECK(frame.end - frame.begin <= CAMP_QUEUE_ROOM);
        taken = frame.end;
        last = frame.last;
        frames += 1u;
    }
    CHECK(taken == total);
    CHECK(frames == CAMP_MAKES);
}

TEST_CASE("B1467: a frame files only after a host tick drained the queue its previous frame filled") {
    // Entry: nothing taken yet, the first frame files whatever the tick count says.
    CHECK(camp_hull_due(0u, 0u, 0u));

    // Repeat: frames without a host tick since the last filing file nothing, however many of them follow.
    const uint64_t filed_tick = 7u;
    for (uint32_t frame = 0u; frame < 3u; ++frame) {
        CHECK_FALSE(camp_hull_due(CAMP_QUEUE_ROOM, filed_tick, filed_tick));
    }

    // End: the host ticked once, the queue was drained, the next window goes out.
    CHECK(camp_hull_due(CAMP_QUEUE_ROOM, filed_tick, filed_tick + 1u));
}

TEST_CASE("F1446: a make goes into a frame only whole, so no make is cut between two frames") {
    const uint64_t total = CAMP_MAKE_FIRST + CAMP_MAKE_SECOND + CAMP_MAKE_THIRD;

    // Entry: the first make fits the first frame; the second would cross its end and waits.
    const CampHullFrame first = camp_hull_frame(0u, total, CAMP_QUEUE_ROOM);
    CHECK(camp_hull_make_fits(first, 0u, CAMP_MAKE_FIRST));
    CHECK_FALSE(camp_hull_make_fits(first, CAMP_MAKE_FIRST, CAMP_MAKE_SECOND));

    // Repeat: the next frame begins at the second make, which now goes in whole; the third waits again.
    const CampHullFrame second = camp_hull_frame(CAMP_MAKE_FIRST, total, CAMP_QUEUE_ROOM);
    CHECK(camp_hull_make_fits(second, CAMP_MAKE_FIRST, CAMP_MAKE_SECOND));
    CHECK_FALSE(camp_hull_make_fits(second, CAMP_MAKE_FIRST + CAMP_MAKE_SECOND, CAMP_MAKE_THIRD));

    // End: the third make goes in whole in the last frame.
    const CampHullFrame third = camp_hull_frame(CAMP_MAKE_FIRST + CAMP_MAKE_SECOND, total, CAMP_QUEUE_ROOM);
    CHECK(third.last);
    CHECK(camp_hull_make_fits(third, CAMP_MAKE_FIRST + CAMP_MAKE_SECOND, CAMP_MAKE_THIRD));

    // A make larger than the room goes out in pieces: as the first make of its frame, and its rest in the next one.
    const CampHullFrame large = camp_hull_frame(0u, CAMP_MAKE_LARGE, CAMP_QUEUE_ROOM);
    CHECK(camp_hull_make_fits(large, 0u, CAMP_MAKE_LARGE));
    const CampHullFrame rest = camp_hull_frame(large.end, CAMP_MAKE_LARGE, CAMP_QUEUE_ROOM);
    CHECK(camp_hull_make_fits(rest, 0u, CAMP_MAKE_LARGE));
}

TEST_CASE("B1633: bodies waiting for a levelled disc write one line at entry, one per change and one at the end") {
    /* RED when: a frame of the same wait writes a line again, the first waiting frame or the end stands without a
     * line, or the end line names neither the frames the wait stood nor the bodies of its last frame. */
    uint64_t frames = 0u;
    uint32_t last = 0u;

    // No wait, no line.
    CampWaitLine line = camp_wait_step(frames, last, 0u);
    CHECK_FALSE(line.begins);
    CHECK_FALSE(line.changes);
    CHECK_FALSE(line.ends);

    // Entry: every body waits for the height of its patch.
    line = camp_wait_step(frames, last, CAMP_BODIES);
    CHECK(line.begins);
    CHECK_FALSE(line.changes);
    CHECK(line.frames == 1u);

    // Repeat: the same bodies wait on; counted, never written.
    for (uint64_t frame = 1u; frame < CAMP_WAIT_FRAMES; ++frame) {
        line = camp_wait_step(frames, last, CAMP_BODIES);
        CHECK_FALSE(line.begins);
        CHECK_FALSE(line.changes);
        CHECK_FALSE(line.ends);
    }
    CHECK(frames == CAMP_WAIT_FRAMES);

    // Change: a part of the disc was levelled, fewer bodies wait; one line with the number before.
    line = camp_wait_step(frames, last, CAMP_BODIES_LEVELLED);
    CHECK(line.changes);
    CHECK(line.last == CAMP_BODIES);
    CHECK(line.frames == CAMP_WAIT_FRAMES + 1u);

    // End: no body waits any more; one line with the frames the wait stood and the bodies of its last frame.
    line = camp_wait_step(frames, last, 0u);
    CHECK(line.ends);
    CHECK(line.frames == CAMP_WAIT_FRAMES + 1u);
    CHECK(line.last == CAMP_BODIES_LEVELLED);
    CHECK(frames == 0u);
    CHECK(last == 0u);

    // After the end, a frame without waiting bodies writes nothing.
    line = camp_wait_step(frames, last, 0u);
    CHECK_FALSE(line.ends);
}
