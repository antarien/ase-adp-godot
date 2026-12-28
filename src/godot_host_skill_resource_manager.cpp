/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_skill_resource_manager.cpp
 * @brief       GodotHostResourceManager skills - reads the learning entries, slices, sessions and events of ase-pl-avatar
 * @description read_skills reads the learning entries of every figure, read_skill_qnts, read_skill_prgs and
 *              read_skill_lvls join the running slice, the measurements and the level to them by entry id,
 *              read_skill_sess reads the booked sessions, read_skill_bars the time slices (ordered by
 *              skill_bar_order), read_skill_evts the skill events and read_skill_levels the perception stage of a
 *              figure. Every number is the server's; a value that is not finite is refused. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, bodies unchanged but for the value keys, which they read from port/skill/types.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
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
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   snapshot                     Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ read_skill_*   │ <─────── │ avatar.skill ports of ase-pl-avatar│
 *   │ (skill views)  │          │ and the flora skill port           │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include "godot_host_read_resource_manager.hpp"  // snapshot_all, refuse_record

#include <ase/adp/godot/godot_host_record.hpp>                  // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, VivariumSkill*View
#include <ase/adp/godot/godot_hud_debug_rsm.hpp>                // rsm_slice_back, rsm_slice_age, rsm_grace_length
#include <ase/adp/godot/port/skill/types.hpp>                   // GODOT_KEY_SKILL_*
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * The order of a slice behind the running one of its entry and the seconds it has stood (usecase:101305, MIG_ASE_SKILL_RSM
 * B3): the server sends the ring place (slot) of each slice and the head of the ring (slc_head) with its entry, no age and
 * no order. back = (slc_head - slot + slc_len) % slc_len, the newest at back 0; slice = slc_len - 1 - back, the oldest at
 * 0; age = qnt of the entry + back * qnt_max, qnt_max being qnt + qnt_left of the entry (rsm_slice_length). All three stay
 * NaN while no entry of the port carries the slice or its ring.
 */
void skill_bar_order(const std::vector<VivariumSkillView>& skills, VivariumSkillBarView& bar) {
    bar.back = std::numeric_limits<double>::quiet_NaN();
    bar.slice = std::numeric_limits<double>::quiet_NaN();
    bar.age = std::numeric_limits<double>::quiet_NaN();
    for (const VivariumSkillView& entry : skills) {
        if (static_cast<double>(entry.object_id) != bar.entry) {
            continue;
        }
        bar.back = rsm_slice_back(entry.slc_head, bar.slot, entry.slc_len);
        bar.slice = std::isfinite(bar.back) ? entry.slc_len - 1.0 - bar.back : bar.back;  // 0 the oldest booked slice
        bar.age = rsm_slice_age(entry.qnt, bar.back, entry.qnt_max);
        return;
    }
}

}  // namespace

