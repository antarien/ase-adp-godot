/**
 * ASE GODOT ADAPTER - HUD RSM NOTICE QUEUE
 *
 * @file        godot_hud_rsm_notice.cpp
 * @brief       The queue, the merge and the clock of the learning notices of the lane in the upper third
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT package EXT.3, step 6, see godot_hud_rsm_notice.hpp. No Godot type.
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

#include <ase/adp/godot/godot_hud_rsm_notice.hpp>

#include <ase/math/math.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace ase::adp::godot {

void rsm_minutes_seconds(double seconds, std::string& min, std::string& sec) {
    const long long whole = std::llround(ase::math::max(seconds, 0.0));
    const long long per_min = static_cast<long long>(GODOT_RSM_SECONDS_PER_MINUTE);
    min = std::to_string(whole / per_min);
    sec = std::to_string(whole % per_min);
    if (sec.size() < GODOT_RSM_NOTICE_SECOND_DIGITS) {
        sec.insert(0, GODOT_RSM_NOTICE_SECOND_DIGITS - sec.size(), '0');
    }
}

void RsmNoticeQueue::time(double stands, double gap) {
    stands_ = stands;
    gap_ = gap;
}

void RsmNoticeQueue::feed(const std::vector<RsmNoticeEvent>& events) {
    std::vector<uint32_t> rows;
    rows.reserve(events.size());
    for (const RsmNoticeEvent& event : events) {
        rows.push_back(event.row);
        if (event.row == GODOT_RSM_NOTICE_ROW_NONE || event.kind >= GODOT_RSM_NOTICE_KINDS ||
            std::find(seen_.begin(), seen_.end(), event.row) != seen_.end()) {
            continue;  // no row, a kind ase-skill does not file, or the row of the last snapshot again
        }
        // equal notices of one activity merge while they wait: the count is the rows, the value the latest
        auto same = std::find_if(waiting_.begin(), waiting_.end(), [&event](const RsmNotice& notice) {
            return notice.kind == event.kind && notice.action == event.action;
        });
        if (same != waiting_.end()) {
            ++same->count;
            same->value = event.value;
            same->window = event.window;
            continue;
        }
        RsmNotice notice;
        notice.kind = event.kind;
        notice.action = event.action;
        notice.value = event.value;
        notice.window = event.window;
        notice.count = 1u;
        waiting_.push_back(notice);
    }
    seen_ = std::move(rows);
}

void RsmNoticeQueue::step(double now, bool held) {
    if (shown_on_ && now >= shown_.since + stands_) {
        shown_on_ = false;
        next_at_ = shown_.since + stands_ + gap_;
    }
    if (shown_on_ || held || waiting_.empty() || now < next_at_) {
        return;
    }
    shown_ = waiting_.front();
    waiting_.erase(waiting_.begin());
    shown_.since = now;
    shown_.serial = ++serial_;
    shown_on_ = true;
}

bool RsmNoticeQueue::showing(RsmNotice& out) const {
    if (!shown_on_) {
        return false;
    }
    out = shown_;
    return true;
}

}  // namespace ase::adp::godot
