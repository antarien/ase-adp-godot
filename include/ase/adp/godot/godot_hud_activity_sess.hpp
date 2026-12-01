#pragma once

/**
 * ASE GODOT ADAPTER - HUD ACTIVITY SESSIONS
 *
 * @file        godot_hud_activity_sess.hpp
 * @brief       The curve of the last sessions of a held activity bar, without a Godot type
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5 item 2 ("Verlauf statt Augenblick"), usecase:101305 show skill
 *              progress: a hold on a bar shows the last sessions of its activity as a small curve. The sessions are
 *              the rows ase-skill books in its session ring (SkillChtSessSystem, HUB_SKL_RSM_SESS) as the port
 *              avatar.skill.sess.v1 laid them; the adapter counts nothing.
 *
 *              THE CURVE runs from the oldest booked session on the left to the newest on the right: the place of a
 *              session is its back (0 the newest) within the ring length len, the height its time under control tuc
 *              over the largest tuc of the same activity. A session without a ring, without a number or of another
 *              activity stands nowhere; fewer than GODOT_RSM_SESS_POINTS_MIN sessions draw no curve, since one point
 *              is no course.
 *
 *              NO GODOT TYPE, so the host tests drive it with any sessions; the drawing of the held bar reads it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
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

#include <cstddef>
#include <limits>
#include <vector>

namespace ase::adp::godot {

/** The fewest sessions that make a course: one point is no curve. */
constexpr size_t GODOT_RSM_SESS_POINTS_MIN = 2u;

/** One booked session of the led figure as the session port laid it, the fields the curve reads. */
struct ActivitySess {
    double acvt = std::numeric_limits<double>::quiet_NaN();  // the activity id of the session (SKILL_ACT_*)
    double back = std::numeric_limits<double>::quiet_NaN();  // places behind the newest session, 0 the newest
    double len = 0.0;                                         // sessions booked in the ring of the activity
    double tuc = std::numeric_limits<double>::quiet_NaN();   // seconds of time under control the session reached
};

/** One point of the curve as shares of its box: x 0 the oldest place to 1 the newest, y 0 nothing to 1 the best. */
struct ActivitySessPoint {
    double x = 0.0;
    double y = 0.0;
};

/**
 * The points of the sessions of activity `acvt` into `out`, oldest first; false while fewer than
 * GODOT_RSM_SESS_POINTS_MIN sessions of it stand.
 */
bool activity_sess_curve(const std::vector<ActivitySess>& sessions, double acvt, std::vector<ActivitySessPoint>& out);

}  // namespace ase::adp::godot
