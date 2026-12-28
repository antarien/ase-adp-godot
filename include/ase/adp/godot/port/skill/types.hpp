#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys of the skill ports of ase-pl-avatar
 * @description ase-pl-avatar files every learning entry of a figure, its running time slice, its measurements, its
 *              level, its booked sessions, its time slices, its skill events and the perception stage of the figure
 *              on the ports avatar.skill.v1, .qnt.v1, .prg.v1, .lvl.v1, .sess.v1, .bar.v1, .evt.v1 and the flora
 *              skill port (MIG_ASE_SKILL_RSM B3, PLAN_ASE_VIVARIUM_RSM_HUD_EXT). The host reads them into
 *              VivariumSkillView, VivariumSkillSessView, VivariumSkillBarView, VivariumSkillEventView and
 *              VivariumSkillLevelView (godot_host_skill_resource_manager.cpp).
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp is included by more than a hundred own units of the avt
 *              build and takes no new line (header ratchet, operator decision 2026-11-21); these keys have one
 *              reader, the skill reads of the host resource manager, and are cut out by that purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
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

constexpr const char* GODOT_KEY_SKILL_BEARER = "bearer";        // skill and bar: the figure entity id
constexpr const char* GODOT_KEY_SKILL_ACTION = "action";        // skill and bar: BDI_CONST_ACTION_*, the entry's skill_id
constexpr const char* GODOT_KEY_SKILL_PHASE = "phase";          // skill: 0 active, 1 after-run, 2 relearn, 3 locked, 4 dormant
constexpr const char* GODOT_KEY_SKILL_SES = "ses";              // skill: session seconds
constexpr const char* GODOT_KEY_SKILL_DCD = "dcd";              // skill: remaining grace seconds
constexpr const char* GODOT_KEY_SKILL_DCD_SHR = "dcd_shr";      // skill: the share of the grace left, 0 to 1
constexpr const char* GODOT_KEY_SKILL_QNT_LEFT = "qnt_left";    // skill qnt: seconds until the running slice ends
constexpr const char* GODOT_KEY_SKILL_QNT_SHR = "qnt_shr";      // skill qnt: the share of the running slice that has run, 0 to 1
constexpr const char* GODOT_KEY_SKILL_SLC_LEN = "slc_len";      // skill qnt: slices in the ring so far
constexpr const char* GODOT_KEY_SKILL_ACD = "acd";              // skill: fluctuation_current
constexpr const char* GODOT_KEY_SKILL_ACD_MAX = "acd_max";      // skill: fluctuation_max
constexpr const char* GODOT_KEY_SKILL_TUC = "tuc";              // skill: seconds
constexpr const char* GODOT_KEY_SKILL_TUC_MAX = "tuc_max";      // skill: seconds
constexpr const char* GODOT_KEY_SKILL_TUL = "tul";              // skill: seconds
constexpr const char* GODOT_KEY_SKILL_QNT = "qnt";              // skill: seconds the running slice has run; bar: the quantity
constexpr const char* GODOT_KEY_SKILL_SLC_HEAD = "slc_head";    // skill: ring place of the running slice
constexpr const char* GODOT_KEY_SKILL_ENTRY = "entry";          // bar: object id of the learning entry of the slice
constexpr const char* GODOT_KEY_SKILL_QUE_FILL = "que_fill";    // skill: 0 to 1
constexpr const char* GODOT_KEY_SKILL_LCK = "lck";              // skill: lock seconds
constexpr const char* GODOT_KEY_SKILL_DGEXP = "dgexp";          // skill: dgEXP
constexpr const char* GODOT_KEY_SKILL_SLOT = "slot";            // bar: ring place of the slice in its entry
constexpr const char* GODOT_KEY_SKILL_PRG = "prg";              // skill prg: progress toward the next plateau, 0 to 100
constexpr const char* GODOT_KEY_SKILL_VEL = "vel";              // skill prg: smoothed rate of experience
constexpr const char* GODOT_KEY_SKILL_MSR = "msr";              // skill prg: seconds the entry has been measured
constexpr const char* GODOT_KEY_SKILL_VOL = "vol";              // skill prg: units of work booked while the session runs
constexpr const char* GODOT_KEY_SKILL_TUC_LEFT = "tuc_left";    // skill prg: seconds of practice until the post-learning is full
constexpr const char* GODOT_KEY_SKILL_TUL_GAIN = "tul_gain";    // skill prg: seconds the post-learning grew since ase-skill last filed the entry
constexpr const char* GODOT_KEY_SKILL_SLC_GAIN = "slc_gain";    // skill prg: units the running slice gained since ase-skill last filed the entry
constexpr const char* GODOT_KEY_SKILL_SLC_BEST = "slc_best";    // skill prg: the fullest slice of the ring
constexpr const char* GODOT_KEY_SKILL_STRK = "strk";            // skill prg: world days in a row with a post-learning (CAUSA_ASE_SKILL L11)
constexpr const char* GODOT_KEY_SKILL_FIRE = "fire";            // skill prg: 1 where the entry learns a fire skill (PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8)
constexpr const char* GODOT_KEY_SKILL_LVL = "lvl";              // skill lvl: level of the activity the entry practises (HUB_SKL_RSM_LVL)
constexpr const char* GODOT_KEY_SKILL_NEXT_LVL = "next_lvl";    // skill lvl: level the next plateau of that activity reaches (HUB_SKL_RSM_NEXT_LVL)
constexpr const char* GODOT_KEY_SKILL_L01 = "l01";              // skill lvl: 1 while the learning rule L01 holds for the bearer (HUB_SKL_RSM_L01)
constexpr const char* GODOT_KEY_SKILL_SSP_NEXT = "ssp_next";    // skill lvl: 1 while the bearer holds a savepoint to take (HUB_SKL_RSM_SSP_NEXT)
constexpr const char* GODOT_KEY_SKILL_ACVT = "acvt";            // skill sess: the activity id of the session (HUB_SKL_RSM_SESS)
constexpr const char* GODOT_KEY_SKILL_HEAD = "head";            // skill sess: the ring place the next session goes to
constexpr const char* GODOT_KEY_SKILL_LEN = "len";              // skill sess: sessions booked, at most SKL_SESS_HIS_LIMIT
constexpr const char* GODOT_KEY_SKILL_KIND = "kind";            // skill evt: SKL_RSM_EVENT_* of ase-skill
constexpr const char* GODOT_KEY_SKILL_VALUE = "value";          // skill evt: the number the notice fills in
constexpr const char* GODOT_KEY_SKILL_LEVEL = "level";          // flora skill: SKL_PERCEPTION_STAGE of ase-skill, 1 words, 2 measure, 3 number (FLRA_HOST_KEY_SKL_LEVEL)

}  // namespace ase::adp::godot
