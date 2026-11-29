/**
 * ASE GODOT ADAPTER - ONE FINGER POINT, ONE GROUND, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_stab_pure.cpp
 * @brief       Which ground a lower or raise acts on
 * @description toUZ of m.html 383 and register B0941, see godot_vivarium_hud_stab_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B0941
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_stab_pure.hpp>

namespace ase::adp::godot {

void stab_hold(StabHold& hold, bool lifts, bool same_place, float& x, float& z) {
    if (!lifts) {
        return;
    }
    if (hold.stabbed && same_place) {
        x = hold.x;
        z = hold.z;
    }
    hold.stabbed = true;
    hold.x = x;
    hold.z = z;
}

}  // namespace ase::adp::godot
