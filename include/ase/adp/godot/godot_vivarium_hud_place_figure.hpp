#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE FIGURE AND THE WORLD-ANCHORED MARKS
 *
 * @file        godot_vivarium_hud_place_figure.hpp
 * @brief       The place lines of the figure's controls and of the marks the world anchors, cut at the drawn surface
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07-G and PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 T10:
 *              VivariumView::note_hud_places (godot_vivarium_hud_place.cpp) names every place the window acceptance
 *              taps; the figure's controls (cam_mode, stick, orbit, zoom with its ends and pearl chain, figure, soul),
 *              the rest pictogram over the resting figure and the world-anchored marks (firecard, watermark) stand in
 *              this unit, since they read the figure's controls and the camera's projection and write only `lines`.
 *              THE CUT AT THE SURFACE (register F1720, PLAN_ASE_VIVARIUM_PHASE_13_LOG): the marks, the figure's reach
 *              and the rest pictogram are projected from the world every frame and follow the camera; in the window
 *              run of 2026-12-03 12:22 to 12:32 2058 of 2411 told watermark lines and 385 of 2060 figure lines lay
 *              wholly outside the window, each told as gone, came and end. A world-anchored place wholly outside the
 *              drawn surface is reached by no tap and shown in no picture: it gets no line (place_on_surface).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose.hpp>
#include <ase/adp/godot/godot_vivarium_figure_controls.hpp>

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** Appends to `lines` the place lines of `figure` and of the world-anchored marks of `hud` under `frame`:
 *  `firecard index=<n>` and `watermark index=<n>`, `cam_mode`, `stick` and `orbit` while `figure_view_shown`, `zoom`,
 *  `zoomends` and the zoom rail's `chainline`/`chainbead key=zoom_<n>` while the camera is drawn, `figure index=<led>`,
 *  `soul index=<led> key=self|ai` and `rest`. A firecard, a watermark, the figure's reach or the rest pictogram wholly
 *  outside `surface` (the drawn surface in the units of `frame`) adds no line; a part that does not stand adds none. */
void figure_place_lines(const VivariumHud& hud, const VivariumFigureControls& figure, bool figure_view_shown,
                        const ::godot::Rect2& surface, const ::godot::Transform2D& frame,
                        std::vector<std::string>& lines);

}  // namespace ase::adp::godot