HostStatus GodotHostResourceManager::read_skills() {
    // THE LEARNING ENTRIES ARE READ EVERY SNAPSHOT (usecase:101305, MIG_ASE_SKILL_RSM B3): ase-pl-avatar replaces the
    // whole set of avatar.skill.v1 in every Regulation pass (2 Hz), one record per learning entry of a figure, and the
    // adapter shows the last set in every frame without counting anything. A host without the port offers none: the
    // table shows no column. A key the record does not carry stays NaN; a key that stands but is not finite is refused.
    skills_.clear();
    if (!skill_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    skills_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSkillView view;
        view.object_id = record.object_id;
        view.bearer = record_value(record, GODOT_KEY_SKILL_BEARER);
        view.action = record_value(record, GODOT_KEY_SKILL_ACTION);
        view.phase = record_value(record, GODOT_KEY_SKILL_PHASE);
        view.ses = record_value(record, GODOT_KEY_SKILL_SES);
        view.dcd = record_value(record, GODOT_KEY_SKILL_DCD);
        view.dcd_shr = record_value(record, GODOT_KEY_SKILL_DCD_SHR);
        view.dcd_max = rsm_grace_length(view.dcd, view.dcd_shr);  // no key of avatar.skill.v1: grace left over its share
        view.acd = record_value(record, GODOT_KEY_SKILL_ACD);
        view.acd_max = record_value(record, GODOT_KEY_SKILL_ACD_MAX);
        view.tuc = record_value(record, GODOT_KEY_SKILL_TUC);
        view.tuc_max = record_value(record, GODOT_KEY_SKILL_TUC_MAX);
        view.tul = record_value(record, GODOT_KEY_SKILL_TUL);
        view.lck = record_value(record, GODOT_KEY_SKILL_LCK);
        // qnt, slc_head, que_fill and dgexp come with avatar.skill.qnt.v1 (read_skill_qnts joins them by the entry and
        // computes qnt_max and slc_max from them).
        for (const double value : {view.bearer, view.action, view.phase, view.ses, view.dcd, view.dcd_max, view.dcd_shr,
                                   view.acd, view.acd_max, view.tuc, view.tuc_max, view.tul, view.qnt, view.qnt_max,
                                   view.slc_head, view.slc_max, view.que_fill, view.lck, view.dgexp}) {
            if (std::isinf(value)) {
                skills_.clear();
                return refuse_record(*host_, config_.skill_port, record.object_id, "skill value not finite");
            }
        }
        skills_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_qnts() {
    // THE RUNNING TIME SLICES ARE READ EVERY SNAPSHOT (usecase:101305, MIG_ASE_SKILL_RSM B3): avatar.skill.qnt.v1 lays one
    // record per learning entry, its object id the entry the skill port's record has, with the seconds the running slice
    // has run, the seconds until it ends, its share, the head of the ring and its length so far, the fill of the queue and
    // dgEXP. The values join the entries by that id; a record of no entry of the skill port is dropped, an entry without
    // a record keeps NaN in these values. A host without the port offers none.
    const double none = std::numeric_limits<double>::quiet_NaN();
    for (VivariumSkillView& entry : skills_) {
        entry.qnt = entry.qnt_left = entry.qnt_shr = entry.slc_head = entry.slc_len = entry.que_fill = entry.dgexp = none;
        entry.qnt_max = entry.slc_max = none;
    }
    if (!skill_qnt_offered() || skills_.empty()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_qnt_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        for (VivariumSkillView& entry : skills_) {
            if (entry.object_id != record.object_id) {
                continue;
            }
            entry.qnt = record_value(record, GODOT_KEY_SKILL_QNT);
            entry.qnt_left = record_value(record, GODOT_KEY_SKILL_QNT_LEFT);
            entry.qnt_shr = record_value(record, GODOT_KEY_SKILL_QNT_SHR);
            entry.slc_head = record_value(record, GODOT_KEY_SKILL_SLC_HEAD);
            entry.slc_len = record_value(record, GODOT_KEY_SKILL_SLC_LEN);
            entry.que_fill = record_value(record, GODOT_KEY_SKILL_QUE_FILL);
            entry.dgexp = record_value(record, GODOT_KEY_SKILL_DGEXP);
            entry.qnt_max = rsm_slice_length(entry.qnt, entry.qnt_left);  // no key: the run plus the rest of the slice
            entry.slc_max = entry.slc_len;                                // no key: the ring the server has booked
            for (const double value : {entry.qnt, entry.qnt_left, entry.qnt_shr, entry.slc_head, entry.slc_len,
                                       entry.que_fill, entry.dgexp}) {
                if (std::isinf(value)) {
                    skills_.clear();
                    return refuse_record(*host_, config_.skill_qnt_port, record.object_id, "skill qnt value not finite");
                }
            }
            break;
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_prgs() {
    // THE MEASUREMENTS OF EACH ENTRY ARE READ EVERY SNAPSHOT (usecase:101305, MIG_ASE_SKILL_RSM B3): avatar.skill.prg.v1
    // lays one record per learning entry, its object id the entry the skill port's record has, with the progress toward
    // the next plateau, the smoothed rate of experience, the seconds the entry has been measured and the units of work
    // booked while the session runs, and the goal values of PLAN_ASE_VIVARIUM_RSM_HUD_EXT: the practice left until the
    // post-learning is full, the growth of the post-learning, the gain of the running slice and the fullest slice. The
    // values join the entries by that id; a record of no entry of the skill port is dropped, an entry without a record
    // keeps NaN in these values. A host without the port offers none. Every number is the server's.
    const double none = std::numeric_limits<double>::quiet_NaN();
    for (VivariumSkillView& entry : skills_) {
        entry.prg = entry.vel = entry.msr = entry.vol = none;
        entry.tuc_left = entry.tul_gain = entry.slc_gain = entry.slc_best = none;
        entry.strk = none;
        entry.fire = none;
    }
    if (!skill_prg_offered() || skills_.empty()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_prg_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        for (VivariumSkillView& entry : skills_) {
            if (entry.object_id != record.object_id) {
                continue;
            }
            entry.prg = record_value(record, GODOT_KEY_SKILL_PRG);
            entry.vel = record_value(record, GODOT_KEY_SKILL_VEL);
            entry.msr = record_value(record, GODOT_KEY_SKILL_MSR);
            entry.vol = record_value(record, GODOT_KEY_SKILL_VOL);
            entry.tuc_left = record_value(record, GODOT_KEY_SKILL_TUC_LEFT);
            entry.tul_gain = record_value(record, GODOT_KEY_SKILL_TUL_GAIN);
            entry.slc_gain = record_value(record, GODOT_KEY_SKILL_SLC_GAIN);
            entry.slc_best = record_value(record, GODOT_KEY_SKILL_SLC_BEST);
            // The day streak stands only where ase-skill keeps one for the entry; the adapter counts no day.
            entry.strk = record_value(record, GODOT_KEY_SKILL_STRK);
            // Whether the entry learns a fire skill is the plugin's word; the adapter holds no action code of fire.
            entry.fire = record_value(record, GODOT_KEY_SKILL_FIRE);
            for (const double value : {entry.prg, entry.vel, entry.msr, entry.vol, entry.tuc_left, entry.tul_gain,
                                       entry.slc_gain, entry.slc_best, entry.strk, entry.fire}) {
                if (std::isinf(value)) {
                    skills_.clear();
                    return refuse_record(*host_, config_.skill_prg_port, record.object_id, "skill prg value not finite");
                }
            }
            break;
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_lvls() {
    // THE LEVEL AND THE REAL BONUSES OF EACH ENTRY ARE READ EVERY SNAPSHOT (usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT
    // EXT.4 item 3): avatar.skill.lvl.v1 lays one record per learning entry, its object id the entry, with l01 and
    // ssp_next (0 or 1) and the level lvl and next_lvl of the activity it practises; lvl and next_lvl stand together or
    // not at all. The values join the entries by that id; an entry without a record keeps NaN, which names no bonus.
    // A host without the port offers none. Every number is the server's.
    const double none = std::numeric_limits<double>::quiet_NaN();
    for (VivariumSkillView& entry : skills_) {
        entry.lvl = entry.next_lvl = entry.l01 = entry.ssp_next = entry.acvt = none;
    }
    if (!skill_lvl_offered() || skills_.empty()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_lvl_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        for (VivariumSkillView& entry : skills_) {
            if (entry.object_id != record.object_id) {
                continue;
            }
            entry.lvl = record_value(record, GODOT_KEY_SKILL_LVL);
            entry.next_lvl = record_value(record, GODOT_KEY_SKILL_NEXT_LVL);
            entry.l01 = record_value(record, GODOT_KEY_SKILL_L01);
            entry.ssp_next = record_value(record, GODOT_KEY_SKILL_SSP_NEXT);
            entry.acvt = record_value(record, GODOT_KEY_SKILL_ACVT);  // read by name: it may be absent (avatar.skill.lvl.v1)
            for (const double value : {entry.lvl, entry.next_lvl, entry.l01, entry.ssp_next, entry.acvt}) {
                if (std::isinf(value)) {
                    skills_.clear();
                    return refuse_record(*host_, config_.skill_lvl_port, record.object_id, "skill lvl value not finite");
                }
            }
            break;
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_sess() {
    // THE BOOKED SESSIONS ARE READ EVERY SNAPSHOT (usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5, N0662):
    // avatar.skill.sess.v1 lays one record per booked ring place of an activity of a figure, its object id the session
    // row, with the activity acvt, the raw place slot, the ring head and length and the time under control tuc. Like the
    // time slices the port carries no age and no order: back = (head - 1 - slot + len) % len, 0 the newest; a record
    // without a ring (len below 1) keeps NaN. A host without the port offers none. Every number is the server's.
    skill_sess_.clear();
    if (!skill_sess_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_sess_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    skill_sess_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSkillSessView view;
        view.object_id = record.object_id;
        view.bearer = record_value(record, GODOT_KEY_SKILL_BEARER);
        view.acvt = record_value(record, GODOT_KEY_SKILL_ACVT);
        view.slot = record_value(record, GODOT_KEY_SKILL_SLOT);
        view.head = record_value(record, GODOT_KEY_SKILL_HEAD);
        view.len = record_value(record, GODOT_KEY_SKILL_LEN);
        view.tuc = record_value(record, GODOT_KEY_SKILL_TUC);
        for (const double value : {view.bearer, view.acvt, view.slot, view.head, view.len, view.tuc}) {
            if (std::isinf(value)) {
                skill_sess_.clear();
                return refuse_record(*host_, config_.skill_sess_port, record.object_id, "skill sess value not finite");
            }
        }
        view.back = view.len >= 1.0 ? std::fmod(view.head - 1.0 - view.slot + view.len, view.len)
                                    : std::numeric_limits<double>::quiet_NaN();
        skill_sess_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_bars() {
    // THE TIME SLICES ARE READ EVERY SNAPSHOT (usecase:101305, MIG_ASE_SKILL_RSM B3): one record per time slice of a
    // figure, at most 20 per figure, the whole set replaced in every Regulation pass; a host without the port offers none.
    skill_bars_.clear();
    if (!skill_bar_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_bar_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    skill_bars_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSkillBarView view;
        view.object_id = record.object_id;
        view.entry = record_value(record, GODOT_KEY_SKILL_ENTRY);
        view.bearer = record_value(record, GODOT_KEY_SKILL_BEARER);
        view.action = record_value(record, GODOT_KEY_SKILL_ACTION);
        view.slot = record_value(record, GODOT_KEY_SKILL_SLOT);
        view.qnt = record_value(record, GODOT_KEY_SKILL_QNT);
        // slice and age are no keys of avatar.skill.bar.v1: skill_bar_order computes both from the ring of the entry.
        for (const double value : {view.entry, view.bearer, view.action, view.slot, view.qnt}) {
            if (std::isinf(value)) {
                skill_bars_.clear();
                return refuse_record(*host_, config_.skill_bar_port, record.object_id, "skill bar value not finite");
            }
        }
        skill_bar_order(skills_, view);
        skill_bars_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_evts() {
    // THE SKILL EVENTS ARE READ EVERY SNAPSHOT (usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3): one record per event
    // row of ase-skill whose bearer is a figure, its object id the event row. A row stands from one pass of ase-skill to
    // the next, so the same event shows in several snapshots under the same id; the notice lane shows a new id once.
    // The kind and the value are the server's; the adapter neither names nor computes them. A host without the port
    // offers none.
    skill_events_.clear();
    if (!skill_evt_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_evt_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    skill_events_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSkillEventView view;
        view.object_id = record.object_id;
        view.entry = record_value(record, GODOT_KEY_SKILL_ENTRY);
        view.bearer = record_value(record, GODOT_KEY_SKILL_BEARER);
        view.action = record_value(record, GODOT_KEY_SKILL_ACTION);
        view.kind = record_value(record, GODOT_KEY_SKILL_KIND);
        view.value = record_value(record, GODOT_KEY_SKILL_VALUE);
        for (const double value : {view.entry, view.bearer, view.action, view.kind, view.value}) {
            if (std::isinf(value)) {
                skill_events_.clear();
                return refuse_record(*host_, config_.skill_evt_port, record.object_id, "skill event value not finite");
            }
        }
        skill_events_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_skill_levels() {
    // THE PERCEPTION STAGE IS READ EVERY SNAPSHOT (usecase:101440, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z1): one record per
    // figure whose stage ase-skill filed, its object id the figure, the key level. ase-skill computes the stage from the
    // plateau of the figure's agriculture row (SkillPerStgeSystem); the adapter neither computes nor rounds it. A record
    // without a level, or with one that is not a whole stage of at least 1, is refused. A host without the port offers
    // none.
    skill_levels_.clear();
    if (!skill_level_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.skill_level_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    skill_levels_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSkillLevelView view;
        view.object_id = record.object_id;
        view.level = record_value(record, GODOT_KEY_SKILL_LEVEL);
        if (!whole(view.level) || view.level < 1.0) {
            skill_levels_.clear();
            return refuse_record(*host_, config_.skill_level_port, record.object_id,
                                 "skill level missing or no whole stage of at least 1");
        }
        skill_levels_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
