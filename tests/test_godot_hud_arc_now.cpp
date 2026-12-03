/**
 * ASE ADAPTER TESTS - THE NOW LINE OF THE SKY ARC, WITHOUT GODOT
 *
 * @file        test_godot_hud_arc_now.cpp
 * @design      DSGN_067
 * @brief       Holds the window the sky arc folds its frames into before it writes a now line
 * @description Register B1432, host test ase-adp-godot-arcnow-test. SkyArc::draw wrote `debug arc now` in every frame
 *              because the acceptance derived its frame times, steps and rates from one line per frame. arc_now_fold
 *              and arc_now_cpu fold the frames into a window instead. Cases: entry, the first frame written at once
 *              as a window of one frame; repetition, no line while the frames stay inside GODOT_ARC_NOW_WINDOW_USEC,
 *              then one line with the frame count, the spreads of the frame times and the CPU time and the steps of
 *              every ring; end, a new set closes the window with its last frame whole and enters the new set with its
 *              first frame, the wall interval between them kept and no step counted across them. Register B1810: a
 *              window in which no ring stepped writes no line on the wall clock; it stays open over the standing frames
 *              and closes with the first frame that moves a ring again, its still steps counted.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_arc_pure.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** A frame of the arc with the day ring at `day`, the other rings at a tenth and a hundredth of it. */
SkyArcFrame now_frame(double day, uint64_t seq, double t) {
    SkyArcFrame frame;
    frame.rings[GODOT_ARC_SLOT_DAY].now = day;
    frame.rings[GODOT_ARC_SLOT_LUN].now = day / 10.0;
    frame.rings[GODOT_ARC_SLOT_YEAR].now = day / 100.0;
    frame.seq = seq;
    frame.elapsed = t;
    return frame;
}

}  // namespace

TEST_CASE("the now line writes the first frame at once and then one window, never a line per frame") {
    ArcNowWindow window;
    std::vector<ArcNowLine> out;
    // Entry: the first frame is written at once, before the signs of its frame, as a window of one frame.
    arc_now_fold(window, now_frame(0.10, 4u, 1.0), 1000000u, out);
    REQUIRE(out.size() == 1u);
    CHECK(std::string(out[0].why) == GODOT_ARC_NOW_ENTER);
    CHECK(out[0].frames == 1u);
    CHECK(out[0].last[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.10));
    CHECK(out[0].gaps == 0u);
    arc_now_cpu(window, 300u, GODOT_ARC_NOW_WINDOW_USEC, out);
    CHECK(out.size() == 1u);
    // Repetition: 29 more frames 16 ms apart stay in the window; the day gains 0.01 a frame, the 10th holds still.
    double day = 0.10;
    for (uint32_t frame = 1u; frame < 30u; ++frame) {
        day += frame == 10u ? 0.0 : 0.01;
        arc_now_fold(window, now_frame(day, 4u, 1.0 + 0.016 * frame), 1000000u + 16000u * frame, out);
        arc_now_cpu(window, 300u + frame, GODOT_ARC_NOW_WINDOW_USEC, out);
    }
    // RED when: the arc writes a line in every frame again (run 14:39: 504 HOST and 564 AVT now lines).
    CHECK(out.size() == 1u);
    // 32 frames span 31 x 16 ms = 496 ms, the 33rd reaches the half second and closes the window.
    for (uint32_t frame = 30u; frame < 33u; ++frame) {
        day += 0.01;
        arc_now_fold(window, now_frame(day, 4u, 1.0 + 0.016 * frame), 1000000u + 16000u * frame, out);
        arc_now_cpu(window, 300u + frame, GODOT_ARC_NOW_WINDOW_USEC, out);
    }
    REQUIRE(out.size() == 2u);
    const ArcNowLine& closed = out[1];
    CHECK(std::string(closed.why) == GODOT_ARC_NOW_WINDOW);
    CHECK(closed.frames == 33u);
    CHECK(closed.gaps == 32u);
    CHECK(closed.frame_p50_ms == doctest::Approx(16.0));
    CHECK(closed.frame_sum_ms == doctest::Approx(512.0));
    CHECK(closed.cpu_frames == 33u);
    CHECK(closed.cpu_max_usec == doctest::Approx(332.0));
    CHECK(closed.first[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.10));
    CHECK(closed.last[GODOT_ARC_SLOT_DAY] == doctest::Approx(day));
    const ArcNowSteps& steps = closed.steps[GODOT_ARC_SLOT_DAY];
    CHECK(steps.count == 32u);
    CHECK(steps.still == 1u);
    CHECK(steps.rewinds == 0u);
    CHECK(steps.p50 == doctest::Approx(0.01));
    CHECK(steps.max == doctest::Approx(0.01));
    CHECK(steps.large == 0u);
}

