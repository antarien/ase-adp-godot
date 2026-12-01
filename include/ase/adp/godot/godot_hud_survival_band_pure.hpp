#pragma once

/**
 * ASE GODOT ADAPTER - THE BAND OF A BODY VALUE FROM THE OWNER'S RECORDS, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_survival_band_pure.hpp
 * @brief       Which ends of a body value's band the comfort and danger records give, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11 (Bereiche je Wert, T0449): ase-metabolism derives per
 *              figure and value the comfort zone and the bad ends, ase-pl-survival lays the good ends on
 *              survival.comfort.v1 and the bad ends on survival.danger.v1. The rail CORPO draws each value against a
 *              band of four ends. Every end a record carries replaces the mockup's end of SHA; an end the record
 *              lacks (NaN) keeps the mockup's. Ends that together leave the order bad_low <= good_low <= good_high <=
 *              bad_high would lay the comfort zone over a bad range, so the whole band then stays the mockup's.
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

namespace ase::adp::godot {

/** The four ends of the band of one body value, in the value's own unit; NaN in a record is an end not carried. */
struct BandEnds {
    double bad_low = 0.0;    // under it the value is bad
    double good_low = 0.0;   // the comfort zone's low end
    double good_high = 0.0;  // the comfort zone's high end
    double bad_high = 0.0;   // over it the value is bad
};

/**
 * Lays every end `record` carries (not NaN) over `mockup` into `out`. When the four ends then leave the order
 * bad_low <= good_low <= good_high <= bad_high, `out` is `mockup` whole. Returns true only when all four ends came from
 * `record` and the order holds, which is when the bridge's gap of the band may close for this value.
 */
bool band_merge(const BandEnds& mockup, const BandEnds& record, BandEnds& out);

}  // namespace ase::adp::godot
