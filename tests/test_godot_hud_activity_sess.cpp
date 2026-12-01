/**
 * ASE GODOT ADAPTER - HUD ACTIVITY SESSIONS TEST
 *
 * @file        test_godot_hud_activity_sess.cpp
 * @brief       The curve of the last sessions of a held bar: order, shares, the activity filter and the floor of points
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5 item 2, usecase:101305 show skill progress. Drives
 *              activity_sess_curve with sessions as avatar.skill.sess.v1 lays them: back 0 the newest, len the ring,
 *              tuc the time under control. No Godot type, no host.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    process/validation/check
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_activity_sess.hpp>

#include <limits>
#include <vector>

namespace ase::adp::godot {

namespace {

/** SKILL_ACT_* of two activities of ase-skill types.hpp, digging and planting. */
constexpr double kDig = 1.0;
constexpr double kPlant = 2.0;
/** The ring length of the sessions of these cases. */
constexpr double kLen = 3.0;

ActivitySess session(double acvt, double back, double len, double tuc) {
    ActivitySess out;
    out.acvt = acvt;
    out.back = back;
    out.len = len;
    out.tuc = tuc;
    return out;
}

}  // namespace

TEST_CASE("activity sessions: the curve runs from the oldest session left to the newest right, its height over the best") {
    // ring places as the port lays them, in no order: back 0 the newest
    const std::vector<ActivitySess> sessions = {session(kDig, 0.0, kLen, 30.0), session(kDig, 2.0, kLen, 60.0),
                                                session(kDig, 1.0, kLen, 15.0)};
    std::vector<ActivitySessPoint> points;
    REQUIRE(activity_sess_curve(sessions, kDig, points));
    REQUIRE(points.size() == 3u);
    CHECK(points[0].x == doctest::Approx(0.0));  // back 2: the oldest
    CHECK(points[0].y == doctest::Approx(1.0));  // 60 s is the best
    CHECK(points[1].x == doctest::Approx(0.5));
    CHECK(points[1].y == doctest::Approx(0.25));
    CHECK(points[2].x == doctest::Approx(1.0));  // back 0: the newest
    CHECK(points[2].y == doctest::Approx(0.5));
}

TEST_CASE("activity sessions: only the held bar's activity counts, a row without a number or ring stands nowhere") {
    const double none = std::numeric_limits<double>::quiet_NaN();
    const std::vector<ActivitySess> sessions = {
        session(kDig, 0.0, kLen, 10.0),   session(kDig, 1.0, kLen, 20.0), session(kPlant, 0.0, kLen, 900.0),
        session(kDig, none, kLen, 99.0),  session(kDig, 2.0, 0.0, 99.0),  session(kDig, 2.0, kLen, none),
        session(kDig, kLen, kLen, 99.0)};
    std::vector<ActivitySessPoint> points;
    REQUIRE(activity_sess_curve(sessions, kDig, points));
    REQUIRE(points.size() == 2u);
    // RED when: the planting session or a row without a number set the top - 20 s must be the best of digging
    CHECK(points[1].y == doctest::Approx(0.5));
    CHECK(points[0].y == doctest::Approx(1.0));
}

TEST_CASE("activity sessions: one session is no course, and no session of the activity draws nothing") {
    std::vector<ActivitySessPoint> points;
    CHECK_FALSE(activity_sess_curve({session(kDig, 0.0, 1.0, 40.0)}, kDig, points));
    CHECK(points.size() == 1u);
    CHECK(points[0].x == doctest::Approx(1.0));
    CHECK_FALSE(activity_sess_curve({session(kPlant, 0.0, kLen, 40.0)}, kDig, points));
    CHECK(points.empty());
}

}  // namespace ase::adp::godot
