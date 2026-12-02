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
 *              end lines). The reader taps the middle of a told place: place_settle holds the told place while the
 *              place moves less than a quarter of its own size from it and has not come to rest, and the end line
 *              names the frames held so as `drift=N`.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The share of a place's own width and height it may move from the told place and still be held: its middle then
 *  stays inside the place the reader taps. */
inline constexpr int64_t kPlaceSettleShare = 4;

/** The place lines as the reader needs them (VivariumView::note_hud_places, F1488). `told` is the text the view
 *  noted last, `seen` the place lines of the frame before, joined with row ends; it receives this frame's lines as
 *  they were placed. A line in `lines` whose place (part, index and key, the text before ` x=`) stands once in it
 *  and once in `told`, moved less than 1/kPlaceSettleShare of its width and height from the told place (size alike)
 *  and differs from the line of the frame before (still moving) is replaced by the told line; a place that came to
 *  rest is told where it rests. Returns the lines held so. */
uint32_t place_settle(const std::string& told, std::string& seen, std::vector<std::string>& lines);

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
