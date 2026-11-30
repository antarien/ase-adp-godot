/**
 * ASE GODOT ADAPTER - HUD FIGURE ZOOM, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_figure_zoom_pure.cpp
 * @brief       The pieces of the zoom rail around its knob and the fade of its metres
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 17b and 17d, see godot_hud_figure_zoom_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-11-30
 * @version     00.00.02.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_figure_zoom_pure.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

FigureZoomPieces figure_zoom_pieces(double top, double foot, double knob_y, double radius, double gap_radii, double cap) {
    // the round end of the stroke reaches `cap` past the piece's end: the ink, not the axis, keeps the gap (B1130)
    const double reach = radius * (1.0 + gap_radii) + cap;
    FigureZoomPieces pieces;
    pieces.upper.from = top;
    pieces.upper.to = ase::math::min(foot, knob_y - reach);
    pieces.lower.from = ase::math::max(top, knob_y + reach);
    pieces.lower.to = foot;
    return pieces;
}

double figure_zoom_label_share(double since, double hold, double fade) {
    // a since that is no number or lies before the move (no move yet) shows nothing
    if (!(since >= 0.0) || !(since < hold + fade)) {
        return 0.0;
    }
    if (since <= hold) {
        return 1.0;
    }
    return ase::math::max(0.0, 1.0 - (since - hold) / fade);
}

}  // namespace ase::adp::godot
