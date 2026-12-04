#pragma once

/**
 * ASE GODOT ADAPTER - THE VERBS OF THE HAND, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_hand_verbs_pure.hpp
 * @brief       At which angle each verb chip of the held thing stands on its arc above the hand, callable by the host
 *              test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.10 point P-d (verbs of the hand without overlap): HandMode::draw
 *              puts the verbs of the held thing on an arc of hud_hand_verb_distance above the hand, one verb at 0
 *              degrees, two at -hud_hand_verb_two_angle and +hud_hand_verb_two_angle, three at
 *              -hud_hand_verb_three_angle, 0 and +hud_hand_verb_three_angle. The angle is this function, so the host
 *              test pins the angles the hand draws with and measures the gap between two neighbouring chips from the
 *              SHA tokens.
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

#include <cstddef>

namespace ase::adp::godot {

/**
 * The angle in degrees of verb `index` of `count` verbs on the arc above the hand: 0 for one verb, -two and +two for
 * two, -three, 0 and +three for three; a fourth verb and every one after it goes on in steps of `three`.
 */
double hand_verb_angle(std::size_t count, std::size_t index, double two, double three);

}  // namespace ase::adp::godot