TEST_CASE("a new set ends the window with its last frame and enters the new one with its first") {
    ArcNowWindow window;
    std::vector<ArcNowLine> out;
    arc_now_fold(window, now_frame(0.20, 7u, 2.0), 5000000u, out);
    arc_now_cpu(window, 200u, GODOT_ARC_NOW_WINDOW_USEC, out);
    arc_now_fold(window, now_frame(0.21, 7u, 2.016), 5016000u, out);
    arc_now_cpu(window, 210u, GODOT_ARC_NOW_WINDOW_USEC, out);
    // A rewind inside the set counts; a step across the new set is no step.
    arc_now_fold(window, now_frame(0.205, 7u, 2.032), 5032000u, out);
    arc_now_cpu(window, 220u, GODOT_ARC_NOW_WINDOW_USEC, out);
    REQUIRE(out.size() == 1u);
    arc_now_fold(window, now_frame(0.50, 8u, 2.048), 5048000u, out);
    REQUIRE(out.size() == 3u);
    // End: the old window with its three frames, the last one whole, the rewind counted.
    CHECK(std::string(out[1].why) == GODOT_ARC_NOW_END);
    CHECK(out[1].seq == 7u);
    CHECK(out[1].frames == 3u);
    CHECK(out[1].last[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.205));
    CHECK(out[1].steps[GODOT_ARC_SLOT_DAY].count == 2u);
    CHECK(out[1].steps[GODOT_ARC_SLOT_DAY].rewinds == 1u);
    CHECK(out[1].steps[GODOT_ARC_SLOT_DAY].min == doctest::Approx(-0.005));
    // Entry of the new set: its first frame whole, the wall interval to the old set's last frame, no step across.
    CHECK(std::string(out[2].why) == GODOT_ARC_NOW_ENTER);
    CHECK(out[2].seq == 8u);
    CHECK(out[2].frames == 1u);
    CHECK(out[2].first[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.50));
    CHECK(out[2].frame_max_ms == doctest::Approx(16.0));
    CHECK(out[2].steps[GODOT_ARC_SLOT_DAY].count == 0u);
    // The entry frame stays the first frame of the window it opened.
    arc_now_cpu(window, 230u, GODOT_ARC_NOW_WINDOW_USEC, out);
    arc_now_fold(window, now_frame(0.51, 8u, 3.0), 5600000u, out);
    arc_now_cpu(window, 240u, GODOT_ARC_NOW_WINDOW_USEC, out);
    REQUIRE(out.size() == 4u);
    CHECK(std::string(out[3].why) == GODOT_ARC_NOW_WINDOW);
    CHECK(out[3].frames == 2u);
    CHECK(out[3].first[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.50));
}

TEST_CASE("B1810: a window in which no ring stepped writes no line until a ring moves again") {
    ArcNowWindow window;
    std::vector<ArcNowLine> out;
    // Entry: the first frame at once.
    arc_now_fold(window, now_frame(0.30, 5u, 1.0), 2000000u, out);
    arc_now_cpu(window, 100u, GODOT_ARC_NOW_WINDOW_USEC, out);
    REQUIRE(out.size() == 1u);
    // Repetition: the rings stand for 90 frames 16 ms apart, 1.44 s of wall clock, nearly three windows long.
    for (uint32_t frame = 1u; frame <= 90u; ++frame) {
        arc_now_fold(window, now_frame(0.30, 5u, 1.0 + 0.016 * frame), 2000000u + 16000u * frame, out);
        arc_now_cpu(window, 100u, GODOT_ARC_NOW_WINDOW_USEC, out);
    }
    // RED when: a standing window closes on the wall clock again (52 of 622 lines of the run 20261203-093815 repeated
    // the shares of the line before).
    CHECK(out.size() == 1u);
    // End of the stand: the first frame that moves the day closes the window, the standing frames counted in it.
    arc_now_fold(window, now_frame(0.31, 5u, 2.456), 2000000u + 16000u * 91u, out);
    arc_now_cpu(window, 100u, GODOT_ARC_NOW_WINDOW_USEC, out);
    REQUIRE(out.size() == 2u);
    const ArcNowLine& closed = out[1];
    CHECK(std::string(closed.why) == GODOT_ARC_NOW_WINDOW);
    CHECK(closed.frames == 92u);
    CHECK(closed.first[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.30));
    CHECK(closed.last[GODOT_ARC_SLOT_DAY] == doctest::Approx(0.31));
    CHECK(closed.steps[GODOT_ARC_SLOT_DAY].count == 91u);
    CHECK(closed.steps[GODOT_ARC_SLOT_DAY].still == 90u);
    CHECK(closed.frame_sum_ms == doctest::Approx(16.0 * 91.0));
    // After the end: a moving window closes again on the wall clock as before.
    double day = 0.31;
    for (uint32_t frame = 92u; frame < 125u; ++frame) {
        day += 0.001;
        arc_now_fold(window, now_frame(day, 5u, 1.0 + 0.016 * frame), 2000000u + 16000u * frame, out);
        arc_now_cpu(window, 100u, GODOT_ARC_NOW_WINDOW_USEC, out);
    }
    REQUIRE(out.size() == 3u);
    CHECK(std::string(out[2].why) == GODOT_ARC_NOW_WINDOW);
    CHECK(out[2].steps[GODOT_ARC_SLOT_DAY].still == 0u);
}

}  // namespace ase::adp::godot
