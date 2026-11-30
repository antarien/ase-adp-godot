/**
 * ASE ADAPTER TESTS - THE FIRE FLAG STANDS OFF THE RESTING STICK, WITHOUT GODOT
 *
 * @file        test_godot_hud_flag_keep.cpp
 * @design      DSGN_067
 * @brief       Pins that no part of a flag, its leader from the anchor, its 45° bend, its bar or its card, lies on the
 *              place it must keep clear, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 15 orders it for the fire flag
 *              and the resting stick (16 lg off it)
 * @description Host test ase-adp-godot-flagkeep-test. flag_keep_clear and flag_segment_meets
 *              (godot_hud_flag_pure.cpp) are called with places of their own; the test looks at the drawn flag by its
 *              own sampling of the slant, the bar and the card, never through the function it checks. A sweep over
 *              fires across the whole picture holds every case, the leader excepted only where the fire itself lies
 *              behind the stick.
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

#include <ase/adp/godot/godot_hud_flag_pure.hpp>
#include <ase/math/math.hpp>

TEST_CASE("EXT_2 row 15: no part of the fire flag, leader, bend, bar or card, lies on the resting stick") {
    using ase::adp::godot::flag_keep_clear;
    using ase::adp::godot::flag_segment_meets;
    // keep: the stick at rest (90, 451.1), radius 46, grown by hud-figure-flag-keep 8 (16 lg); region [28, 336] x
    // [168, 548] (hud-flag-room-*); the card reaches 10 above its bar and 60 below it
    const double kl = 36.0;
    const double kt = 397.1;
    const double kr = 144.0;
    const double kb = 505.1;
    const double top_dy = -10.0;
    const double depth = 60.0;
    // an independent look at the drawn flag: points along the leader's slant (when `leader`), along the bar from the
    // bend to its far end, and over the card; true when none of them lies inside [l, r] x [t, b]
    const auto clear_of = [&](double l, double t, double r, double b, double ax, double ay, double dir, double ey,
                              double column, double run, bool leader) {
        const auto in = [&](double x, double y) {
            return x > l + 1e-6 && x < r - 1e-6 && y > t + 1e-6 && y < b - 1e-6;
        };
        const double bend = ax + dir * ase::math::abs(ey - ay);
        const double end = column + dir * run;
        for (int step = 0; step <= 400; ++step) {
            const double share = static_cast<double>(step) / 400.0;
            if (leader && in(ax + (bend - ax) * share, ay + (ey - ay) * share)) {
                return false;
            }
            if (in(bend + (end - bend) * share, ey)) {
                return false;
            }
            for (int row = 0; row <= 40; ++row) {
                const double down = static_cast<double>(row) / 40.0;
                if (in(column + (end - column) * share, ey + top_dy + (depth - top_dy) * down)) {
                    return false;
                }
            }
        }
        return true;
    };
    const auto place = [&](double ax, double ay, double& dir, double& ey, double run, double l, double t, double r,
                           double b, double room_top, double room_bottom) {
        double column = 0.0;
        flag_keep_clear(ax, ay, run, top_dy, depth, l, t, r, b, 28.0, room_top, 336.0, room_bottom, dir, ey, column);
        return column;
    };

    // the slant and the bar through the inside are seen, a touch of the edge is not
    CHECK(flag_segment_meets(0.0, 450.0, 200.0, 450.0, kl, kt, kr, kb));
    CHECK(!flag_segment_meets(0.0, kt, 200.0, kt, kl, kt, kr, kb));
    CHECK(flag_segment_meets(20.0, 380.0, 80.0, 440.0, kl, kt, kr, kb));
    CHECK(!flag_segment_meets(150.0, 380.0, 200.0, 430.0, kl, kt, kr, kb));

    // a flag clear of the stick stands as it is
    double dir = 1.0;
    double ey = 330.0;
    double column = place(200.0, 300.0, dir, ey, 100.0, kl, kt, kr, kb, 168.0, 548.0);
    CHECK(dir == doctest::Approx(1.0));
    CHECK(ey == doctest::Approx(330.0));
    CHECK(column == doctest::Approx(230.0));
    // a fire right of the stick, left of the middle: its flag opens to the right and stays clear
    dir = 1.0;
    ey = 460.0;
    column = place(160.0, 440.0, dir, ey, 150.0, kl, kt, kr, kb, 168.0, 548.0);
    CHECK(ey == doctest::Approx(460.0));
    CHECK(column == doctest::Approx(180.0));
    CHECK(clear_of(kl, kt, kr, kb, 160.0, 440.0, dir, ey, column, 150.0, true));

    // a fire at the left above the stick: the card opened right lay on it; the flag never moves across the stick
    // (its bar would cross it), it goes above the stick, leader and bar clear
    dir = 1.0;
    ey = 400.0;
    column = place(60.0, 380.0, dir, ey, 150.0, kl, kt, kr, kb, 168.0, 548.0);
    CHECK(dir == doctest::Approx(1.0));
    CHECK(ey == doctest::Approx(kt - depth));
    CHECK(clear_of(kl, kt, kr, kb, 60.0, 380.0, dir, ey, column, 150.0, true));
    // the other side first when it is free (keep at [200, 300] here)
    dir = 1.0;
    ey = 400.0;
    column = place(180.0, 380.0, dir, ey, 60.0, 200.0, kt, 300.0, kb, 168.0, 548.0);
    CHECK(dir == doctest::Approx(-1.0));
    CHECK(ey == doctest::Approx(400.0));
    CHECK(column == doctest::Approx(160.0));
    CHECK(clear_of(200.0, kt, 300.0, kb, 180.0, 380.0, dir, ey, column, 60.0, true));
    // below the stick when that is the shorter way
    dir = 1.0;
    ey = 500.0;
    column = place(60.0, 520.0, dir, ey, 150.0, kl, kt, kr, kb, 380.0, 660.0);
    CHECK(ey == doctest::Approx(kb - top_dy));
    CHECK(clear_of(kl, kt, kr, kb, 60.0, 520.0, dir, ey, column, 150.0, true));
    // a fire behind the stick: its leader starts there, bar and card still stand clear
    dir = 1.0;
    ey = 470.0;
    column = place(90.0, 450.0, dir, ey, 150.0, kl, kt, kr, kb, 168.0, 548.0);
    CHECK(ey == doctest::Approx(kt - depth));
    CHECK(clear_of(kl, kt, kr, kb, 90.0, 450.0, dir, ey, column, 150.0, false));

    // a fire just beneath the stick: every 45° slant upwards crosses it and no card fits below the fire (the region
    // ends 43 below the stick's place, the card needs 70); bar and card stand clear, and the slant takes the shortest
    // way through the stick's place of the places tried
    dir = 1.0;
    ey = 488.0;
    column = place(90.0, 530.0, dir, ey, 150.0, kl, kt, kr, kb, 168.0, 548.0);
    CHECK(clear_of(kl, kt, kr, kb, 90.0, 530.0, dir, ey, column, 150.0, false));
    CHECK(ase::adp::godot::flag_segment_inside(90.0, 530.0, 90.0 + dir * ase::math::abs(ey - 530.0), ey, kl, kt, kr,
                                               kb) > 0.0);
    CHECK(ase::adp::godot::flag_segment_inside(0.0, 450.0, 200.0, 450.0, kl, kt, kr, kb) ==
          doctest::Approx((kr - kl) * (kr - kl)));

    // every fire over the whole picture, its flag from the side with more room and lifted into the region: no flag
    // ends on the stick; the leader is excused only where every 45° slant crosses the stick's place: a fire inside
    // it, or beneath it closer to its foot than to either side (the region leaves no card below such a fire)
    int placed = 0;
    for (double ax = 0.0; ax <= 360.0; ax += 6.0) {
        for (double ay = 170.0; ay <= 600.0; ay += 6.0) {
            const double run = 150.0;
            dir = ase::adp::godot::flag_side(ax, 28.0, 336.0);
            ey = ay + 20.0;
            ey += ase::adp::godot::flag_lift(ey + top_dy, ey + depth, 168.0, 548.0);
            column = place(ax, ay, dir, ey, run, kl, kt, kr, kb, 168.0, 548.0);
            const bool inside = ax > kl && ax < kr && ay > kt && ay < kb;
            const bool beneath = ay >= kb && ay - kb < ase::math::min(kr - ax, ax - kl);
            const bool behind = inside || beneath;
            CHECK_MESSAGE(clear_of(kl, kt, kr, kb, ax, ay, dir, ey, column, run, !behind), "fire ", ax, " ", ay);
            ++placed;
        }
    }
    CHECK(placed > 0);
}

TEST_CASE("EXT_2 R6, B1111: the fire flag keeps off the stick and off every chip of the action fan at once") {
    using ase::adp::godot::flag_keep_clear;
    using ase::adp::godot::flag_keep_clear_all;
    // the stick's place as above, a chip of the fan right of the fire; region [28, 336] x [168, 548]
    const std::vector<double> stick = {36.0, 397.1, 144.0, 505.1};
    const std::vector<double> chip = {200.0, 330.0, 240.0, 370.0};
    const double top_dy = -10.0;
    const double depth = 60.0;
    const double run = 100.0;
    // an independent look at the card: points over the card's box from its column over the bar of `run`
    const auto card_clear = [&](const std::vector<double>& place, double dir, double ey, double column) {
        const double low = ase::math::min(column, column + dir * run);
        const double high = ase::math::max(column, column + dir * run);
        for (int step = 0; step <= 200; ++step) {
            const double x = low + (high - low) * static_cast<double>(step) / 200.0;
            for (int row = 0; row <= 40; ++row) {
                const double y = ey + top_dy + (depth - top_dy) * static_cast<double>(row) / 40.0;
                if (x > place[0] + 1e-6 && x < place[2] - 1e-6 && y > place[1] + 1e-6 && y < place[3] - 1e-6) {
                    return false;
                }
            }
        }
        return true;
    };

    // the fire at (160, 300) opens right at 330: off the stick it stands as it is, and its card lies on the chip
    double dir = 1.0;
    double ey = 330.0;
    double column = 0.0;
    flag_keep_clear(160.0, 300.0, run, top_dy, depth, stick[0], stick[1], stick[2], stick[3], 28.0, 168.0, 336.0,
                    548.0, dir, ey, column);
    CHECK(dir == doctest::Approx(1.0));
    CHECK(ey == doctest::Approx(330.0));
    CHECK(!card_clear(chip, dir, ey, column));

    // with the chip in the set the flag takes the other side at the same height, clear of both
    std::vector<double> both = stick;
    both.insert(both.end(), chip.begin(), chip.end());
    dir = 1.0;
    ey = 330.0;
    flag_keep_clear_all(160.0, 300.0, run, top_dy, depth, both, 28.0, 168.0, 336.0, 548.0, dir, ey, column);
    CHECK(dir == doctest::Approx(-1.0));
    CHECK(ey == doctest::Approx(330.0));
    CHECK(card_clear(chip, dir, ey, column));
    CHECK(card_clear(stick, dir, ey, column));

    // one place in the set gives exactly flag_keep_clear, and a place without area counts as none
    for (double ax = 40.0; ax <= 320.0; ax += 20.0) {
        for (double ay = 200.0; ay <= 540.0; ay += 20.0) {
            double one_dir = 1.0;
            double one_ey = ay + 20.0;
            double one_column = 0.0;
            flag_keep_clear(ax, ay, run, top_dy, depth, stick[0], stick[1], stick[2], stick[3], 28.0, 168.0, 336.0,
                            548.0, one_dir, one_ey, one_column);
            std::vector<double> set = stick;
            set.insert(set.end(), {250.0, 250.0, 250.0, 260.0});
            double all_dir = 1.0;
            double all_ey = ay + 20.0;
            double all_column = 0.0;
            flag_keep_clear_all(ax, ay, run, top_dy, depth, set, 28.0, 168.0, 336.0, 548.0, all_dir, all_ey,
                                all_column);
            CHECK_MESSAGE(one_dir == doctest::Approx(all_dir), "fire ", ax, " ", ay);
            CHECK_MESSAGE(one_ey == doctest::Approx(all_ey), "fire ", ax, " ", ay);
            CHECK_MESSAGE(one_column == doctest::Approx(all_column), "fire ", ax, " ", ay);
        }
    }
}
