#pragma once
/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the tab layers of the debug console and the numbers of the RSM table
 * @description All compile-time constants of the rsm sub-type; NO runtime values - those belong in the views.
 *              The three tab layers of the debug console at the foot (SYSTEM with the tabs, the RSM table with its
 *              four rings, STATUS with the four status lines), the two contents of the bottom band (the inventory
 *              slots or the activity bars) and how long the bars hold it, the range of the action codes (BDI_CONST_ACTION_*, an entry's skill_id) and of the phases
 *              of a learning entry of avatar.skill.v1,
 *              and the numbers of the clock format of the prototype (CountdownTimerFormater.format: HH:MM:SS).
 *              Read by the debug layer (godot_hud_debug_layer.cpp), the table (godot_hud_debug_rsm.cpp and
 *              godot_hud_debug_rsm_draw.cpp), the HUD that holds the choice of the view (godot_hud_compose.cpp) and the
 *              activity bars of the game HUD (godot_hud_activity_bars.cpp and godot_hud_activity_bars_draw.cpp, B5) and
 *              its two skill rings DCD and ACD (godot_hud_skill_rings_draw.cpp, B5).
 *
 *              WHY A TYPES HEADER OF ITS OWN: hud/types.hpp is included by more than a hundred own units of the avt
 *              build and takes no new line (header ratchet, operator decision 2026-11-21); these constants have four
 *              readers, so a change to one compiles those units again, never every unit that draws.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-01
 * @version     00.00.04.00009 [refine]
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
 * ABBREVIATIONS: RSM = the table of the timers of a learning entry; SES = session seconds; ACD = fluctuation_current;
 * TUC = time under condition, seconds; DCD = remaining grace seconds; QNT = seconds left in the running time slice;
 * TUL = time until the lock lifts; QUE = the fill of the queue; LCK = lock seconds; EXP = dgEXP.
 */

/**
 * The tab layers of the debug console at the foot, in the order of texts.hud.debug_views: the open drawer shows
 * exactly one of them, nothing of the console stands over the scene.
 */
constexpr uint32_t GODOT_HUD_DEBUG_VIEW_SYSTEM = 0u;   // the controls: the tabs TEMPO, SALTO, DATA, RELEVO
constexpr uint32_t GODOT_HUD_DEBUG_VIEW_RSM = 1u;      // the timer table of the learning entries, always shown, no ring
constexpr uint32_t GODOT_HUD_DEBUG_VIEW_STATUS = 2u;   // the four status lines: build, clock, patch, salt
constexpr uint32_t GODOT_HUD_DEBUG_VIEWS = 3u;         // tab layers of the console

/**
 * The learning entries of avatar.skill.v1 the table shows.
 */
constexpr uint32_t GODOT_RSM_PHASES = 5u;              // phases of an entry, 0 to 4: the words texts.hud.debug_rsm.phase.<n>
constexpr uint32_t GODOT_RSM_ACTION_FIRST = 150u;      // the first action code an entry carries as skill_id: BDI_CONST_ACTION_MOVE_TO; the words texts.hud.debug_rsm.act.<code>
constexpr uint32_t GODOT_RSM_ACTION_LAST = 171u;       // the last action code: BDI_CONST_ACTION_HEAP; a code of the span no BDI_CONST_ACTION_* carries has no word
constexpr uint32_t GODOT_RSM_VALUE_ROWS = 18u;         // rows of a column of numbers: SES ACD TUC DCD QNT TUL, QUE LCK EXP PRG VEL MSR VOL, TUC LEFT TUL GAIN SLC GAIN SLC BEST EVT
constexpr uint32_t GODOT_RSM_RULE_FIRST = 13u;         // the value row of the first cell under the divider: TUC LEFT (PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z4)
constexpr uint32_t GODOT_RSM_RULE_ROWS = 5u;           // cells of a column under the divider: TUC LEFT TUL GAIN SLC GAIN SLC BEST EVT (Z4)
constexpr uint32_t GODOT_RSM_COLUMN_ROWS = 11u;        // cells of a drawn column: the six of the prototype grid above the divider, the five of Z4 under it
constexpr int32_t GODOT_RSM_RATE_DECIMALS = 2;         // places after the point of the VEL row: the smoothed rate of experience is a fraction per second
constexpr uint32_t GODOT_RSM_ROWS_ABOVE_RULE = 6u;     // the rows above the divider: SES ACD TUC DCD QNT TUL
constexpr uint32_t GODOT_RSM_GRID_ROWS = 6u;           // cells of a column of the prototype grid: SES ACD TUC DCD QNT TUL, the first six value rows
constexpr uint32_t GODOT_RSM_RED_PHASE = 0u;           // the phase word index whose SES cell is drawn red: texts.hud.debug_rsm.phase.0, the value HUB_SKL_RSM_PHASE carries while the entry learns

/**
 * The clock of the prototype: CountdownTimerFormater.format, seconds as HH:MM:SS.
 */
constexpr uint32_t GODOT_RSM_SECONDS_PER_MINUTE = 60u; // seconds of a minute
constexpr uint32_t GODOT_RSM_MINUTES_PER_HOUR = 60u;   // minutes of an hour
constexpr double GODOT_RSM_PERCENT = 100.0;            // PRG of the server (0 to 100) as the share of 0 to 1 the per cent row takes

/**
 * The activity bars of the game HUD (MIG_ASE_SKILL_RSM B5): one bar per time slice of avatar.skill.bar.v1.
 */
constexpr uint32_t GODOT_RSM_BARS_MAX = 20u;             // bars at most, as the prototype's twenty: the twenty youngest slices
constexpr uint32_t GODOT_RSM_ACTION_NONE = UINT32_MAX;   // no action: nothing is lit, a bar of no known action
constexpr const char* GODOT_RSM_ACT_BARS = "skill_bars"; // the act a touch on the bars names: it lights their action while held and asks the world nothing

/**
 * The bottom band: it shows the inventory (bag, holsters, hand) or the activity bars on its whole width, by what the
 * player does (operator order 2026-11-25): skilling shows the bars, the inventory in use shows the slots.
 */
constexpr uint32_t GODOT_RSM_BAND_SLOTS = 0u;             // the band shows the inventory row and the small strip of bars right of the hand
constexpr uint32_t GODOT_RSM_BAND_BARS = 1u;              // the band shows the bars on its whole width, the inventory row stands hidden
constexpr double GODOT_RSM_BAND_HOLD_SECONDS = 10.0;      // wall seconds the bars hold the band after their last change, then the slots return
constexpr const char* GODOT_RSM_ACT_BAND = "skill_band";  // the act of the band switch: it turns the band to the other content and holds it there

/**
 * The skill rings of the game HUD (MIG_ASE_SKILL_RSM B5, operator order 2026-11-25): the two wheels of the prototype,
 * the remaining time of the learning entries, in the free corner right of the sky arc.
 */
constexpr uint32_t GODOT_RSM_RING_DCD = 0u;               // the upper ring: the largest share of the grace left, texts.hud.skill_ring.dcd
constexpr uint32_t GODOT_RSM_RING_ACD = 1u;               // the lower ring: the largest share of the fluctuation, texts.hud.skill_ring.acd
constexpr uint32_t GODOT_RSM_RINGS = 2u;                  // rings of the game HUD, as the prototype's two wheels
constexpr const char* GODOT_RSM_ACT_RING = "skill_ring";  // the act a touch on a ring or its word names: the ring's hint stands over the hand (PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.2)
constexpr const char* GODOT_RSM_RING_HINT_DCD = "skill_ring.dcd_hint";  // texts.hud key of the upper ring's hint: what the grace means to the player
constexpr const char* GODOT_RSM_RING_HINT_ACD = "skill_ring.acd_hint";  // texts.hud key of the lower ring's hint: what the fluctuation means to the player
constexpr const char* GODOT_RSM_RING_HINT_COLOUR = "DOMAIN_TIME";       // SHA colour token the hint stands in, as the rings' time domain

// THE LOOK OF THE BARS AND RINGS (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5): two canvas_item shaders of SHA, staged by
// avt-stage into res://shaders/sha/; each part lays its triangles on a UiShade with its material.
constexpr const char* GODOT_RSM_BAR_SHADER_FILE = "res://shaders/sha/hud_rsm_bar.gdshader";    // the bars' column of energy
constexpr const char* GODOT_RSM_RING_SHADER_FILE = "res://shaders/sha/hud_rsm_ring.gdshader";  // the rings' conical arc
constexpr uint32_t GODOT_RSM_BAR_CORNERS = 4u;            // corners of one bar's quad: foot left, foot right, top right, top left
constexpr uint32_t GODOT_RSM_QUAD_INDICES = 6u;           // indices of one quad as two triangles
constexpr float GODOT_RSM_RING_TRACK_UV = 2.0f;           // UV.x of every track corner: beyond the arc's 0 to 1, no gradient and no glow

// THE NOTICE LANE (PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3, step 6): one notice per new event row of HUB_SKL_RSM_EVT, its
// kind the SKL_RSM_EVENT_* of ase-skill, its words texts.hud.rsm_notice.<kind>.
constexpr uint32_t GODOT_RSM_NOTICE_CNSL = 0u;            // SKL_RSM_EVENT_CONSOLIDATION: the post-learning begins, value TUL seconds
constexpr uint32_t GODOT_RSM_NOTICE_FULL = 1u;            // SKL_RSM_EVENT_FULL: the practice reached the TUC bound, value tuc_max
constexpr uint32_t GODOT_RSM_NOTICE_PEAK = 2u;            // SKL_RSM_EVENT_PEAK: a new record of the slice ring, value slice_best
constexpr uint32_t GODOT_RSM_NOTICE_LVL = 3u;             // SKL_RSM_EVENT_LEVEL: a higher level, value the new level
constexpr uint32_t GODOT_RSM_NOTICE_SSP = 4u;             // SKL_RSM_EVENT_SAVEPOINT: a savepoint secured the level, value the plateau
constexpr uint32_t GODOT_RSM_NOTICE_GAIN = 5u;            // SKL_RSM_EVENT_TUL_GAIN: practice added whole minutes to the coming post-learning, value the minutes (B1354)
constexpr uint32_t GODOT_RSM_NOTICE_STREAK = 6u;          // SKL_RSM_EVENT_STREAK: the day streak ran on to the next world day, value the days in a row (D2783)
constexpr uint32_t GODOT_RSM_NOTICE_KINDS = 7u;           // kinds of notice, 0 to 6
constexpr const char* GODOT_RSM_NOTICE_KEY_CNSL = "rsm_notice.cnsl";     // {time} {action}
constexpr const char* GODOT_RSM_NOTICE_KEY_FULL = "rsm_notice.full";     // no value
constexpr const char* GODOT_RSM_NOTICE_KEY_PEAK = "rsm_notice.peak";     // {count} {action} {window}
constexpr const char* GODOT_RSM_NOTICE_KEY_LVL = "rsm_notice.lvl";       // {action} {level}
constexpr const char* GODOT_RSM_NOTICE_KEY_SSP = "rsm_notice.ssp";       // {level}
constexpr const char* GODOT_RSM_NOTICE_KEY_GAIN = "rsm_notice.gain";     // {gain}: the minutes as a duration (rsm_notice.time), "+1:00"
constexpr const char* GODOT_RSM_NOTICE_KEY_STREAK = "rsm_notice.streak"; // {days} {action}: the world days in a row
constexpr const char* GODOT_RSM_NOTICE_KEY_MERGED = "rsm_notice.merged"; // {count} {action}: equal notices of one activity merged
constexpr const char* GODOT_RSM_NOTICE_KEY_TIME = "rsm_notice.time";     // {min} {sec}: a duration a notice fills in
constexpr const char* GODOT_RSM_ACTION_WORD = "rsm_action.";            // texts.hud.rsm_action.<code>: the player's word of an action code
constexpr uint32_t GODOT_RSM_NOTICE_SECOND_DIGITS = 2u;   // digits of the seconds of a duration: 2:05, never 2:5
constexpr uint32_t GODOT_RSM_NOTICE_ROW_NONE = UINT32_MAX; // no event row: the lane shows nothing
constexpr const char* GODOT_RSM_GOAL_KEY_LEFT = "rsm_goal_left";   // {left}: the practice left to a full post-learning phase (step 7)
constexpr const char* GODOT_RSM_GOAL_KEY_FULL = "rsm_goal_full";   // practice full: the strip gold (step 7)
constexpr const char* GODOT_RSM_GOAL_KEY_STREAK = "rsm_goal_streak"; // {days} {action}: the day streak of CAUSA_ASE_SKILL L11 (D2783)
constexpr const char* GODOT_RSM_GOAL_KEY_GAIN = "rsm_goal_gain";     // {gain}: the post-learning the practice so far brings (EXT.4 item 2)
constexpr const char* GODOT_RSM_GOAL_KEY_NEXT_LEVEL = "rsm_goal_next_level";  // {action} {level}: the next plateau's level, a longer limit (EXT.4 item 3)
constexpr const char* GODOT_RSM_GOAL_KEY_RULE_L01 = "rsm_goal_rule_l01";      // the learning rule L01: limit times 1.1 (EXT.4 item 3)
constexpr const char* GODOT_RSM_GOAL_KEY_LEVEL_SAVE = "rsm_goal_level_save";  // the level secured at the next plateau (EXT.4 item 3, DSGN_037 33.1.1)
constexpr uint32_t GODOT_RSM_BONUS_NEXT_LEVEL = 0u;  // the real bonus of the next level: HUB_SKL_RSM_NEXT_LVL above HUB_SKL_RSM_LVL
constexpr uint32_t GODOT_RSM_BONUS_RULE_L01 = 1u;    // the real bonus of the learning rule L01: HUB_SKL_RSM_L01 holds
constexpr uint32_t GODOT_RSM_BONUS_LEVEL_SAVE = 2u;  // the real bonus of the savepoint: HUB_SKL_RSM_SSP_NEXT holds
constexpr uint32_t GODOT_RSM_BONUSES = 3u;           // real bonuses EXT.4 item 3 names, in the plan's order
constexpr double GODOT_RSM_GOAL_ON = 1.0;            // the value HUB_SKL_RSM_L01 and HUB_SKL_RSM_SSP_NEXT carry while the goal holds (SKL_RSM_GOAL_ON of ase-skill)

}  // namespace ase::adp::godot
