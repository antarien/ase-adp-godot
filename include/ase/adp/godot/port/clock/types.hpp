#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys and codes of the clock, date, day, phase and season records
 * @description The clock, date, day, phase and season ports of ase-pl-flora, the pace and seek requests to ase-time and
 *              the SURA date line of the header (ARCH_ASE_CALENDAR 2.9.1): the documented contract of the ports
 *              (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3 point 1), repeated here because the adapter reads the ports and
 *              never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. These keys are read by the host's clock reader and the
 *              HUD parts that draw the hour, the day and the year.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-03
 * @modified    2026-12-03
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

#include <cstdint>

namespace ase::adp::godot {

/**
 * Host ports of ase-pl-flora - value keys of the clock and its requests (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3
 * point 1). The clock port carries one record.
 */
constexpr const char* GODOT_KEY_FACTOR = "factor";            // pace request: the multiple of ase-time's base pace the host's clock runs at, 0 = its default
constexpr const char* GODOT_KEY_GAME_HOUR = "game_hour";      // seek request: the absolute game hour (day x hours per day + hour) the host's clock moves to
constexpr const char* GODOT_KEY_AHEAD_H = "ahead_h";          // seek request: game hours ahead of the host's clock, ase-time lays the target from its own clock
constexpr const char* GODOT_KEY_DAY_HOUR = "day_hour";        // seek request: hour of the game day, ase-time lays its next occurrence from its own clock
constexpr const char* GODOT_KEY_SEQ = "seq";                  // seek and date request: number of the request, given by the host, only grows (TIM_CONST_SEEK_SEQ_MIN on)
constexpr const char* GODOT_KEY_SEEK_SEQ = "seek_seq";        // clock record: number of the request ase-time last judged (TIM_SEEK_SEQ), absent while no request was judged
constexpr const char* GODOT_KEY_SEEK_ORDER = "seek_order";    // clock record: ase-time's verdict on that request (TIM_SEEK_ORDER, GODOT_SEEK_ORDER_*)
constexpr const char* GODOT_KEY_SEEK_TARGET_DAY = "seek_target_day";  // clock record: whole game day of the target ase-time judged the request against, -1 = none or refused (TIM_SEEK_TARGET_DAY)
constexpr const char* GODOT_KEY_SEEK_TARGET_H = "seek_target_h";  // clock record: hour of that day, below TIM_CONST_HOURS_PER_DAY, -1 = none or refused (TIM_SEEK_TARGET_H); the absolute target is day · hours_per_day + hour
constexpr const char* GODOT_KEY_SEEK_SEQ_MIN = "seek_seq_min";  // seek bounds record: lowest request number, the first the host gives a jump (TIM_CONST_SEEK_SEQ_MIN)
constexpr const char* GODOT_KEY_SEEK_SEQ_MAX = "seek_seq_max";  // seek bounds record: largest request number a float slot holds exactly (TIM_CONST_SEEK_SEQ_MAX)
constexpr const char* GODOT_KEY_SEEK_ORDER_NONE = "seek_order_none";  // seek bounds record: verdict code of no request judged yet (TIM_CONST_SEEK_ORDER_NONE)
constexpr const char* GODOT_KEY_SEEK_ORDER_REFUSED = "seek_order_refused";  // seek bounds record: verdict code of a refused request, the largest code (TIM_CONST_SEEK_ORDER_REFUSED)
constexpr double GODOT_SEEK_FORM_NONE = -1.0;                 // a seek form the request does not use (FLORA_SEEK_FORM_NONE)
constexpr int GODOT_SEEK_ORDER_AHEAD = 1;                     // verdict: the clock was set to the target in one write (TIME_SEEK_ORDER_AHEAD)
constexpr int GODOT_SEEK_ORDER_AT = 2;                        // verdict: the clock already stood at the target (TIME_SEEK_ORDER_AT)
constexpr int GODOT_SEEK_ORDER_BEHIND = 3;                    // verdict: the target lies behind the clock, which only runs forward (TIME_SEEK_ORDER_BEHIND)
constexpr const char* GODOT_KEY_ELAPSED = "elapsed_s";        // clock record: game time, seconds (TIM_ELAPSED_GAME)
constexpr const char* GODOT_KEY_DAY = "day";                  // clock record: game day (TIM_DAY_COUNT)
constexpr const char* GODOT_KEY_HOUR = "hour";                // clock record: hour of the game day (TIM_CURRENT_HOUR)
constexpr const char* GODOT_KEY_PERIOD = "period";            // clock record: code of the day period (TIM_DAY_PERIOD, TIM_CONST_DAY_PERIOD_ASO..NOX)
constexpr const char* GODOT_KEY_SHOOT = "shoot_s";            // clock record: game seconds up to which ase-phytomer's growth clock ran its cycles (PHY_CLK_LAST_S), absent until that clock is ready
constexpr const char* GODOT_KEY_HOURS_PER_DAY = "hours_per_day";       // clock record: hours of a game day, ase-time's TIM_CONST_HOURS_PER_DAY
constexpr const char* GODOT_KEY_SECONDS_PER_HOUR = "seconds_per_hour"; // clock record: game seconds of a game hour, ase-time's TIM_CONST_SECONDS_PER_HOUR
constexpr const char* GODOT_KEY_YEAR = "year";                // date record: SURA VECTUM, the year of the age (CAL_YEAR)
constexpr const char* GODOT_KEY_EPOCH = "epoch";              // date record: SURA AETRIX, the epoch (CAL_EPOCH)
constexpr const char* GODOT_KEY_CYCLE = "cycle";              // date record: SURA CYCLUM, the cycle (CAL_CYCLE)
constexpr const char* GODOT_KEY_MONTH = "month";              // date record: SURA LUNBREX, the month, from 1 (CAL_MONTH)
constexpr const char* GODOT_KEY_MONTH_DAY = "month_day";      // date record: SURA TUMBRAE, the day of the month, from 1 (CAL_DAY)
constexpr const char* GODOT_KEY_DAYS_PER_MONTH = "days_per_month";    // date record: TUMBRAE of a LUNBREX, ase-calendar's CAL_CONST_DAYS_PER_MONTH
constexpr const char* GODOT_KEY_MONTHS_PER_YEAR = "months_per_year";  // date record: LUNBREX of a VECTUM, ase-calendar's CAL_CONST_MONTHS_PER_YEAR
constexpr const char* GODOT_KEY_SEASON_GLACIX = "season_glacix";        // date record: code of GLACIX, winter (CAL_CONST_SEASON_GLACIX)
constexpr const char* GODOT_KEY_SEASON_SALTATRIX = "season_saltatrix";  // date record: code of SALTATRIX, spring (CAL_CONST_SEASON_SALTATRIX)
constexpr const char* GODOT_KEY_SEASON_IGNIX = "season_ignix";          // date record: code of IGNIX, summer (CAL_CONST_SEASON_IGNIX)
constexpr const char* GODOT_KEY_SEASON_HALITRIX = "season_halitrix";    // date record: code of HALITRIX, autumn (CAL_CONST_SEASON_HALITRIX)
constexpr const char* GODOT_KEY_SUNRISE_H = "sunrise_h";      // day record (N0460): the hour the sun rises this day (ase-calendar, ase-ephemeris)
constexpr const char* GODOT_KEY_SUNSET_H = "sunset_h";        // day record (N0460): the hour the sun sets this day (ase-calendar, ase-ephemeris)
constexpr const char* GODOT_KEY_DAYLIGHT_H = "daylight_h";    // day record (N0460): the hours of daylight this day (CAL_DAYLIGHT_DURATION)
constexpr const char* GODOT_KEY_SEASON = "season";            // day and season record (N0460): the season, CAL_CONST_SEASON_GLACIX .. HALITRIX (CAL_SEASON)
constexpr const char* GODOT_KEY_DAY_SHARE = "day_share";      // day record (N0460): the clock's share of the day, 0 to 1 (TIM_DAY_PROGRESS)
constexpr const char* GODOT_KEY_SUNRISE_SHARE = "sunrise_share";  // day record (N0460): the share of the day the sun rises at, 0 to 1
constexpr const char* GODOT_KEY_SUNSET_SHARE = "sunset_share";    // day record (N0460): the share of the day the sun sets at, 0 to 1
constexpr const char* GODOT_KEY_YEAR_SHARE = "year_share";    // day record (N0460): today's share of the year, 0 to 1 (ase-calendar)
constexpr const char* GODOT_KEY_LUN_SHARE = "lun_share";      // day record (B0280): the share of the year a whole LUNBREX fills, ase-calendar's CAL_LUN_SHARE; the last LUNBREX is shorter, so LUN m starts at (m - 1) times it
constexpr const char* GODOT_KEY_START_H = "start_h";          // phase record (N0460): the hour the phase begins, 0 for ASO, else TIM_CONST_PERIOD_BND_*
constexpr const char* GODOT_KEY_START_SHARE = "start_share";  // phase record (N0460): the share of the day the phase begins at, 0 to 1
constexpr const char* GODOT_KEY_START_LUN = "start_lun";      // season record (N0460): the first LUN of the season (CAL_CONST_SEASON_*_START)
constexpr const char* GODOT_KEY_LIGHT_H = "light_h";          // season record (N0460): the hours of light of the season (CAL_CONST_SSN_DAYLIGHT_*)
constexpr uint32_t GODOT_YEAR_SEASONS = 4u;                  // records the season port carries, one per season CAL_CONST_SEASON_GLACIX .. HALITRIX

/**
 * The SURA date line in the header (ARCH_ASE_CALENDAR 2.9.1): "<PERIOD> VECTUM.AETRIX.CYCLUM.LUNBREX.
 * TUMBRAE.HORAX". The period names are the short names the engine header prints for TIM_DAY_PERIOD
 * (clients/ase-client-web/src/shared/hooks/useHeaderData.ts, DAY_PERIODS); the codes are those of
 * ase-time (hub constants TIM_CONST_DAY_PERIOD_ASO = 0 to TIM_CONST_DAY_PERIOD_NOX = 5).
 */
constexpr const char* GODOT_PERIOD_ASO = "ASO";               // day period code 0, night and hunt
constexpr const char* GODOT_PERIOD_VEL = "VEL";               // day period code 1, dawn transition
constexpr const char* GODOT_PERIOD_RAL = "RAL";               // day period code 2, day and activity
constexpr const char* GODOT_PERIOD_CRE = "CRE";               // day period code 3, dusk transition
constexpr const char* GODOT_PERIOD_PEX = "PEX";               // day period code 4, evening and rest
constexpr const char* GODOT_PERIOD_NOX = "NOX";               // day period code 5, midnight transition
constexpr int GODOT_PERIOD_FIRST = 0;                         // code of ASO, the first period (TIM_CONST_DAY_PERIOD_ASO)
constexpr int GODOT_PERIOD_LAST = 5;                          // code of NOX, the last period (TIM_CONST_DAY_PERIOD_NOX)
constexpr uint32_t GODOT_DAY_PHASES = static_cast<uint32_t>(GODOT_PERIOD_LAST - GODOT_PERIOD_FIRST + 1);  // records the phase port carries, one per period
constexpr const char* GODOT_SURA_PERIOD_GAP = " ";            // between the period name and the SURA number
constexpr const char* GODOT_SURA_PART_GAP = ".";              // between two parts of the SURA number

}  // namespace ase::adp::godot
