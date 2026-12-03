/**
 * ASE GODOT ADAPTER - HUD FIGURE FOCUS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_figure_focus_pure.cpp
 * @brief       Whether the reach square of the seat's figure meets the frame
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1827: figure_reach_meets_frame of
 *              godot_hud_figure_focus_pure.hpp. A square beside the frame is no place a finger reaches, so
 *              FigureFocus::reach_place does not tell it to the place set.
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

#include <ase/adp/godot/godot_hud_figure_focus_pure.hpp>

namespace ase::adp::godot {

bool figure_reach_meets_frame(double left, double top, double side, double frame_w, double frame_h) {
    // every compare is written so a value that is no number answers false: such a square is no place either
    if (!(side > 0.0) || !(frame_w > 0.0) || !(frame_h > 0.0)) {
        return false;
    }
    const bool across = left <= frame_w && left + side >= 0.0;
    const bool down = top <= frame_h && top + side >= 0.0;
    return across && down;
}

}  // namespace ase::adp::godot
