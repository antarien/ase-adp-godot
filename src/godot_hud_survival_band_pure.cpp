/**
 * ASE GODOT ADAPTER - THE BAND OF A BODY VALUE FROM THE OWNER'S RECORDS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_survival_band_pure.cpp
 * @brief       Which ends of a body value's band the comfort and danger records give
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11, see godot_hud_survival_band_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_band_pure.hpp>

#include <cmath>

namespace ase::adp::godot {

bool band_merge(const BandEnds& mockup, const BandEnds& record, BandEnds& out) {
    out = mockup;
    bool whole = true;
    const double* const from[] = {&record.bad_low, &record.good_low, &record.good_high, &record.bad_high};
    double* const into[] = {&out.bad_low, &out.good_low, &out.good_high, &out.bad_high};
    for (int end = 0; end < 4; ++end) {
        if (std::isnan(*from[end])) {
            whole = false;
        } else {
            *into[end] = *from[end];
        }
    }
    if (!(out.bad_low <= out.good_low && out.good_low <= out.good_high && out.good_high <= out.bad_high)) {
        out = mockup;
        return false;
    }
    return whole;
}

}  // namespace ase::adp::godot
