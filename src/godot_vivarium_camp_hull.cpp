/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW CAMP: THE HULL CORNERS OF ONE FRAME
 *
 * @file        godot_vivarium_camp_hull.cpp
 * @brief       The window of hull corners one frame files on ingle.hull.v1, never more than the port queue holds
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1467: camp_hull_frame of godot_vivarium_camp_hull.hpp. The
 *              window begins at the first corner the port has not taken and holds at most the room of the queue, so
 *              a frame never files a corner the queue cannot hold; a refusal then stands only where the host left
 *              the queue undrained. camp_hull_due closes that last case: after the first filing a frame files again
 *              only when a host tick ran since the camp last filed, the tick that drains the queue.
 *              camp_hull_make_fits (register F1446) lets a make into the frame only whole, so a make is named in one
 *              pass of IngleHostHullSystem.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_068
 * @category    ecs/module
 * @usecase     usecase:5436 - kindle fire
 * @actor       Funken (FNKN)
 * @register    B1467
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.01.00004 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_camp_hull.hpp>

#include <cstdint>

namespace ase::adp::godot {

CampHullFrame camp_hull_frame(uint64_t taken, uint64_t total, uint64_t room) {
    CampHullFrame frame;
    frame.begin = taken < total ? taken : total;
    const uint64_t left = total - frame.begin;
    frame.end = frame.begin + (room < left ? room : left);
    frame.last = frame.end == total;
    return frame;
}

bool camp_hull_due(uint64_t taken, uint64_t filed_tick, uint64_t tick_now) {
    return taken == 0u || tick_now != filed_tick;
}

bool camp_hull_make_fits(const CampHullFrame& frame, uint64_t first, uint64_t corners) {
    return first <= frame.begin || first + corners <= frame.end;
}

CampWaitLine camp_wait_step(uint64_t& frames, uint32_t& last, uint32_t waiting) {
    CampWaitLine line;
    if (waiting == 0u) {
        line.ends = frames > 0u;
        line.frames = frames;
        line.last = last;
        frames = 0u;
        last = 0u;
        return line;
    }
    line.begins = frames == 0u;
    line.changes = frames > 0u && waiting != last;
    line.last = last;
    frames += 1u;
    line.frames = frames;
    last = waiting;
    return line;
}

}  // namespace ase::adp::godot
