#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE SET AS ITS CHANGES
 *
 * @file        godot_vivarium_hud_place_set.hpp
 * @brief       A place set written as the lines that came and went since the set before
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1448: VivariumView::note_hud_places
 *              (godot_vivarium_hud_place.cpp) wrote the whole place set again at every change, and the figure's
 *              reach follows the walking figure (run 2026-12-01 16:19-16:22: 140 sets, 10477 lines, 10122 of them
 *              equal to the set before). place_change_notes names only what changed; place_set in
 *              vivarium_acceptance.py rebuilds every whole set from these lines.
 *              THE CAUSE BEHIND THE CHANGES (register F1488): the figure's reach and the tool rack are placed in whole
 *              pixels every frame and move a pixel a frame with the walking figure and the camera, so each frame
 *              still told a gone, a came and an end line (walk of 2026-12-02 09:55: 2176 figure, 638 toolrack, 2699
 *              end lines). The reader taps the centre of a told place, or at a covered centre a point of its inner
 *              half (figure_free_point): place_settle holds the told place while the inner half of it lies on the
 *              place as it stands, its size changed less than a quarter of the smaller size and it has not come to
 *              rest, and the end line names the frames held so as `drift=N`.
 *              A REST IS A SPAN, NOT A FRAME (register F1689): a place placed in whole pixels that creeps with the
 *              camera repeats its pixel for many frames between two steps, and a rest of one equal frame told every
 *              such pause as a gone, a came and an end line (window run 2026-12-03 09:38: 342 figure moves told, 462
 *              end lines in all). A place counts as at rest once it stood unchanged for kPlaceRestS seconds of the
 *              HUD clock.
 *              A PLACE OFF THE SURFACE IS NO PLACE (register F1720): the fire's card, the water marks, the figure's
 *              reach and the tool place are projected from the world every frame and follow the camera; in the
 *              window run of 2026-12-03 12:22 to 12:32 2058 of 2411 told watermark lines, 1358 of 1454 toolrack
 *              lines and 385 of 2060 figure lines lay wholly outside the window, each told as gone, came and end.
 *              place_on_surface lets the view make a line only for a place a tap can reach, so the set names a
 *              world place gone once when it leaves the drawn surface and came once when it enters it again.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The share of the smaller of the told and the present width and height a place's size may change by and still be
 *  held (F1720); where it may stand is bound by the inner half of the told place the reader taps (place_settle). */
inline constexpr int64_t kPlaceSettleShare = 4;

/** Seconds of the HUD clock a place stands unchanged until it counts as at rest and is told where it rests: longer
 *  than the pause between two pixel steps of a place creeping with the camera (window run 2026-12-03 09:38: 111 of
 *  341 pauses between figure tells lasted 1 s or more, 21 lasted 2 s or more), so a creep stays held within its
 *  bound and a place that stopped is told within this span (F1689). */
inline constexpr double kPlaceRestS = 2.0;

/** Whether a place (x, y, w, h) can be reached on the drawn surface (surface_x, surface_y, surface_w, surface_h),
 *  both in the same units (VivariumView::note_hud_places, F1720): a place with a size shares area with the surface,
 *  a place of no size has its point on it, edges included. A place wholly outside it gets no place line. */
bool place_on_surface(double surface_x, double surface_y, double surface_w, double surface_h, double x, double y,
                      double w, double h);

/** The place lines as the reader needs them (VivariumView::note_hud_places, F1488). `told` is the text the view
 *  noted last, `seen` the place lines of the frame before, joined with row ends, and `since` per row of `seen` the
 *  HUD clock at which that line was placed first; both receive this frame's lines as they were placed. `now` is the
 *  HUD clock of this frame. A line in `lines` whose place (part, index and key, the text before ` x=`) stands once in
 *  it and once in `told`, covers the inner half of the told place on both axes, changed its width and height by less
 *  than 1/kPlaceSettleShare of the smaller of the told and the present size, and has not stood unchanged for
 *  kPlaceRestS (still moving, or paused between two pixel steps) is replaced
 *  by the told line; a place that came to rest is told where it rests. Returns the lines held so. */
uint32_t place_settle(const std::string& told, std::string& seen, std::vector<double>& since, double now,
                      std::vector<std::string>& lines);

/** A place set written as its changes. `before` is the text the view noted last: its place lines first, one per row,
 *  then the rest of that time; `lines` are the place lines now and `after` the text after them now. When the place
 *  lines changed, `notes` receives each line that went as `debug place gone part=...`, each line that came as it
 *  stands and `debug place end count=N came=A gone=G held=H`; held 0 is a whole set. The result says whether the
 *  text after the place lines changed. */
bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes);

/** place_change_notes with the frames place_settle held a place since the end line before: `drift` above 0 closes
 *  the end line as ` drift=N` and starts again at 0 once that end line is told. */
bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes, uint32_t& drift);

}  // namespace ase::adp::godot
