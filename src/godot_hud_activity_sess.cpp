/**
 * ASE GODOT ADAPTER - HUD ACTIVITY SESSIONS
 *
 * @file        godot_hud_activity_sess.cpp
 * @brief       The curve of the last sessions of a held activity bar, without a Godot type
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5 item 2: the places and heights of the sessions of one activity
 *              as shares of the curve's box. Every number is a field of a session row as avatar.skill.sess.v1 laid it.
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

#include <ase/adp/godot/godot_hud_activity_sess.hpp>

#include <algorithm>

namespace ase::adp::godot {

bool activity_sess_curve(const std::vector<ActivitySess>& sessions, double acvt, std::vector<ActivitySessPoint>& out) {
    out.clear();
    // The best time of the activity is the top of the box; NaN fails every comparison, so a row without a number
    // or of another activity never counts.
    double top = 0.0;
    for (const ActivitySess& session : sessions) {
        if (session.acvt == acvt && session.len >= 1.0 && session.back >= 0.0 && session.back < session.len &&
            session.tuc >= 0.0 && session.tuc > top) {
            top = session.tuc;
        }
    }
    for (const ActivitySess& session : sessions) {
        if (!(session.acvt == acvt && session.len >= 1.0 && session.back >= 0.0 && session.back < session.len &&
              session.tuc >= 0.0)) {
            continue;
        }
        ActivitySessPoint point;
        // the oldest booked place (back = len - 1) stands left, the newest (back = 0) right; a ring of one stands right
        point.x = session.len > 1.0 ? (session.len - 1.0 - session.back) / (session.len - 1.0) : 1.0;
        point.y = top > 0.0 ? session.tuc / top : 0.0;
        out.push_back(point);
    }
    std::sort(out.begin(), out.end(),
              [](const ActivitySessPoint& a, const ActivitySessPoint& b) { return a.x < b.x; });
    return out.size() >= GODOT_RSM_SESS_POINTS_MIN;
}

}  // namespace ase::adp::godot
