#pragma once

/**
 * ASE GODOT ADAPTER - HOST SKILL VIEW
 *
 * @file        godot_host_skill_view_class.hpp
 * @brief       The learning entries, skill events, perception stages, time slices and sessions as the skill ports showed them
 * @description The copies GodotHostResourceManager keeps of the records of the skill ports (usecase:101305,
 *              MIG_ASE_SKILL_RSM B3, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.2 to EXT.5, usecase:101440 Z1): ase-skill measures
 *              every value and ase-pl-avatar or ase-pl-flora lays the records; the adapter counts nothing. One purpose of
 *              the class header godot_host_resource_manager_class.hpp, split off it under the same ending (register
 *              P2153, WRFL_ASE_TIER_WIPE, the header ratchet): every unit that names the class reads these views
 *              through it, as before.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

/**
 * One learning entry of a figure as the last snapshot of the skill port showed it - a copy (usecase:101305,
 * MIG_ASE_SKILL_RSM B3). ase-skill measures every value; ase-pl-avatar lays one record per entry (avatar.skill.v1) and
 * replaces the whole set in every Regulation pass (2 Hz). The adapter counts nothing. A key the record does not carry
 * stands as NaN.
 */
struct VivariumSkillView {
    uint32_t object_id = 0;        // the entry entity of the learning entry
    double   bearer = 0.0;         // the figure entity id the entry belongs to
    double   action = 0.0;         // BDI_CONST_ACTION_*: the acted action code the entry learns (its skill_id)
    double   phase = 0.0;          // 0 active, 1 after-run, 2 relearn, 3 locked, 4 dormant
    double   ses = 0.0;            // session seconds
    double   dcd = 0.0;            // remaining grace seconds
    double   dcd_max = 0.0;        // grace length, seconds: no key, rsm_grace_length(dcd, dcd_shr)
    double   dcd_shr = 0.0;        // the share of the grace left, 0 to 1, as the server computed it (grace_remaining / grace)
    double   acd = 0.0;            // fluctuation_current
    double   acd_max = 0.0;        // fluctuation_max
    double   tuc = 0.0;            // seconds
    double   tuc_max = 0.0;        // seconds
    double   tul = 0.0;            // seconds
    double   qnt = 0.0;            // seconds the running time slice has run
    double   qnt_max = 0.0;        // length of the running time slice, seconds: no key, rsm_slice_length(qnt, qnt_left)
    double   qnt_left = 0.0;       // seconds until the running time slice ends: the QNT cell (avatar.skill.qnt.v1)
    double   qnt_shr = 0.0;        // the share of the running time slice that has run, 0 to 1 (avatar.skill.qnt.v1)
    double   slc_len = 0.0;        // time slices in the ring so far, the places 0 to slc_len - 1 are booked (avatar.skill.qnt.v1)
    double   slc_head = 0.0;       // the ring place of the running time slice
    double   slc_max = 0.0;        // ring places of the time slices: no key, the slc_len the server has booked
    double   que_fill = 0.0;       // fill of the queue, 0 to 1
    double   lck = 0.0;            // lock seconds
    double   dgexp = 0.0;          // dgEXP
    double   prg = 0.0;            // progress toward the next plateau, 0 to 100 (avatar.skill.prg.v1)
    double   vel = 0.0;            // smoothed rate of experience (avatar.skill.prg.v1)
    double   msr = 0.0;            // seconds the entry has been measured (avatar.skill.prg.v1)
    double   vol = 0.0;            // units of work booked while the session runs (avatar.skill.prg.v1)
    double   tuc_left = 0.0;       // seconds of practice until the post-learning is full, never below 0 (avatar.skill.prg.v1, EXT.4)
    double   tul_gain = 0.0;       // seconds the post-learning grew since ase-skill last filed the entry (avatar.skill.prg.v1, EXT.3)
    double   slc_gain = 0.0;       // units of work the running slice gained since ase-skill last filed the entry (avatar.skill.prg.v1, EXT.2)
    double   slc_best = 0.0;       // the fullest slice of the ring (avatar.skill.prg.v1, EXT.2)
    double   strk = 0.0;           // world days in a row the activity entered its post-learning, NaN without a streak row (avatar.skill.prg.v1, CAUSA_ASE_SKILL L11)
    double   fire = 0.0;           // 1 where the entry learns a fire skill, 0 where not, NaN without a record (avatar.skill.prg.v1, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8)
    double   lvl = 0.0;            // level of the activity the entry practises, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_LVL)
    double   next_lvl = 0.0;       // level the next plateau of that activity reaches, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_NEXT_LVL)
    double   l01 = 0.0;            // 1 while the learning rule L01 holds for the bearer, NaN without a record (avatar.skill.lvl.v1, HUB_SKL_RSM_L01)
    double   ssp_next = 0.0;       // 1 while the bearer holds a savepoint to take, NaN without a record (avatar.skill.lvl.v1, HUB_SKL_RSM_SSP_NEXT)
    double   acvt = 0.0;           // SKILL_ACT_* the entry practises, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_ACVT): the sessions it owns
};

