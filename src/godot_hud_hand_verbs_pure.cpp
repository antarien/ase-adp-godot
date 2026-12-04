/**
 * ASE GODOT ADAPTER - THE VERBS OF THE HAND, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_hand_verbs_pure.cpp
 * @brief       hand_verb_angle: the angle of each verb chip on its arc above the hand, see godot_hud_hand_verbs_pure.hpp
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.10 point P-d.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_hand_verbs_pure.hpp>

namespace ase::adp::godot {

double hand_verb_angle(std::size_t count, std::size_t index, double two, double three) {
    if (count <= 1u) {
        return 0.0;
    }
    if (count == 2u) {
        return index == 0u ? -two : two;
    }
    return -three + static_cast<double>(index) * three;
}

}  // namespace ase::adp::godot
