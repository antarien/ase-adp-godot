/**
 * ASE GODOT ADAPTER - THE HEIGHT JUMP AND THE WINTER JUMP, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_jump_grow_pure.cpp
 * @brief       height_jump_step and winter_leg_step: the next write of a height jump and the target of a winter leg
 * @description See jump/godot_vivarium_jump_grow_pure.hpp (operator order 2026-12-09 14:16, register F1958). The game
 *              hours are ase-phytomer's answers on the forecast record, the months ase-calendar's season records; this
 *              part computes no growth and no calendar.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066, DSGN_046
 * @category    time/period/cycle
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @register    F1958
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/jump/godot_vivarium_jump_grow_pure.hpp>
#include <ase/adp/godot/jump/types.hpp>
#include <ase/kernel/kernel_types_port.hpp>
#include <ase/math/math.hpp>
#include <ase/utils/strops.hpp>

#include <cstdint>

namespace ase::adp::godot {

HeightJumpStep height_jump_step(const VivariumPictureView& picture, const char* key, bool dead, bool on_answer,
                                uint32_t hops, uint32_t max_hops) {
    HeightJumpStep step;
    // The answer by the key the word of the button names; an unknown key has no answer.
    const bool young = key != nullptr && ase::utils::str_equal(key, GODOT_KEY_YOUNG_AT_H, ase::kernel::HostKeyBytes);
    const bool half = key != nullptr && ase::utils::str_equal(key, GODOT_KEY_HALF_AT_H, ase::kernel::HostKeyBytes);
    step.keyed = young || half;
    step.due_h = young ? picture.young_at_h : (half ? picture.half_at_h : step.due_h);
    // A landing on the answered hour stands: ase-time judged the clock at or past it.
    if (on_answer || (step.keyed && step.due_h == 0.0)) {
        step.reached = true;
        return step;
    }
    if (dead) {
        step.dead = true;
        return step;
    }
    if (step.keyed && step.due_h > 0.0) {
        step.seek = true;
        return step;
    }
    if (step.keyed && step.due_h < 0.0) {
        step.short_of = true;
        return step;
    }
    // Not answered yet (NaN compares false above): one game day on, while hops are left.
    step.hop = hops < max_hops;
    return step;
}

WinterLegStep winter_leg_step(const VivariumClockView& clock) {
    WinterLegStep step;
    const double index = clock.season_glacix;
    const bool whole = index >= 0.0 &&
                       ase::math::floor(static_cast<float>(index)) == static_cast<float>(index);
    const bool indexed = whole && static_cast<uint64_t>(index) < static_cast<uint64_t>(clock.season_start_lun.size());
    step.known = clock.known && clock.date_known && clock.season_codes_known && clock.day_known &&
                 clock.seasons_known && indexed;
    if (!step.known) {
        return step;
    }
    step.standing = clock.season == clock.season_glacix;
    const double first_lun = clock.season_start_lun[static_cast<uint64_t>(index)];
    step.month = first_lun;
    step.year = first_lun > clock.month ? clock.year : clock.year + 1.0;
    return step;
}

}  // namespace ase::adp::godot
