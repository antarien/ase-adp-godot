#pragma once

/**
 * ASE GODOT ADAPTER - HOST ANSWERS
 *
 * @file        godot_host_answers.hpp
 * @brief       GodotHostAnswers - what the host's own thread answers the main thread between its ticks
 * @description The host refuses every call from a thread other than its creator's, so while the host ticks on a thread
 *              of its own the main thread reads these answers, which the host's thread reads after every tick and hands
 *              over with the views (P0749, host clock in the picture). One purpose of godot_host_views_class.hpp, cut
 *              off it by purpose (the header ratchet, WRFL_ASE_TIER_WIPE).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/**
 * What the main thread asks of the host and the host's own thread answers between its ticks (P0749, host clock in the
 * picture): the host refuses every call from a thread other than its creator's, so while the host ticks on a thread of
 * its own the main thread never touches it - it reads these answers, which the host's thread reads after every tick
 * and hands over with the views.
 */
struct GodotHostAnswers {
    bool                  present = false;       // a host stands, running or kept stopped for its log
    bool                  running = false;       // KernelEmbeddedHost::state() == HostStateRunning
    uint32_t              system_count = 0;      // KernelEmbeddedHost::system_count
    uint32_t              unit_count = 0;        // KernelEmbeddedHost::unit_count
    bool                  ticked_known = false;  // ticked_seconds answered Ok
    double                ticked_s = 0.0;        // KernelEmbeddedHost::ticked_seconds
    std::vector<uint64_t> schedule_runs;         // runs of every schedule, index = KernelEmbeddedHost::schedule_name
    std::vector<uint8_t>  schedule_known;        // 1 where schedule_runs answered Ok for that index
    std::unordered_map<std::string, bool> ports; // has_port of every port the main thread may ask for, by name
};

}  // namespace ase::adp::godot
