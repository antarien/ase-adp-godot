/**
 * ASE GODOT ADAPTER - HUD UI WARM, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_ui_warm_pure.cpp
 * @brief       How much of a waiting line one frame readies, and the clock a waiting layer's fades run on
 * @description Register entry P0777, see godot_hud_ui_warm_pure.hpp.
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

#include <ase/adp/godot/godot_hud_ui_warm_pure.hpp>

namespace ase::adp::godot {

int64_t warm_take(int64_t& budget, int64_t full, int64_t left, bool fresh) {
    if (budget <= 0 || left <= 0) {
        return 0;
    }
    if (fresh) {
        // opening a size costs a frame's whole budget: the unit that opens it is the frame's only one; a frame that
        // already readied other units ends here, and the open is the first unit of the next
        const int64_t take = budget < full ? 0 : 1;
        budget = 0;
        return take;
    }
    const int64_t take = left < budget ? left : budget;
    budget -= take;
    return take;
}

bool warm_begins(int64_t pass_raster, int64_t done, int64_t raster) {
    return done != raster && pass_raster != raster;  // ended at this raster, or readying it already: never anew
}

double warm_held(double elapsed, bool ready, WarmHold& state) {
    if (elapsed < state.last) {
        state.hold = 0.0;  // the layer opened anew: its clock began again
    }
    state.last = elapsed;
    if (!ready) {
        state.hold = elapsed;
        return 0.0;
    }
    return elapsed > state.hold ? elapsed - state.hold : 0.0;
}

}  // namespace ase::adp::godot
