#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE AHEAD
 *
 * @file        godot_figure_ahead.hpp
 * @brief       Draws the figure the player leads at the wall clock, ahead of the draw clock the other figures keep
 * @description Every figure is drawn between the two fixed states around the draw time, two fixed steps behind the
 *              wall clock (godot_figure_step.hpp, PLAN_ASE_TICK T.5). The figure the player leads is drawn where
 *              his hand has already taken it (PLAN_ASE_TICK T.5 point 4): from the newest state of its ring,
 *              carried on to the wall clock by the velocity its port measured. figure_wall_time and
 *              figure_step_ahead hold that without a Godot type (godot_figure_step.cpp); figure_way_lead lays that
 *              way on the node of the body as figure_way_place does (godot_figure_way.cpp), so the follow camera
 *              (figure_way_ride) and the stand line (figure_way_of) read the same place.
 *
 *              WHY A HEADER OF ITS OWN AND NOT godot_figure_step.hpp: that header is included by every unit that
 *              draws, rides or tests a figure, so a line there compiles them all again; this one is included by the
 *              three units that define or call its functions (skill ase-tier-wipe, the way without a wipe), as the
 *              ride stands in godot_figure_ride.hpp beside the step it shifts. No constant stands here, so the file
 *              carries the name of what it does.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-12
 * @modified    2026-12-12
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>

namespace godot {
class Node3D;
struct Vector3;
}  // namespace godot

namespace ase::adp::godot {

/** The simulated time of the wall clock a draw time `draw_s` stands behind: `draw_s` plus the two fixed steps. */
double figure_wall_time(double draw_s);

/**
 * The way of the led figure at the wall clock `wall_s`: the newest state of `ring`, offset by the velocity its port
 * measured, `vel_x` east and `vel_z` north in m/s, over the time from that state to `wall_s`. False on an empty
 * ring; a wall clock not past the newest state, or a velocity that is not finite, lays the state without an offset.
 */
bool figure_step_ahead(FigureStepWay& way, const FigureStepRing& ring, double wall_s, double vel_x, double vel_z);

/**
 * figure_way_place for the led figure: its way at the wall clock of `draw_s` (figure_step_ahead), kept on the node
 * of `body` and returned as the place it is drawn at. A body without a ring is drawn at `place`, the newest place
 * of its port; a place that is not finite keeps the position the body was given last.
 */
::godot::Vector3 figure_way_lead(::godot::Node3D* body, const FigureStepRing& ring, double draw_s, double vel_x,
                                 double vel_z, const ::godot::Vector3& place);

}  // namespace ase::adp::godot
