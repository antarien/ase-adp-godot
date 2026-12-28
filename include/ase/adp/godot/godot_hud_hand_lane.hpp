#pragma once

/**
 * ASE GODOT ADAPTER - HUD HAND LANE: THE MOVABLE ELEMENTS CLEAR OF THE RESTING THUMBS
 *
 * @file        godot_hud_hand_lane.hpp
 * @brief       Where an element beside the resting thumbs stands on a touch surface, or that it is not drawn
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE E35, E36, E39, E54, E59, E61 and the belt, and the operator's rule of
 *              2026-12-28 05:33: the place of the resting stick ring (E19) and of the orbit cross (E20) is fixed, the
 *              movable element gives way or hides by context. Three rules, each with the same lane:
 *                hand_lane_x      a line that reaches into a thumb zone moves toward the middle until it clears it,
 *                                 and is not drawn where its column has no room there or where it would meet the
 *                                 toast standing in this frame;
 *                hand_lane_clear  a box enters no thumb's disc (the ring's reach about the stick's rest, the cross's
 *                                 reach about the orbit's rest), measured as hud_thumb_clear measures it;
 *                hand_lane_drop   how far a box sinks until it clears both discs: the belt's end slot keeps its tap.
 *              The token places stay as they are, so a surface without touch draws every element at its place.
 *              No Godot type: the drawing code and the acceptance program judge with the same functions.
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

namespace ase::adp::godot {

/**
 * The lane the movable elements keep free of the resting thumbs on a touch surface. Without touch every element
 * stands at its token place; `on` turns the held thing's lines to the lane, `touch` the elements of every state.
 */
struct HandLane {
    bool on = false;            // the lines of hand_lane_x give way: a touch surface, and for the held lines a thing held
    bool touch = false;         // a touch surface: the thumbs rest at their places
    double lo = 0.0;            // hud_figure_stick_zone_x + _w: where the stick zone ends
    double hi = 0.0;            // hud_figure_orbit_zone_x: where the orbit zone begins
    double left_end = 0.0;      // hud_hand_divider_left_to: the end of the left column
    double right_start = 0.0;   // hud_hand_divider_right_from: the start of the right column
    double stick_x = 0.0;       // hud_figure_stick_rest_x
    double stick_y = 0.0;       // hud_figure_stick_rest_y
    double orbit_x = 0.0;       // hud_figure_orbit_rest_x
    double orbit_y = 0.0;       // hud_figure_orbit_rest_y
    double reach = 0.0;         // hud_figure_stick_radius: the ring's reach about its rest
    double cross_reach = 0.0;   // hud_figure_orbit_cross_reach: the cross's reach about its rest
    double toast_left = 0.0;    // the box of the toast standing in this frame, left equal to right while none stands
    double toast_top = 0.0;
    double toast_right = 0.0;
    double toast_bottom = 0.0;
};

/**
 * Moves `x` of a line `wide` units long, its box from y - size to y and `anchor` its share left of x, toward the
 * middle until it clears the thumb zone it reaches into; false when the column has no room for it there or the
 * moved line meets the standing toast, and the line is not drawn. A line that reaches into no zone keeps its x.
 */
bool hand_lane_x(const HandLane& lane, double anchor, double wide, double y, double size, double& x);

/** True when the box enters neither thumb's disc on a touch surface, and always without touch. */
bool hand_lane_clear(const HandLane& lane, double left, double top, double right, double bottom);

/** How far the box sinks until it enters neither thumb's disc; 0 when it is clear or without touch. */
double hand_lane_drop(const HandLane& lane, double left, double top, double right, double bottom);

}  // namespace ase::adp::godot
