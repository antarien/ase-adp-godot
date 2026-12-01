/**
 * ASE ADAPTER TESTS - THE FRAMES PER SECOND OF THE HUD, WITHOUT GODOT
 *
 * @file        test_godot_hud_frame_rate.cpp
 * @design      DSGN_067
 * @brief       Holds the number the player reads and its verdict under the floor against series of frame distances
 * @description Operator order 2026-11-24. The window and the budget are the ones of the app: hud_band_rate_window_ms
 *              1000 (operator order 2026-11-30: over the 250 ms of hud_refresh_ms the number jumped) and
 *              view.frame_budget_ms 16.7, a floor of 60 (operator order 2026-12-01: at least 60 frames per second in
 *              the third-person camera). Cases: 60, 59.94, 59 and 30 frames a second against that floor, the same
 *              rounding against a 33.3 ms budget of 30, the number of a slow
 *              host at 2 frames a second, the edge from over to under and back named once each, a stall that shows in
 *              the very next reading, the time the app was away that counts as no frame, a number that changes only
 *              when the reading does, a jittering host that reads one calm number, distances that are no time, and a
 *              configuration that cannot judge. The counts are the ones data/probes/fps_window_probe.py computes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-24
 * @modified    2026-12-01
 * @version     00.00.02.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_frame_rate.hpp>

#include <limits>

namespace ase::adp::godot {

namespace {

constexpr double kWindow = 1.0;    // hud_band_rate_window_ms of SHA's design tokens, seconds
constexpr double kBudget = 16.7;     // view.frame_budget_ms of vivarium_start.json, a floor of 60
constexpr double kBudget30Hz = 33.3; // a budget of 30 frames a second, the floor before 2026-12-01

HudFrameRate rate_at(double budget_ms) {
    HudFrameRate rate;
    CHECK(rate.configure(kWindow, budget_ms));
    return rate;
}

HudFrameRate app_rate() {
    return rate_at(kBudget);
}

/** Counts over a steady series: the readings, the numbers that changed and the verdicts that changed. */
struct Run {
    int readings = 0;
    int changes = 0;
    int edges = 0;
};

Run run(HudFrameRate& rate, double per_second, double seconds) {
    Run out;
    const int frames = static_cast<int>(per_second * seconds);
    for (int i = 0; i < frames; ++i) {
        if (rate.frame(1.0 / per_second)) {
            ++out.readings;
            out.changes += rate.changed() ? 1 : 0;
            out.edges += rate.crossed() ? 1 : 0;
        }
    }
    return out;
}

}  // namespace

TEST_CASE("the floor is the frame budget of the configuration") {
    const HudFrameRate rate = app_rate();
    CHECK(rate.floor_rate() == 60);
    CHECK_FALSE(rate.known());
    CHECK(rate_at(kBudget30Hz).floor_rate() == 30);
}

TEST_CASE("sixty frames a second read 60, over the floor, one number and one verdict") {
    HudFrameRate rate = app_rate();
    const Run seen = run(rate, 60.0, 10.0);
    CHECK(seen.readings == 9);  // one reading a second, the first frame starts the count
    CHECK(rate.shown() == 60);
    CHECK_FALSE(rate.under());
    CHECK(seen.changes == 1);
    CHECK(seen.edges == 1);
}

TEST_CASE("sixty frames a second are no finding at the app's floor, fifty-nine and thirty are one") {
    HudFrameRate at = app_rate();
    run(at, 60.0, 10.0);
    CHECK(at.shown() == 60);
    CHECK_FALSE(at.under());

    HudFrameRate ntsc = app_rate();
    run(ntsc, 59.94, 10.0);
    CHECK(ntsc.shown() == 60);
    CHECK_FALSE(ntsc.under());

    HudFrameRate below = app_rate();
    run(below, 59.0, 10.0);
    CHECK(below.shown() == 59);
    CHECK(below.under());

    HudFrameRate old_floor = app_rate();
    run(old_floor, 30.0, 10.0);
    CHECK(old_floor.shown() == 30);
    CHECK(old_floor.under());
}

