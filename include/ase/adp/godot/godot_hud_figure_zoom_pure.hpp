#pragma once

/**
 * ASE GODOT ADAPTER - HUD FIGURE ZOOM, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_figure_zoom_pure.hpp
 * @brief       The pieces of the zoom rail around its knob and the fade of its metres, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 17b and 17d. The rail of cam.zoom is a pearl chain as the
 *              rails at 10 and 11 are: its line ends hud_figure_zoom_pearl_gap radii (half a diameter) before the
 *              knob and begins as far after it, no line runs through the knob, and the gap moves with it (Jan 27.11.
 *              19:29). figure_zoom_pieces names the two pieces; one whose end does not lie past its start is drawn
 *              nowhere. The metres beside the knob stand only while the slider moves and fade after it:
 *              figure_zoom_label_share is 1 for hud_figure_zoom_label_hold seconds after the last move and falls
 *              linearly to 0 over hud_figure_zoom_label_fade seconds (3 to 4 s, Jan 27.11. 19:29). The measures are
 *              SHA's; the units that draw hold Godot types, this file holds none, so ase-adp-godot-figswitch-test runs
 *              it without a Godot process.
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

namespace ase::adp::godot {

/** One piece of the rail's line, from `from` down to `to` in mockup units; drawn only where `to` lies past `from`. */
struct FigureZoomPiece {
    double from = 0.0;
    double to = 0.0;
};

/** The line above the knob and the line under it. */
struct FigureZoomPieces {
    FigureZoomPiece upper;
    FigureZoomPiece lower;
};

/**
 * The rail from `top` to `foot` around the knob at `knob_y` of `radius`: the ink of the upper piece ends `gap_radii`
 * radii before the knob's edge, the ink of the lower begins as far after it; neither leaves the rail. `cap` is how far
 * the stroke's round end reaches past a piece's end (half the line), so each piece ends that much earlier at the knob
 * (T03: no line pixel within half a diameter of it).
 */
FigureZoomPieces figure_zoom_pieces(double top, double foot, double knob_y, double radius, double gap_radii, double cap);

/**
 * The share of the metres' opacity `since` seconds after the slider last moved: 1 up to `hold`, falling linearly to 0
 * at `hold + fade`, 0 after it and before any move (a negative or not finite `since`).
 */
double figure_zoom_label_share(double since, double hold, double fade);

}  // namespace ase::adp::godot
