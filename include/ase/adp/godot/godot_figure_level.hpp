#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE LEVEL
 *
 * @file        godot_figure_level.hpp
 * @brief       Marks, chooses and shows the detail levels of a figure file and stands the file on its soles
 * @description The figure file carries four detail levels in the names of its meshes (villager_body_lod<k>_<part>).
 *              This unit marks every mesh with its level once when a figure node is built, measures the hull of
 *              the meshes of level 0 on the way, chooses the level a frame draws from the figure's share of the
 *              frame height against the three bands of the body port, and shows only the meshes of that level.
 *              The lower edge of the hull is where the soles stand: the file is moved down by it, so the soles
 *              lie in the origin of the figure's node, the foot point ase-physics stands the walking body on
 *              (PLAN_ASE_VIVARIUM_PHASE_11_TERR P.2). A translation of the model geometry, never a lift of the
 *              figure: the place of the body stays the place of the port.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-30
 * @modified    2026-12-03
 * @version     00.00.27.00029 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_figure_view.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/**
 * Marks every mesh below `model` with the detail level its own name or the nearest named ancestor carries and
 * widens [bottom, top] by the meshes of level 0, in the frame of the figure's node: the model's own transform is
 * part of it, so a call after the model was turned measures the turned file.
 */
void figure_mark_levels(::godot::Node* model, double& bottom, double& top);

/**
 * Moves `model` down by `bottom`, the lower edge of its level-0 meshes measured by figure_mark_levels, so its soles
 * lie in the origin of the figure's node. No-op for a model that is no Node3D.
 */
void figure_stand_on_soles(::godot::Node* model, double bottom);

/** Shows the meshes of `level` below `node` and hides the other levels; a mesh without a level stays as it is. */
void figure_show_level(::godot::Node* node, int32_t level);

/**
 * The detail level of a figure of `height` metres seen by `eye` from `distance` metres: its share of the frame
 * height against the three bands of the port (the mockup's pickLod). Level 0 without an eye.
 */
int32_t figure_level_for(const ::godot::Camera3D* eye, double height, double distance, const VivariumFigureView& figure);

/**
 * Chooses and shows the detail level of every figure node of `scene` (register F1712): the camera of the scene as it
 * stands in this frame sees the body as it is drawn in this frame, from its eye to the node's place lifted by
 * `look_lift`. Called after the camera was aimed, so a step of the port ahead of the drawn body never moves the
 * level. The node notes the level it draws (kFigureMetaLevelDrawn) for the view's level line. No-op while the
 * scene stands no figure.
 */
void figure_draw_levels(::godot::Node3D* scene, const std::vector<VivariumFigureView>& figures, double look_lift);

}  // namespace ase::adp::godot
