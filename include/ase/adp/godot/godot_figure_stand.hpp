#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE STAND
 *
 * @file        godot_figure_stand.hpp
 * @brief       Tells per flank whether the drawn node of the led figure moves or stands, with the port place beside it
 * @description The knockout suite counts the led figure standing only while x and z of its drawn node stay exactly
 *              equal from frame to frame (walk_knockout_test.gd _settle). This unit keeps the phase on the drawn
 *              node as meta and gives the line of a flank: the frames, seconds and drawn metres of the phase that
 *              ended, the step of this frame, the drawn place, and the place the port gave with the offset of the
 *              mesh behind it (godot_figure_way.hpp, register T0648). A move whose port place stayed is the drawn
 *              mesh alone; one whose port place changed came from the body.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-05
 * @modified    2026-12-05
 * @version     00.00.00.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/string.hpp>

#include <cstdint>

namespace ase::adp::godot {

/**
 * Advances the stand phase kept on `drawn` by a frame of `elapsed_s` seconds and returns the line of figure
 * `object_id` when the drawn node starts or ends moving in this frame (register T0304); an empty string otherwise.
 */
::godot::String figure_stand_take(::godot::Node3D* drawn, uint64_t object_id, double elapsed_s);

}  // namespace ase::adp::godot
