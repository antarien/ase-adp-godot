#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI WARM, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_ui_warm_pure.hpp
 * @brief       How much of a waiting line one frame readies, and the clock a waiting layer's fades run on
 * @description Register entry P0777: a HUD line waiting on its fade and the hand while the inventory layer is not
 *              drawn ready their glyphs a budget per frame before they show. Measured 2026-12-01: on VM100 the
 *              arrive layer drew in 80924 usec in the frame its words faded in, every waiting line shaping its sample
 *              in the same frame; on hephaistos one sample shaped whole cost 21518 usec of the hand's warm step.
 *
 *              THE BUDGET. A holder starts each frame with SHA's --ase-hud-text-warm-glyphs units and spends one per
 *              character shaped and one per glyph rastered (UiTextBlock::warm, UiTextBlock::ready). A size the text
 *              server has not opened yet (the raster, or the outline at it) is opened by its first unit, a cost as
 *              large as a whole budget, so that unit stands alone in its frame: warm_take takes it only from a budget
 *              still whole and spends the rest; a frame that already readied other units ends there, and the open
 *              comes first in the next one.
 *
 *              THE HELD CLOCK. A layer whose lines wait on their fade shows none of them before all are ready: its
 *              clock stands at 0 while any line is unready and runs from the frame they all are, so the stagger of
 *              the fades stays whole and no line rasters in the frame it shows (TrailView, warm_held). A clock that
 *              runs backwards opened the layer anew.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0777
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

/** The held clock of one waiting layer across its frames (warm_held). */
struct WarmHold {
    double hold = 0.0;  // the layer's elapsed seconds in the last frame a line of it was unready
    double last = 0.0;  // the layer's elapsed seconds in the frame before
};

/**
 * The units of `left` waiting ones one step takes out of `budget`, taken from it: none while the budget is spent or
 * nothing waits; where `fresh` names a size the text server opens with the unit, one alone while `budget` still
 * equals the frame's whole budget `full`, else none, and either way the rest of the budget is spent; else as many
 * as both allow.
 */
int64_t warm_take(int64_t& budget, int64_t full, int64_t left, bool fresh);

/**
 * True where a block's one pass begins anew at `raster`: the pass readies `pass_raster` and has not ended at `raster`
 * (`done`). A block readying two rasters in turn begins anew at each and never ends (BagWindow::ready).
 */
bool warm_begins(int64_t pass_raster, int64_t done, int64_t raster);

/**
 * The seconds the fades of a waiting layer run on in this frame: 0 while `ready` is false, else the layer's
 * `elapsed` seconds since the frame its lines were all ready. An `elapsed` below the frame before begins the clock
 * anew, as the layer opened again.
 */
double warm_held(double elapsed, bool ready, WarmHold& state);

}  // namespace ase::adp::godot
