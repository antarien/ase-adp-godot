#pragma once

/**
 * ASE GODOT ADAPTER - HUD RSM NOTICE QUEUE
 *
 * @file        godot_hud_rsm_notice.hpp
 * @brief       Which learning notice the lane in the upper third shows now: the queue, the merge and the clock
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT package EXT.3, step 6. The adapter shows what ase-skill filed and counts
 *              nothing of the learning itself: every notice is an event row of HUB_SKL_RSM_EVT that the skill event
 *              port avatar.skill.evt.v1 carried (VivariumSkillEventView), its kind SKL_RSM_EVENT_* and its value the
 *              server's.
 *
 *              A NEW ROW ONCE. A row stands from one pass of ase-skill to the next, so the same event shows in several
 *              snapshots under the same row id. feed() takes a row only when the call before did not carry it.
 *              THE QUEUE. One notice at a time: it stands for `stands`, then the next comes `gap` later. Equal notices
 *              of one activity (the same kind and the same action) that wait merge into one, its count the number of
 *              rows, its value the latest; the lane then writes "+{count} {action}" instead of the same line again.
 *              NO NOTICE WHILE A MENU IS USED. While `held` the queue starts none; a notice already standing runs out.
 *
 *              NO GODOT TYPE, so the host tests drive it with any set of rows. RsmNoticeLane
 *              (godot_hud_rsm_notice_draw.hpp) draws it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/rsm/types.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** `seconds` as whole minutes and two-digit seconds, the fillers {min} and {sec} of texts.hud.rsm_notice.time; the
 *  notice lane and the milestone strip both write a duration with them, never as a text the adapter joins. */
void rsm_minutes_seconds(double seconds, std::string& min, std::string& sec);

/** One event row of the led figure as the view hands it to the lane. */
struct RsmNoticeEvent {
    uint32_t row = GODOT_RSM_NOTICE_ROW_NONE;  // the event row (VivariumSkillEventView::object_id)
    uint32_t kind = 0;                         // GODOT_RSM_NOTICE_*: SKL_RSM_EVENT_* of ase-skill
    uint32_t action = 0;                       // BDI_CONST_ACTION_* of the entry, 0 for a savepoint
    double value = 0.0;                        // the number of the kind (TUL, tuc_max, slice_best, level, plateau)
    double window = 0.0;                       // seconds of the entry's time slice (qnt_max), the {window} of a peak
};

/** A notice of the queue: what it says and since when it stands. */
struct RsmNotice {
    uint32_t kind = 0;      // GODOT_RSM_NOTICE_*
    uint32_t action = 0;    // BDI_CONST_ACTION_* of its activity
    double value = 0.0;     // the latest value of its rows
    double window = 0.0;    // the slice seconds of its latest row
    uint32_t count = 0;     // the rows merged into it, 1 for a single event
    uint32_t serial = 0;    // the number of the notice since the queue began: a change tells the lane to set its text
    double since = 0.0;     // the clock at which it began to stand
};

/** The queue of learning notices of the lane. */
class RsmNoticeQueue {
public:
    /** The seconds a notice stands and the seconds between two notices (hud_rsm_notice_ms, hud_rsm_notice_gap_ms). */
    void time(double stands, double gap);

    /** Takes the rows of `events` the call before did not carry; equal waiting notices of one activity merge. */
    void feed(const std::vector<RsmNoticeEvent>& events);

    /** Moves the queue to the clock `now`: the shown notice goes after its time, the next comes a gap later; none
     *  comes while `held` (a menu in use). */
    void step(double now, bool held);

    /** The notice standing now in `out`; false while none stands. */
    bool showing(RsmNotice& out) const;

    /** Notices waiting behind the one that stands. */
    size_t waiting() const { return waiting_.size(); }

private:
    double stands_ = 0.0;                 // seconds a notice stands
    double gap_ = 0.0;                    // seconds between two notices
    std::vector<uint32_t> seen_;          // the rows of the last feed
    std::vector<RsmNotice> waiting_;      // notices in their order, the first comes next
    RsmNotice shown_;                     // the notice standing, valid while shown_on_
    bool shown_on_ = false;               // a notice stands
    double next_at_ = 0.0;                // the clock before which no next notice comes (the end of the last plus gap)
    uint32_t serial_ = 0;                 // notices shown since the queue began
};

}  // namespace ase::adp::godot
