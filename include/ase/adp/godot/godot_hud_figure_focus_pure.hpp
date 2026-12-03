#pragma once

/**
 * ASE GODOT ADAPTER - HUD FIGURE FOCUS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_figure_focus_pure.hpp
 * @brief       Whether the reach square of the seat's figure meets the frame, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1827. FigureFocus lays the reach of the figure wherever the
 *              anchor projects its foot and head, also far beside the frame: in the VM100 window run 20261203-095330
 *              its square stood at x 38384 to 3990885 while the frame is hud_frame_width wide. A square no finger can
 *              reach is no place to tap; told as one, it moved with every step of the figure, and the place set wrote
 *              a gone, a came and an end line each time (243 of 515 debug place lines). figure_reach_meets_frame
 *              decides whether the square shares a point with the frame; FigureFocus::reach_place names it only then.
 *              The units that draw hold Godot types, this file holds none, so ase-adp-godot-figswitch-test runs it
 *              without a Godot process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @register    B1827
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/** True when the square from (`left`, `top`) with edge `side` shares a point with the frame from (0, 0) of
 *  `frame_w` by `frame_h`, all in mockup units; false for a square of no edge or a value that is no number. */
[[nodiscard]] bool figure_reach_meets_frame(double left, double top, double side, double frame_w, double frame_h);

}  // namespace ase::adp::godot
