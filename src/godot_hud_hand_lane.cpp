/**
 * ASE GODOT ADAPTER - HUD HAND LANE: THE MOVABLE ELEMENTS CLEAR OF THE RESTING THUMBS
 *
 * @file        godot_hud_hand_lane.cpp
 * @brief       Where an element beside the resting thumbs stands on a touch surface, or that it is not drawn
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE E35, E36, E39, E54, E59, E61 and the belt, see godot_hud_hand_lane.hpp.
 *              No Godot type, so the acceptance program judges the rules the drawing code draws with.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.01.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_hand_lane.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

namespace {

// The root of a square in units of the surface; ase-math roots in float, a precision far under a unit of the HUD.
double root(double value) {
    return static_cast<double>(ase::math::sqrt(static_cast<float>(ase::math::max(0.0, value))));
}

// The distance from (x, y) to the nearest point of the box, as hud_thumb_clear measures a drawn box against a thumb.
double box_away(double left, double top, double right, double bottom, double x, double y) {
    const double dx = ase::math::max(0.0, ase::math::max(left - x, x - right));
    const double dy = ase::math::max(0.0, ase::math::max(top - y, y - bottom));
    return root(dx * dx + dy * dy);
}

// How far the box sinks until it leaves the disc of reach `reach` about (x, y); 0 when it is clear of it.
double disc_drop(double left, double top, double right, double bottom, double x, double y, double reach) {
    if (!(box_away(left, top, right, bottom, x, y) < reach)) {
        return 0.0;
    }
    const double dx = ase::math::max(0.0, ase::math::max(left - x, x - right));
    // the box's top meets the disc's edge straight below the centre's column, a half chord under its centre
    return ase::math::max(0.0, y + root(reach * reach - dx * dx) - top);
}

}  // namespace

bool hand_lane_x(const HandLane& lane, double anchor, double wide, double y, double size, double& x) {
    const double left = x - wide * anchor;
    const double right = left + wide;
    // the box from y - size to y meets the band of a resting thumb, its rest y plus and minus the reach of its sign
    const bool by_stick = lane.on && left < lane.lo && y > lane.stick_y - lane.reach && y - size < lane.stick_y + lane.reach;
    const bool by_orbit = lane.on && right > lane.hi && y > lane.orbit_y - lane.cross_reach &&
                          y - size < lane.orbit_y + lane.cross_reach;
    if (!by_stick && !by_orbit) {
        return true;
    }
    // the line starts where the stick zone ends, or ends where the orbit zone begins
    x += by_stick ? lane.lo - left : lane.hi - right;
    const double moved = x - wide * anchor;
    const bool room = by_stick ? lane.lo + wide <= lane.left_end : lane.hi - wide >= lane.right_start;
    // the moved line yields to the toast standing in this frame (UXD-0200): where it would meet it, it is not drawn
    const bool toast = lane.toast_right > lane.toast_left && moved < lane.toast_right && moved + wide > lane.toast_left &&
                       y - size < lane.toast_bottom && y > lane.toast_top;
    return room && !toast;
}

bool hand_lane_clear(const HandLane& lane, double left, double top, double right, double bottom) {
    return !lane.touch || (!(box_away(left, top, right, bottom, lane.stick_x, lane.stick_y) < lane.reach) &&
                           !(box_away(left, top, right, bottom, lane.orbit_x, lane.orbit_y) < lane.cross_reach));
}

double hand_lane_drop(const HandLane& lane, double left, double top, double right, double bottom) {
    if (!lane.touch) {
        return 0.0;
    }
    const double stick = disc_drop(left, top, right, bottom, lane.stick_x, lane.stick_y, lane.reach);
    const double orbit = disc_drop(left, top + stick, right, bottom + stick, lane.orbit_x, lane.orbit_y, lane.cross_reach);
    return stick + orbit;
}

}  // namespace ase::adp::godot