TEST_CASE("thirty frames a second are no finding, twenty-nine are one") {
    HudFrameRate at = rate_at(kBudget30Hz);
    run(at, 30.0, 10.0);
    CHECK(at.shown() == 30);
    CHECK_FALSE(at.under());

    HudFrameRate ntsc = rate_at(kBudget30Hz);
    run(ntsc, 29.97, 10.0);
    CHECK(ntsc.shown() == 30);
    CHECK_FALSE(ntsc.under());

    HudFrameRate below = rate_at(kBudget30Hz);
    run(below, 29.0, 10.0);
    CHECK(below.shown() == 29);
    CHECK(below.under());
}

TEST_CASE("a slow host reads its own two frames a second") {
    HudFrameRate rate = app_rate();
    const Run seen = run(rate, 2.0, 10.0);
    CHECK(seen.readings == 9);  // twenty frames, the first one starts the count, two frames fill a window
    CHECK(rate.shown() == 2);
    CHECK(rate.under());
    CHECK(seen.edges == 1);
}

TEST_CASE("the fall under the floor and the return are one edge each") {
    HudFrameRate rate = app_rate();
    run(rate, 60.0, 4.0);
    const Run falls = run(rate, 20.0, 4.0);
    CHECK(rate.under());
    CHECK(falls.edges == 1);
    const Run rises = run(rate, 60.0, 4.0);
    CHECK_FALSE(rate.under());
    CHECK(rises.edges == 1);
}

TEST_CASE("a stall shows in the reading it ends in") {
    HudFrameRate rate = app_rate();
    run(rate, 60.0, 4.0);
    CHECK(rate.frame(1.5));
    CHECK(rate.under());
    CHECK(rate.shown() < rate.floor_rate());
}

TEST_CASE("a host that jitters between 40 and 80 frames a second reads one calm number (operator 2026-11-30)") {
    HudFrameRate rate = app_rate();
    run(rate, 60.0, 1.0);
    int readings = 0;
    bool calm = true;
    for (int quarter = 0; quarter < 40; ++quarter) {
        const double per_second = quarter % 2 == 0 ? 40.0 : 80.0;
        for (int i = 0; i < static_cast<int>(per_second / 4.0); ++i) {
            if (rate.frame(1.0 / per_second)) {
                ++readings;
                calm = calm && rate.shown() == 60;
            }
        }
    }
    CHECK(readings == 10);
    CHECK(calm);
}

TEST_CASE("the time the app was away counts as no frame") {
    HudFrameRate rate = app_rate();
    run(rate, 60.0, 4.0);
    rate.restart();
    CHECK_FALSE(rate.frame(3600.0));
    CHECK(rate.shown() == 60);
    const Run back = run(rate, 60.0, 4.0);
    CHECK(back.edges == 0);
    CHECK_FALSE(rate.under());
}

TEST_CASE("a distance that is no time counts as no frame") {
    HudFrameRate rate = app_rate();
    run(rate, 60.0, 4.0);
    CHECK_FALSE(rate.frame(0.0));
    CHECK_FALSE(rate.frame(-1.0));
    CHECK_FALSE(rate.frame(std::numeric_limits<double>::quiet_NaN()));
    CHECK_FALSE(rate.frame(std::numeric_limits<double>::infinity()));
    run(rate, 60.0, 4.0);
    CHECK(rate.shown() == 60);
    CHECK_FALSE(rate.under());
}

TEST_CASE("a configuration that cannot judge is refused and judges nothing") {
    HudFrameRate rate;
    CHECK_FALSE(rate.configure(0.0, kBudget));
    CHECK_FALSE(rate.configure(kWindow, 0.0));
    CHECK_FALSE(rate.configure(kWindow, 1.0e9));
    CHECK_FALSE(rate.configure(std::numeric_limits<double>::quiet_NaN(), kBudget));
    CHECK_FALSE(rate.frame(1.0));
    CHECK_FALSE(rate.frame(1.0));
    CHECK_FALSE(rate.known());
}

}  // namespace ase::adp::godot
