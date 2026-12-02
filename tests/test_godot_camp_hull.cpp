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
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:5436 - kindle fire
 * @actor       Funken (FNKN)
 * @register    B1467
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.00.00001 [seed]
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
