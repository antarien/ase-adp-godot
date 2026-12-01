#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys of the real position on the real and the clock port
 * @description The host files its real position (the seconds since its start, sleep included) on the real port
 *              of ase-pl-flora every frame, and reads back on the real record of the clock port (object id
 *              GODOT_CLOCK_REAL_ID, beside the clock record) the position ase-time laid its clock to. One float carries a second exactly only up to 2^24 s, some 194 real days, and the walk
 *              of T.9 files positions far beyond (B1233): so the position travels as the whole real days and
 *              the seconds of that real day, as the seek target travels as day and hour. The host splits what
 *              it files and composes what it reads by the length of the real day the clock record carries.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp is included by more than a hundred own units of the avt
 *              build and takes no new line (header ratchet, operator decision 2026-11-21); these keys have one
 *              reader, the host resource manager, and are cut out by that purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.22.00022 [init]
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

#include <cstdint>

namespace ase::adp::godot {

constexpr uint32_t GODOT_CLOCK_ID = 0u;       // object id of the clock record on the clock port (FLORA_HOST_CLOCK_ID of ase-pl-flora)
constexpr uint32_t GODOT_CLOCK_REAL_ID = 1u;  // object id of the real record beside it on the clock port (FLRA_HOST_CLOCK_REAL_ID): the laid position and the day length, since one record carries at most HUB_CONST_HOST_VALUES_MAX values

constexpr const char* GODOT_KEY_REAL_S = "real_s";            // real request: the seconds of the real day of the host position, filed every frame (TIM_REQ_TIME_REAL_S)
constexpr const char* GODOT_KEY_REAL_DAY = "real_day";        // real request: the whole real days of the host position (TIM_REQ_TIME_REAL_DAY)
constexpr const char* GODOT_KEY_REAL_LAID = "real_laid_s";    // real record: seconds of the real day of the position ase-time last set its clock forward to (TIM_REAL_LAID_S)
constexpr const char* GODOT_KEY_REAL_LAID_DAY = "real_laid_day";  // real record: whole real days of that position, 0 with 0 seconds = never (TIM_REAL_LAID_DAY)
constexpr const char* GODOT_KEY_REAL_DAY_S = "real_day_s";    // real record: real seconds of the real day the host splits and composes a position by (TIM_CONST_REAL_SECONDS_PER_DAY)

}  // namespace ase::adp::godot