/**
 * One skill event of a figure as the last snapshot of the skill event port showed it - a copy (usecase:101305,
 * PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3). ase-skill files the row when one of its owners marks the event and keeps it to
 * its next pass; the object id is the event row, so a new id is a new event and the notice lane shows each one once.
 */
struct VivariumSkillEventView {
    uint32_t object_id = 0;        // the event row
    double   entry = 0.0;          // the object id of the learning entry, InvalidEntityId for a level or savepoint event
    double   bearer = 0.0;         // the figure entity id the event belongs to
    double   action = 0.0;         // the action of the entry, the activity of a level row, 0 for a savepoint
    double   kind = 0.0;           // SKL_RSM_EVENT_* of ase-skill: 0 post-learning begins, 1 practice full, 2 new record of the slice, 3 level reached, 4 level secured
    double   value = 0.0;          // the number the notice fills in, named per kind
};

/** The perception stage of one figure as the last snapshot of the flora skill port showed it - a copy (usecase:101440, Z1). */
struct VivariumSkillLevelView {
    uint32_t object_id = 0;        // the figure entity
    double   level = 0.0;          // SKL_PERCEPTION_STAGE of ase-skill: 1 words, 2 measure, 3 number (flora.skill.v1)
};

/** One time slice of a figure as the last snapshot of the skill bar port showed it - a copy (usecase:101305, B3). */
struct VivariumSkillBarView {
    uint32_t object_id = 0;        // the slice entity
    double   entry = 0.0;          // the object id of the learning entry the slice belongs to
    double   bearer = 0.0;         // the figure entity id the slice belongs to
    double   action = 0.0;         // BDI_CONST_ACTION_*: the action of the slice, the skill_id of its entry
    double   slot = 0.0;           // the ring place of the slice in its entry, 0 to slc_max - 1
    double   back = 0.0;           // places behind the running slice of its entry, 0 the newest: (slc_head - slot + slc_len) % slc_len; NaN without the entry
    double   slice = 0.0;          // the order of the slice, 0 the oldest booked: slc_len - 1 - back; NaN without the entry
    double   qnt = 0.0;            // the quantity of the slice
    double   age = 0.0;            // seconds since the slice began: rsm_slice_age(qnt of its entry, back, qnt_max), NaN without the entry
};

/**
 * One booked session of one activity of one figure as the skill session port showed it - a copy (usecase:101305,
 * PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5, N0662). ase-skill books the session ring (SkillChtSessSystem) and files it as
 * HUB_SKL_RSM_SESS; the port carries no age and no order, so back is computed from the ring the record names.
 */
struct VivariumSkillSessView {
    uint32_t object_id = 0;        // the session row
    double   bearer = 0.0;         // the figure entity id the session belongs to
    double   acvt = 0.0;           // the activity id, the same value as the level row's activity_id
    double   slot = 0.0;           // the raw ring place of the session
    double   head = 0.0;           // the ring place the next session goes to
    double   len = 0.0;            // sessions booked, at most SKL_SESS_HIS_LIMIT
    double   tuc = 0.0;            // seconds of time under control the session reached
    double   back = 0.0;           // places behind the newest session, 0 the newest: (head - 1 - slot + len) % len; NaN without a ring
};

}  // namespace ase::adp::godot
