#pragma once

/**
 * ASE GODOT ADAPTER - THE HEIGHT JUMP AND THE WINTER JUMP, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_jump_grow_pure.hpp
 * @brief       Where a height jump writes the clock next and where the winter leg of a stage jump lands, callable by
 *              the host test
 * @description Operator order of 2026-12-09 14:16 (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN section 12, row "Bilder"):
 *              the picture points birch at about 0.8 m and birch at about 3 m, and the grown tree in winter.
 *
 *              THE HEIGHT JUMP reads the game hour ase-phytomer answered for the picture height of the selected
 *              patch (young_at_h or half_at_h of the forecast record, by the key its word names): 0 says the stem
 *              stands there already, an hour above 0 is the absolute game hour the clock is written to, a negative
 *              one names the growing days the stem lacks to reach the height in its growth time, and NaN says the
 *              question is not answered yet. Without an answer the jump searches on one game day of ase-time at a
 *              time, up to debug.stage_hops times, as the stage jump does (B2372); a landing on the answered hour
 *              stands. A dead stand grows to no height. The view computes no growth.
 *
 *              THE WINTER LEG of a stage jump with winter set goes, once the stage stands, through ase-calendar's
 *              date port to the first TUMBRAE of the first LUNBREX of GLACIX the season records carry
 *              (season_start_lun at the index of GLACIX's code, as the HUD reads the seasons), in the running VECTUM
 *              while that month lies ahead of the clock's, else in the next one; the hour of the clock is kept. A
 *              clock that stands in GLACIX already lands there. The calendar's numbers are read, never the view's.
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

#include <ase/adp/godot/godot_host_clock_view.hpp>
#include <ase/adp/godot/jump/godot_host_picture_view.hpp>

#include <cstdint>

namespace ase::adp::godot {

/** What a height jump does next, at its ask or at a landing. */
struct HeightJumpStep {
    bool reached = false;  // the stem stands at the picture height: the answer says so, or the last write went to the answered hour
    bool seek = false;     // the clock is written to due_h, the absolute game hour ase-phytomer answered
    bool hop = false;      // the clock is written one game day ahead, and the answer is read again on the landing
    bool short_of = false; // the answer names growing days lacked: the stem does not reach the height in its growth time
    bool dead = false;     // the stand is dead and grows no more
    bool keyed = false;    // the key names one of the two picture points of the forecast record
    double due_h = 0.0;    // the answer as the forecast record carried it, NaN not answered yet; 0.0 when not keyed
};

/**
 * The step of a height jump on the patch of `picture`, its picture point named by the forecast key `key`
 * (GODOT_KEY_YOUNG_AT_H or GODOT_KEY_HALF_AT_H), the stand dead or not, `on_answer` true when the last write went to
 * the answered hour, after `hops` searches on, at most `max_hops`. An unknown key reads NaN.
 */
HeightJumpStep height_jump_step(const VivariumPictureView& picture, const char* key, bool dead, bool on_answer,
                                uint32_t hops, uint32_t max_hops);

/** Where the winter leg goes. */
struct WinterLegStep {
    bool known = false;     // the date, the season codes, the season of the day and the season records stand
    bool standing = false;  // the clock stands in GLACIX
    double year = 0.0;      // VECTUM of the target date
    double month = 0.0;     // LUNBREX of the target date: the first LUNBREX of GLACIX
};

/** The winter leg read from `clock`: known, standing, and the target VECTUM and LUNBREX when it goes. */
WinterLegStep winter_leg_step(const VivariumClockView& clock);

}  // namespace ase::adp::godot
