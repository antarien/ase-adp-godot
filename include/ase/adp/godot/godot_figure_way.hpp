#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE WAY
 *
 * @file        godot_figure_way.hpp
 * @brief       Keeps the way of a figure as meta on its node and gives the place a frame draws the body at
 * @description The interpolation between the two fixed states around the draw time and the offset of the drawn
 *              place from the newest state are computed without a Godot type (godot_figure_step.hpp). The figure
 *              scene builds and places the nodes and holds no state of its own across frames, so the way stands on
 *              the body node, as its other measures do (godot_figure_node.hpp): one meta value carries the six
 *              numbers of FigureStepWay. A body that leaves the scene takes its way with it, and a new body starts
 *              without one. The player camera lays the offset of the drawn place on its eye and its aim through
 *              figure_way_ride (godot_figure_ride.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.28.00034 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace ase::adp::godot {

/**
 * The place a frame draws `body` at: the interpolation of `ring`, the last fixed states of its figure as the
 * hand-over carried them, at the draw time `draw_s` of the draw clock (PLAN_ASE_TICK T.5). A ring without a state,
 * a host that files no Kinetic time, draws the body at `place`, the newest place of the port. Lays the way on the
 * node of `body`.
 */
::godot::Vector3 figure_way_place(::godot::Node3D* body, const FigureStepRing& ring, double draw_s,
                                  const ::godot::Vector3& place);

/**
 * The way kept on the node of `body`, as the stand line of the led figure reads it (register T0648): the level place
 * the port gave last (`to_x`, `to_z`) and the level offset of the drawn mesh behind it (`off_x`, `off_z`). False for
 * a body that holds no way yet; the outputs then stay as they were.
 */
bool figure_way_of(const ::godot::Node3D* body, double& to_x, double& to_z, double& off_x, double& off_z);

}  // namespace ase::adp::godot
