#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW CAMP: THE HULL CORNERS OF ONE FRAME
 *
 * @file        godot_vivarium_camp_hull.hpp
 * @brief       The window of hull corners one frame files on ingle.hull.v1, never more than the port queue holds
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1467: VivariumView::follow_camp (godot_vivarium_camp.cpp)
 *              filed hull corners until the port refused one, 33 per frame against a queue of HostRequestsMax 32, so
 *              every frame of the camp ended in a sure refusal and KernelHostPortRegistry wrote CAPACITY_REACHED
 *              (140 WRN lines in the run 2026-12-01 19:43:45-19:44:01). camp_hull_frame names the corners a frame
 *              files: from the first one not yet taken, at most the room of the queue, never past the last corner.
 *              camp_hull_due says whether a frame may file at all: the window assumes an empty queue, and the queue
 *              empties only in a host tick, while advance runs a frame with 0 or 1 tick. A frame that follows its
 *              last filing without a host tick between them files nothing (the run 2026-12-01 21:38: 14 full spells
 *              of 12 CAPACITY_REACHED lines each, 168 in one second, every one a frame that met the queue its
 *              previous frame had filled). camp_hull_make_fits keeps a make whole inside one frame (register F1446):
 *              a window of exactly 32 corners cut 15 of the 18 makes of the run 2026-12-01 21:38 in two (21 and 11,
 *              24 and 8), so IngleHostHullSystem named each of them in two passes, 66 lines for 18 makes.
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

#include <cstdint>

namespace ase::adp::godot {

/** The corners one frame files, as indices in the order of the loads: `begin` up to `end`, end excluded. `last` says
 *  the window reaches the last corner, so the hulls stand filed once its corners went out without a full queue. */
struct CampHullFrame {
    uint64_t begin = 0;  // the first corner of the frame, the first one the port has not taken
    uint64_t end = 0;    // one past the last corner of the frame
    bool last = false;   // the frame reaches the last corner of the camp
};

/** The corners a frame files: from `taken`, at most `room` of them, never past `total`. A `taken` at or past `total`
 *  is an empty last window. */
CampHullFrame camp_hull_frame(uint64_t taken, uint64_t total, uint64_t room);

/** Whether a frame may file corners: always before the first corner was taken, afterwards only when the host ticks
 *  counted now (`tick_now`) differ from those counted when the camp last filed (`filed_tick`), so a host tick drained
 *  the queue between the two frames. */
bool camp_hull_due(uint64_t taken, uint64_t filed_tick, uint64_t tick_now);

/** Whether the make whose first corner is `first` and which holds `corners` corners goes out in `frame`: whole before
 *  the end of the frame, or as the first make of the frame, which a make larger than the room needs to go out in
 *  pieces, or as the rest of a make an earlier frame began. Any other make waits whole for the next frame. */
bool camp_hull_make_fits(const CampHullFrame& frame, uint64_t first, uint64_t corners);

/** The line one frame of the camp writes about bodies that wait for a measured place (register B1633). A body waits
 *  while the height of its patch is not measured yet (ase-terrain has not levelled the disc, the patch port leaves y
 *  NaN) or its own place or turn is not finite; VivariumView::follow_camp draws it not and counts it. One line when
 *  a wait begins, one when the number of waiting bodies changes, one when it ends, never one per frame. */
struct CampWaitLine {
    bool begins = false;   // the first frame of a wait
    bool changes = false;  // a frame inside a wait whose number of waiting bodies differs from the frame before
    bool ends = false;     // the first frame without a waiting body after a wait
    uint64_t frames = 0;   // the frames the wait has stood, this one included; at its end the frames it stood
    uint32_t last = 0;     // the waiting bodies of the frame before; at its end those of its last frame
};

/** Counts one frame with `waiting` bodies that wait; `frames` and `last` are the wait so far, held in
 *  VivariumCampState, and are updated here. Returns which line the frame writes. */
CampWaitLine camp_wait_step(uint64_t& frames, uint32_t& last, uint32_t waiting);

}  // namespace ase::adp::godot
