#pragma once

/**
 * ASE GODOT ADAPTER - HOST UNIT VIEW
 *
 * @file        godot_host_unit_view.hpp
 * @brief       One loaded unit of the embedded host as the last snapshot of the port hub.unit.v1 showed it
 * @description What GodotHostResourceManager reads of every unit the kernel loaded (ase-hub, HubHostUnitPubSystem):
 *              how far its first load is, how many milliseconds its systems took, and the five phase numbers of
 *              ase-hub (HUB_CONST_KRN_UNIT_PHS_PEND to _RDY), which every record carries: the adapter holds no phase
 *              number of its own. The start screen draws one cell per unit from it and lifts only once all are ready;
 *              the view computes none of the values. The same record stands in both modes of the start, OFFLINE with
 *              the embedded kernel alone and ONLINE beside a world server.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

// The port every host with ase-hub carries, as host.kinetic is the kernel's: a port of the engine, no choice of a client
constexpr const char* GODOT_UNIT_PORT = "hub.unit.v1";  // one record per loaded unit (ase-hub, HubHostUnitPubSystem)
constexpr const char* GODOT_UNIT_KEY_PHASE = "phase";   // how far the unit's first load is, one of its five phases
constexpr const char* GODOT_UNIT_KEY_MS = "ms";         // milliseconds the unit's systems took since the start
constexpr const char* GODOT_UNIT_KEY_PENDING = "pending";  // the number of the phase: none of its systems ran yet
constexpr const char* GODOT_UNIT_KEY_INIT = "init";        // the number of the phase: its start systems place its first state
constexpr const char* GODOT_UNIT_KEY_PRELOAD = "preload";  // the number of the phase: it loads what the start needs
constexpr const char* GODOT_UNIT_KEY_WARMUP = "warmup";    // the number of the phase: loaded, it runs to its working pace
constexpr const char* GODOT_UNIT_KEY_READY = "ready";      // the number of the phase: first load and warm-up are over

/** The five phase numbers of a unit as its record carries them; all the same until the port named the unit. */
struct VivariumUnitPhases {
    uint32_t pending = 0;  // none of its systems ran yet
    uint32_t init = 0;     // its start systems place its first state
    uint32_t preload = 0;  // it loads what the start needs
    uint32_t warmup = 0;   // loaded, it runs to its working pace
    uint32_t ready = 0;    // first load and warm-up are over
};

/** True once the port named the phases: each later one stands above the one before it. */
[[nodiscard]] inline bool unit_phases_named(const VivariumUnitPhases& phases) {
    return phases.pending < phases.init && phases.init < phases.preload && phases.preload < phases.warmup &&
           phases.warmup < phases.ready;
}

/** The share of its first load a unit in `phase` is through, 0 to 1; 0 until the port named the phases. */
[[nodiscard]] inline double unit_load_share(const VivariumUnitPhases& phases, uint32_t phase) {
    if (!unit_phases_named(phases) || phase <= phases.pending) {
        return 0.0;
    }
    if (phase >= phases.ready) {
        return 1.0;
    }
    return static_cast<double>(phase - phases.pending) / static_cast<double>(phases.ready - phases.pending);
}

/** One loaded unit and how far its first load is; a unit the port has not named yet stands before every phase. */
struct VivariumUnitView {
    uint32_t           object_id = 0;  // the id of the unit's name (KernelEmbeddedHost::name_id)
    uint32_t           phase = 0;      // one of its five phases
    double             ms = 0.0;       // milliseconds the systems of the unit took since the start
    VivariumUnitPhases phases;         // the numbers of the five phases
};

/** True once the first load and the warm-up of the unit are over. */
[[nodiscard]] inline bool unit_ready(const VivariumUnitView& unit) {
    return unit_phases_named(unit.phases) && unit.phase >= unit.phases.ready;
}

}  // namespace ase::adp::godot
