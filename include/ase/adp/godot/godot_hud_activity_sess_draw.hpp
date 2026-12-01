#pragma once

/**
 * ASE GODOT ADAPTER - HUD ACTIVITY SESSION CURVE
 *
 * @file        godot_hud_activity_sess_draw.hpp
 * @brief       ActivitySessBlock: the curve of the last sessions of a held activity bar over the band
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5 item 2 ("Verlauf statt Augenblick"), usecase:101305 show skill
 *              progress. A part of ActivityBars, drawn after the bars while a finger holds one of them in the bottom
 *              band: a box of hud_rsm_sess_w by hud_rsm_sess_h at the row's start, its foot hud_rsm_sess_dy above the
 *              tallest bar, a floor line in the HUD white, the curve of activity_sess_curve in the activity's tone and
 *              a dot on the newest session. The sessions are those of the held bar's activity as avatar.skill.sess.v1
 *              laid them; the held action finds its activity through the acvt of its learning entry
 *              (avatar.skill.lvl.v1). Without two sessions of it nothing is drawn.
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

#include <ase/adp/godot/godot_hud_activity_bars.hpp>
#include <ase/adp/godot/godot_hud_activity_sess.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The session curve of the held bar. */
class ActivitySessBlock {
public:
    /** Binds hud_rsm_sess_* and OVERLAY_INK; false with the missing name. */
    bool bind(const UiTheme& theme, std::string& failed);

    /**
     * Draws the curve of the sessions of activity `acvt` over `row` under `frame` in `tone`; nothing while fewer than
     * GODOT_RSM_SESS_POINTS_MIN sessions of it stand.
     */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityBarsLayout& row,
              const std::vector<ActivitySess>& sessions, double acvt, const ::godot::Color& tone);

private:
    double w_ = 0.0;              // hud_rsm_sess_w
    double h_ = 0.0;              // hud_rsm_sess_h
    double dy_ = 0.0;             // hud_rsm_sess_dy
    double line_ = 0.0;           // hud_rsm_sess_line
    double dot_ = 0.0;            // hud_rsm_sess_dot
    double track_alpha_ = 0.0;    // hud_rsm_sess_track_alpha
    ::godot::Color ink_;          // OVERLAY_INK
    std::vector<ActivitySessPoint> points_;  // the curve of this frame, activity_sess_curve
};

}  // namespace ase::adp::godot
