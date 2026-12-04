#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE STEP
 *
 * @file        godot_figure_step.hpp
 * @brief       The place a frame draws a figure at: the place of its port plus a mesh offset that decays to zero
 * @description The Kinetic tier moves a figure in every frame by the real frame time, cut into substeps of at
 *              most 0.05 s, at most eight, the last taking the rest (TickScheduler::tick), and the body port gives
 *              its place. The figure is never blended between two places of its port: the
 *              body stands at the place the port gives now, and only the drawn mesh carries an offset from it.
 *              When the port moves the body, the offset takes up the move less the walk of the frame, the level
 *              velocity of the record times dt: the walk is drawn at once, a correction is kept as offset, so the
 *              mesh stays where it was drawn, and every frame the offset decays towards zero by the share
 *              1 - e^(-dt / tau). A correction
 *              therefore sets the body at once and the mesh follows it without a jump (CAUSA_ASE_CAMERA, chain
 *              step 8).
 *
 *              THE DRAWN PACE IS THE PACE OF THE BODY. A blend from the place before to the place now over the
 *              span of the last move draws, at a move in every frame, the step of the frame before: under frames
 *              of changing length the drawn figure then runs at half and at twice its pace in turn (operator
 *              2026-12-01: speed changes although the ground does not). The decaying offset keeps no span.
 *
 *              THE DECAY IS FREE OF THE FRAME RATE. Two frames of dt/2 take off as much as one frame of dt, so the
 *              mesh catches up in the same time at 20 and at 120 frames per second (figure_turn_closed).
 *
 *              THE CAMERA RIDES THE DRAWN MESH. The player camera follows the figure; the offset of the drawn mesh
 *              from the port's place is laid on eye and aim as well, so the camera keeps its distance to the drawn
 *              body in every frame (godot_figure_scene.cpp, aim_figure_camera).
 *
 *              No Godot type stands here, so the step is tested without a Godot process
 *              (tests/test_godot_figure_step.cpp); the node of a figure keeps it as meta (godot_figure_way.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-04
 * @version     00.00.29.00033 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/** The place the port gave a figure last and the offset of its drawn mesh from it, in the scene frame. */
struct FigureStepWay {
    double to_x = 0.0;   // the place the port gave last: the body stands here
    double to_y = 0.0;
    double to_z = 0.0;
    double off_x = 0.0;  // the drawn mesh minus the place of the port, decaying to zero
    double off_y = 0.0;
    double off_z = 0.0;
};

/**
 * Takes the place `x`, `y`, `z` the port gives in a frame of `dt` seconds into `way`; `fresh` for a figure
 * without a way yet, which stands at the place at once. `vel_x` and `vel_z` are the level velocity of the body in
 * the same record (VivariumFigureView). The offset first decays by the frame, then takes up the move less the walk
 * `vel * dt` of a renewed record: a correction is drawn away smoothly, the walk is drawn at once.
 */
void figure_step_take(FigureStepWay& way, double x, double y, double z, double vel_x, double vel_z, double dt,
                      bool fresh);

/** The place the frame draws the mesh at: the place of the port plus the offset, into `x`, `y`, `z`. */
void figure_step_drawn(const FigureStepWay& way, double& x, double& y, double& z);

/**
 * The offset of the drawn mesh from the place the port gave last, into `x`, `y`, `z`: 0 once it has decayed.
 * The player camera adds it to its eye and its aim (godot_figure_scene.cpp).
 */
void figure_step_lag(const FigureStepWay& way, double& x, double& y, double& z);

/** The share of the open course a frame of `dt` seconds closes at `rate` per second: 1 - e^(-rate dt), 0 to 1. */
double figure_turn_closed(double dt, double rate);

}  // namespace ase::adp::godot
