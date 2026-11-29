#pragma once

/**
 * ASE GODOT ADAPTER - ONE FINGER POINT, ONE GROUND, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_stab_pure.hpp
 * @brief       Which ground a lower or raise acts on, callable by the host test
 * @description toUZ of m.html 383: a second stab at the same point digs the same hole deeper. The terrain pick takes
 *              the sample projected nearest with the heights after the last stab, so under the camera's low look a
 *              lowered sample slides down the screen and another one becomes nearest (run 20261124-163113-h3-pit: ten
 *              taps at 359,700 lowered z 20.38, 16.0, 20.12 and 18.62; register B0941). So the first lower or raise
 *              holds the ground it acted on, and a lower or raise at the same place - the same canvas point under the
 *              same camera, which VivariumHandBridge::stab compares with its Godot types - acts on that ground again,
 *              whatever the pick names. A lower or raise at another place acts on the picked ground and holds it; a
 *              tap of another verb keeps nothing and changes nothing.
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

namespace ase::adp::godot {

/** The ground the last lower or raise acted on. */
struct StabHold {
    bool stabbed = false;  // a lower or raise was tapped, and x, z name the ground it acted on
    float x = 0.0f;        // world metres east
    float z = 0.0f;        // world metres north
};

/**
 * A tap of a lower or raise (`lifts`) at the ground the pick named, `x`, `z`: at the place of the last one
 * (`same_place`) it acts on the held ground, written into `x`, `z`; elsewhere on the picked ground, which `hold`
 * then holds. A tap of another verb leaves `hold`, `x` and `z` as they are.
 */
void stab_hold(StabHold& hold, bool lifts, bool same_place, float& x, float& z);

}  // namespace ase::adp::godot
