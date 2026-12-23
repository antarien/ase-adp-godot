#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the height jump and the winter jump of the debug mode: their words and the
 *              record keys they read
 * @description All compile-time constants of the jump sub-type; NO runtime values - those belong in the views.
 *              Operator order of 2026-12-09 14:16 (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN section 12, row "Bilder"): the
 *              time lapse of the birch needs the picture points birch at about 0.8 m and birch at about 3 m, and the
 *              grown tree in winter. A HEIGHT JUMP names its picture point by word only (debug.jumps[].height),
 *              never in metres: the metres are ase-plant's protocol constants PLT_CONST_HGT_YOUNG_M and
 *              PLT_CONST_HGT_HALF_M, ase-pl-flora asks ase-phytomer the game hour of each per stand (register F1958)
 *              and files the answers on the forecast record (young_at_h, half_at_h: an absolute game hour, 0 already
 *              there, negative growing days lacked). The word turns into the key of the forecast record it reads, so
 *              the view keeps no code of its own for it. The patch record carries the height ase-phytomer measured
 *              (shoot_m), which the landing notes. A WINTER JUMP is a stage jump with winter set: once the stage
 *              stands, the clock goes through ase-calendar's date port to the first LUNBREX of GLACIX that the season
 *              records carry (season_start_lun), so the view holds no month of its own.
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
 *
 * ECS TYPES COMPLIANCE
 *
 * [ ] All constants defined (no magic numbers in code)
 * [ ] Every constant has inline comment (English, explains purpose)
 * [ ] NO enum class (only constexpr uint8_t for enumeration values)
 * [ ] Type aliases defined
 * [ ] InvalidEntityId = UINT32_MAX defined (if needed)
 * [ ] Abbreviations documented
 * [ ] NO structs (structs belong in Components)
 */

namespace ase::adp::godot {

/**
 * ABBREVIATIONS: lun = LUNBREX (month).
 */

// The words a height jump names its picture point by in debug.jumps[].height.
constexpr const char* GODOT_PICTURE_WORD_YOUNG = "young";  // debug.jumps[].height word: the young picture point, read under GODOT_KEY_YOUNG_AT_H
constexpr const char* GODOT_PICTURE_WORD_HALF = "half";    // debug.jumps[].height word: the half grown picture point, read under GODOT_KEY_HALF_AT_H

// The record keys the height jump reads (ase-pl-flora FLORA_HOST_KEY_YOUNG_AT_H, _HALF_AT_H, _SHOOT_M), repeated here
// because the adapter reads the ports and never links the plugin.
constexpr const char* GODOT_KEY_YOUNG_AT_H = "young_at_h";  // forecast record: game hour the stem reaches PLT_CONST_HGT_YOUNG_M, 0 already there, negative growing days lacked
constexpr const char* GODOT_KEY_HALF_AT_H = "half_at_h";    // forecast record: the same for PLT_CONST_HGT_HALF_M
constexpr const char* GODOT_KEY_SHOOT_M = "shoot_m";        // patch record: height of the shoot above its stem base, metres, as ase-phytomer measured it (PHY_HEIGHT)

}  // namespace ase::adp::godot
