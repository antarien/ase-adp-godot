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
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <string>
#include <vector>

namespace ase::adp::godot {

/** A place set written as its changes. `before` is the text the view noted last: its place lines first, one per row,
 *  then the rest of that time; `lines` are the place lines now and `after` the text after them now. When the place
 *  lines changed, `notes` receives each line that went as `debug place gone part=...`, each line that came as it
 *  stands and `debug place end count=N came=A gone=G held=H`; held 0 is a whole set. The result says whether the
 *  text after the place lines changed. */
bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes);

}  // namespace ase::adp::godot
