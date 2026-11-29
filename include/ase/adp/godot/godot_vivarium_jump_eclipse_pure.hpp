#pragma once

/**
 * ASE GODOT ADAPTER - THE LANDING OF AN ECLIPSE JUMP, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_jump_eclipse_pure.hpp
 * @brief       Whether an eclipse jump stands on its eclipse, searches on to ase-ephemeris' next prediction or ends,
 *              callable by the host test
 * @description D2256: the debug jump to an eclipse lands at the maximum ase-ephemeris predicted (usecase:101276 -
 *              predict the eclipses). A kind without an eclipse inside ase-ephemeris' horizon carries the end of the
 *              horizon, so a landing can find no eclipse standing. The landing reads three things from the sky port:
 *              whether an eclipse of the asked kinds stands (the first eclipse record, its kind between low and high),
 *              the prediction made at the new time (next_solar for a solar range, next_lunar above
 *              GODOT_ECLIPSE_SOLAR_MAX) and how often the jump already searched on. Without the eclipse standing and
 *              with a prediction ahead, the jump writes the clock there once more, up to debug.eclipse_hops times;
 *              otherwise it ends, noted as reached or as missed reason=no_eclipse
 *              (VivariumView::follow_debug in godot_vivarium_jump.cpp). The times stay ase-ephemeris'; this part
 *              computes no orbit.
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

#include <ase/adp/godot/godot_host_sky_view.hpp>
#include <ase/adp/godot/patch/types.hpp>

#include <cstdint>

namespace ase::adp::godot {

/** What the landing of an eclipse jump does next. */
struct EclipseJumpStep {
    bool standing = false;                 // an eclipse of the asked kinds stands in the snapshot
    bool search_on = false;                // the clock is written once more, to predicted_h ahead
    double predicted_h = GODOT_HOUR_NONE;  // ase-ephemeris' game hours to the next eclipse of the range, or none
};

/**
 * The step of an eclipse jump for kinds `low` to `high` after `hops` searches on, at most `max_hops`, read from `sky`:
 * standing when its first eclipse record lies in the range; search_on when none stands, `hops` is below `max_hops`
 * and the prediction of the range lies ahead.
 */
EclipseJumpStep eclipse_jump_step(const VivariumSkyView& sky, uint8_t low, uint8_t high, uint32_t hops,
                                  uint32_t max_hops);

}  // namespace ase::adp::godot
