/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW CAMP: THE HULL CORNERS OF ONE FRAME
 *
 * @file        godot_vivarium_camp_hull.cpp
 * @brief       The window of hull corners one frame files on ingle.hull.v1, never more than the port queue holds
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1467: camp_hull_frame of godot_vivarium_camp_hull.hpp. The
 *              window begins at the first corner the port has not taken and holds at most the room of the queue, so
 *              a frame never files a corner the queue cannot hold; a refusal then stands only where the host left
 *              the queue undrained.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_068
 * @category    ecs/module
 * @usecase     usecase:5436 - kindle fire
 * @actor       Funken (FNKN)
 * @register    B1467
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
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

}  // namespace ase::adp::godot
