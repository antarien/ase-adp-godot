/**
 * ASE GODOT ADAPTER - THE LANDING OF AN ECLIPSE JUMP, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_jump_eclipse_pure.cpp
 * @brief       eclipse_jump_step: standing, search on or end of an eclipse jump, read from the sky port
 * @description See godot_vivarium_jump_eclipse_pure.hpp (D2256). The prediction of the range is ase-ephemeris'
 *              (EphemerisEclNextSystem, next_solar and next_lunar of the sky port); a snapshot without the record
 *              names no hour, and the jump then ends where it landed.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    time/period/cycle
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_jump_eclipse_pure.hpp>

namespace ase::adp::godot {

EclipseJumpStep eclipse_jump_step(const VivariumSkyView& sky, uint8_t low, uint8_t high, uint32_t hops,
                                  uint32_t max_hops) {
    EclipseJumpStep step;
    const VivariumEclipseView& eclipse = sky.eclipse[0];
    step.standing = sky.known && sky.eclipses > 0u && eclipse.kind >= static_cast<double>(low) &&
                    eclipse.kind <= static_cast<double>(high);
    if (sky.known && sky.eclipse_nexts > 0u) {
        const bool solar = high <= GODOT_ECLIPSE_SOLAR_MAX;
        step.predicted_h = solar ? sky.eclipse_next[0].next_solar : sky.eclipse_next[0].next_lunar;
    }
    step.search_on = !step.standing && hops < max_hops && step.predicted_h > 0.0;
    return step;
}

}  // namespace ase::adp::godot
