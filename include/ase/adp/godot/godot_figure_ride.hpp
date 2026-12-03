#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE RIDE
 *
 * @file        godot_figure_ride.hpp
 * @brief       Shifts a point of the follow camera by the offset the followed figure is drawn with in this frame
 * @description The player camera files its eye and its aim from the same fixed step as the place of the body it
 *              follows. The frame draws the mesh of that body at the place of its port plus a decaying offset
 *              (godot_figure_step.hpp), so the camera rides the same offset: eye and aim are shifted by it and keep
 *              their distance to the drawn body in every frame, through a correction too (CAUSA_ASE_CAMERA, chain
 *              step 8). figure_step_ride is the shift without a Godot type and is what the camera test measures
 *              (tests/test_godot_figure_step.cpp); figure_way_ride applies it with the way kept on the node of the
 *              followed body (godot_figure_way.cpp) and is what aim_figure_camera calls (godot_figure_scene.cpp).
 *              The node type stands only as a declaration, so the camera test builds without a Godot process.
 *              No constant stands here, so the file carries the name of what it does.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-02
 * @modified    2026-12-02
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>

namespace godot {
class Node3D;
}  // namespace godot

namespace ase::adp::godot {

/**
 * Shifts the point `x`, `y`, `z`, filed from the same fixed step as the place the port gave last, by the offset of
 * the drawn mesh in `way`, so the point keeps its distance to the drawn body in this frame.
 */
void figure_step_ride(const FigureStepWay& way, double& x, double& y, double& z);

/**
 * figure_step_ride with the way kept on the node of `body`; the point stays where it is for a body without a way.
 * Read after figure_way_place of the same frame.
 */
void figure_way_ride(const ::godot::Node3D* body, double& x, double& y, double& z);

}  // namespace ase::adp::godot
