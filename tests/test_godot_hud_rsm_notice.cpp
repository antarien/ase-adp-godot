/**
 * ASE ADAPTER TESTS - THE QUEUE OF THE LEARNING NOTICE LANE WITHOUT GODOT
 *
 * @file        test_godot_hud_rsm_notice.cpp
 * @design      DSGN_067
 * @brief       Pins the new row, the merge, the clock and the menu hold of the learning notices
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT package EXT.3, step 6: an event row of HUB_SKL_RSM_EVT stands from one
 *              pass of ase-skill to the next, so the lane takes a row only when the snapshot before did not carry it;
 *              equal notices of one activity that wait merge into one with the count of their rows and the latest
 *              value; one notice stands at a time for its time, the next comes a gap later; while a menu is used no
 *              notice starts, one that stands runs out. The times are those of theme.css (3200 ms, 900 ms), passed in
 *              seconds as RsmNoticeLane::bind passes them; every step of the clock is 0.5 s. The queue knows no action
 *              code: it compares rows and codes and the lane names them (texts.hud.rsm_action.<code>), so the codes
 *              here are numbers no BDI_CONST_ACTION_* carries, on purpose, and the queue answers alike (as the
 *              activity bars test does); the row ids and values are numbers of the test, never a value of the adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_rsm_notice.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr double kStands = 3.2;  // --ase-hud-rsm-notice-ms 3200
constexpr double kGap = 0.9;     // --ase-hud-rsm-notice-gap-ms 900
constexpr double kStep = 0.5;    // the clock moves in half seconds
constexpr uint32_t kFirst = 901u;   // an action code no BDI_CONST_ACTION_* carries
constexpr uint32_t kSecond = 902u;  // a second one

RsmNoticeEvent event_of(uint32_t row, uint32_t kind, uint32_t action, double value) {
    RsmNoticeEvent event;
    event.row = row;
    event.kind = kind;
    event.action = action;
    event.value = value;
    event.window = 10.0;
    return event;
}

RsmNoticeQueue queue_of() {
    RsmNoticeQueue queue;
    queue.time(kStands, kGap);
    return queue;
}

}  // namespace

TEST_CASE("rsm notice: a row the snapshot before carried is taken once") {
    RsmNoticeQueue queue = queue_of();
    const std::vector<RsmNoticeEvent> pass = {event_of(7u, GODOT_RSM_NOTICE_CNSL, kFirst, 120.0)};
    queue.feed(pass);
    queue.feed(pass);  // the same row in the next snapshot: ase-skill has not passed yet
    queue.feed(pass);
    queue.step(0.0, false);
    RsmNotice shown;
    REQUIRE(queue.showing(shown));
    CHECK(shown.kind == GODOT_RSM_NOTICE_CNSL);
    CHECK(shown.count == 1u);
    CHECK(shown.value == doctest::Approx(120.0));
    CHECK(queue.waiting() == 0u);
}

TEST_CASE("rsm notice: equal waiting notices of one activity merge, other activities stay apart") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(1u, GODOT_RSM_NOTICE_LVL, kSecond, 2.0)});
    queue.step(0.0, false);  // the level notice stands; the peaks below wait behind it
    queue.feed({event_of(2u, GODOT_RSM_NOTICE_PEAK, kFirst, 5.0)});
    queue.feed({event_of(3u, GODOT_RSM_NOTICE_PEAK, kFirst, 6.0)});
    queue.feed({event_of(4u, GODOT_RSM_NOTICE_PEAK, kFirst, 7.0)});
    queue.feed({event_of(5u, GODOT_RSM_NOTICE_PEAK, kSecond, 3.0)});
    CHECK(queue.waiting() == 2u);
    double now = 0.0;
    RsmNotice shown;
    while (queue.showing(shown) && shown.kind == GODOT_RSM_NOTICE_LVL) {
        now += kStep;
        queue.step(now, false);
    }
    // after the level notice and its gap the merged peaks of the first activity come: three rows, the latest record
    while (!queue.showing(shown)) {
        now += kStep;
        queue.step(now, false);
    }
    CHECK(shown.kind == GODOT_RSM_NOTICE_PEAK);
    CHECK(shown.action == kFirst);
    CHECK(shown.count == 3u);
    CHECK(shown.value == doctest::Approx(7.0));
    CHECK(queue.waiting() == 1u);
}

TEST_CASE("rsm notice: one notice at a time, the next a gap after the end of the last") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(1u, GODOT_RSM_NOTICE_FULL, kFirst, 171.0), event_of(2u, GODOT_RSM_NOTICE_SSP, 0u, 3.0)});
    queue.step(0.0, false);
    RsmNotice first;
    REQUIRE(queue.showing(first));
    CHECK(first.kind == GODOT_RSM_NOTICE_FULL);
    double now = 0.0;
    RsmNotice shown;
    double ended = -1.0;
    double next = -1.0;
    while (now < kStands + kGap + 2.0 * kStep) {
        now += kStep;
        queue.step(now, false);
        const bool stands = queue.showing(shown);
        if (!stands && ended < 0.0) {
            ended = now;
        }
        if (stands && shown.serial != first.serial && next < 0.0) {
            next = now;
        }
    }
    CHECK(ended == doctest::Approx(3.5));  // the first step at or past 3.2 s ends it
    CHECK(next == doctest::Approx(4.5));   // the first step at or past 3.2 + 0.9 s brings the next
    CHECK(shown.kind == GODOT_RSM_NOTICE_SSP);
}

TEST_CASE("rsm notice: while a menu is used no notice starts, one that stands runs out") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(1u, GODOT_RSM_NOTICE_CNSL, kFirst, 60.0)});
    queue.step(0.0, true);
    RsmNotice shown;
    CHECK_FALSE(queue.showing(shown));
    CHECK(queue.waiting() == 1u);
    queue.step(kStep, false);
    REQUIRE(queue.showing(shown));
    queue.feed({event_of(2u, GODOT_RSM_NOTICE_LVL, kFirst, 2.0)});
    double now = kStep;
    while (now < kStep + kStands + kGap + kStep) {
        now += kStep;
        queue.step(now, true);
    }
    CHECK_FALSE(queue.showing(shown));  // the first ran out under the menu, the level waits
    CHECK(queue.waiting() == 1u);
    queue.step(now + kStep, false);
    REQUIRE(queue.showing(shown));
    CHECK(shown.kind == GODOT_RSM_NOTICE_LVL);
}

TEST_CASE("rsm notice: the post-learning gain of ase-skill is a notice and merges per activity") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(11u, GODOT_RSM_NOTICE_GAIN, kFirst, 1.0)});
    queue.feed({event_of(12u, GODOT_RSM_NOTICE_GAIN, kFirst, 1.0)});  // the next full minute before the first stood
    queue.step(0.0, false);
    RsmNotice shown;
    REQUIRE(queue.showing(shown));
    CHECK(shown.kind == GODOT_RSM_NOTICE_GAIN);
    CHECK(shown.count == 2u);
    CHECK(queue.waiting() == 0u);
}

TEST_CASE("rsm notice: the day streak of ase-skill is a notice with the latest days") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(21u, GODOT_RSM_NOTICE_STREAK, kFirst, 2.0)});
    queue.feed({event_of(22u, GODOT_RSM_NOTICE_STREAK, kFirst, 3.0)});  // the next world day before the first stood
    queue.step(0.0, false);
    RsmNotice shown;
    REQUIRE(queue.showing(shown));
    CHECK(shown.kind == GODOT_RSM_NOTICE_STREAK);
    CHECK(shown.value == doctest::Approx(3.0));
}

TEST_CASE("rsm notice: a duration is whole minutes and two-digit seconds") {
    std::string min;
    std::string sec;
    rsm_minutes_seconds(171.0, min, sec);  // a beginner's limit of 171 s
    CHECK(min == "2");
    CHECK(sec == "51");
    rsm_minutes_seconds(9.6, min, sec);  // rounded to the whole second, padded to two digits
    CHECK(min == "0");
    CHECK(sec == "10");
    rsm_minutes_seconds(-4.0, min, sec);  // no duration below nothing
    CHECK(min == "0");
    CHECK(sec == "00");
}

TEST_CASE("rsm notice: a row without id or of a kind ase-skill does not file is no notice") {
    RsmNoticeQueue queue = queue_of();
    queue.feed({event_of(GODOT_RSM_NOTICE_ROW_NONE, GODOT_RSM_NOTICE_CNSL, kFirst, 60.0),
                event_of(9u, GODOT_RSM_NOTICE_KINDS, kFirst, 1.0)});
    queue.step(0.0, false);
    RsmNotice shown;
    CHECK_FALSE(queue.showing(shown));
    CHECK(queue.waiting() == 0u);
}

}  // namespace ase::adp::godot
