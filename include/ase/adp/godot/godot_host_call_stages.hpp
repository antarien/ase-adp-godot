#pragma once

/**
 * ASE GODOT ADAPTER - HOST CALL STAGES
 *
 * @file        godot_host_call_stages.hpp
 * @brief       GodotHostCallStages - the stages of the last call of advance() on the main thread, nanoseconds
 * @description What the long frame watch logs as "frame call stages rose", read by
 *              GodotHostResourceManager::last_call_stages so a test can judge them (P2137). One purpose of
 *              godot_host_views_class.hpp, cut off it by purpose (the header ratchet, WRFL_ASE_TIER_WIPE): a reader of
 *              the stages includes this header and no view.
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

namespace ase::adp::godot {

/**
 * The stages of the last call of advance() on the main thread, nanoseconds (P2137): what the long frame watch logs as
 * "frame call stages rose", read by GodotHostResourceManager::last_call_stages so a test can judge them. All 0 on a
 * manager without a thread of its own, where advance() has no stages.
 */
struct GodotHostCallStages {
    uint32_t entry_ns = 0u;  // from entering the call to the mailboxes
    uint32_t lock_ns = 0u;   // filing the frames and emptying the ready slot
    uint32_t adopt_ns = 0u;  // adopt of a ready set, 0 in a call without one
    uint32_t swap_ns = 0u;   // the pointer swap after adopt, 0 in a call without one
    uint32_t head_ns = 0u;   // advance() before advance_handover: the draw clock (B2456)
    uint32_t tail_ns = 0u;   // advance() after advance_handover: the clock's drop (B2456)
};

}  // namespace ase::adp::godot
