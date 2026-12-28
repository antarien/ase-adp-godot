/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_read_resource_manager.cpp
 * @brief       GodotHostResourceManager read - the port helpers every snapshot read of the host shares
 * @description The bodies of the helpers godot_host_read_resource_manager.hpp declares: every record a port holds,
 *              a refused record that names itself, a whole number as a code, and the stage positions of the stage
 *              record. They stood in the anonymous namespace of godot_host_resource_manager.cpp; the split of that
 *              source by purpose (register D3291) lays them here, every body and comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   Host thread (read_*)         Kernel host (ports)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ snapshot_all() │ ───────> │ KernelEmbeddedHost::snapshot       │
 *   │ refuse_record()│ ───────> │ KernelEmbeddedHost::note           │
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

#include "godot_host_read_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>  // whole: a value that is a whole number
#include <ase/adp/godot/host/types.hpp>         // GODOT_LOG_SOURCE
#include <ase/adp/godot/patch/types.hpp>        // GODOT_CODE_UNKNOWN, GODOT_STAGE_COUNT
#include <ase/adp/godot/port/plant/types.hpp>   // GODOT_KEY_STGE_*: the keys of the stage record
#include <ase/utils/strops.hpp>                 // str_equal

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostRecord;

/** A whole number below `count` as a code; GODOT_CODE_UNKNOWN for anything else. */
uint8_t code_of(double value, uint8_t count) {
    if (!whole(value) || value >= static_cast<double>(count)) {
        return GODOT_CODE_UNKNOWN;
    }
    return static_cast<uint8_t>(value);
}

/**
 * THE STAGE POSITIONS, a fixed mapping of this file (usecase:101635 - show the plant stage, D2455): the key of
 * the stage record each position of VivariumPatchView::stage is read under, in the order seed, sprout, grow,
 * mature; nullptr outside them. The position orders the tables of the view (words, colours, scales); the codes
 * behind the keys are ase-plant's, and no number of them stands in this adapter.
 */
const char* stage_key(uint8_t position) {
    const char* const keys[GODOT_STAGE_COUNT] = {GODOT_KEY_STGE_SEED, GODOT_KEY_STGE_SPRT, GODOT_KEY_STGE_GROW,
                                                 GODOT_KEY_STGE_MTUR};
    return position < GODOT_STAGE_COUNT ? keys[position] : nullptr;
}

/** Whether a stage position is read under `key` of the stage record. */
bool stage_named(uint8_t position, const char* key) {
    const char* named = stage_key(position);
    return named != nullptr && ase::utils::str_equal(named, key, ase::kernel::HostKeyBytes);
}

/** Every record the port holds; the buffer grows once to the port's own answer. */
HostStatus snapshot_all(KernelEmbeddedHost& host, const std::string& port,
                        std::vector<KernelHostRecord>& records, uint32_t& written) {
    uint32_t required = 0u;
    written = 0u;
    if (records.empty()) {
        records.assign(ase::kernel::HostRecordsMax, KernelHostRecord{});
    }
    HostStatus status = host.snapshot(port.c_str(), records.data(), static_cast<uint32_t>(records.size()),
                                      &written, &required);
    if (status == ase::kernel::HostStatusCapacity) {
        records.assign(required, KernelHostRecord{});
        status = host.snapshot(port.c_str(), records.data(), static_cast<uint32_t>(records.size()),
                               &written, &required);
    }
    return status;
}

/**
 * A refused record names itself. Every check of a snapshot read that refuses the frame notes its port,
 * the object id of the record and the check it failed before it hands InvalidArgument back; fail()
 * alone can only say that the snapshot was refused, never which of the reads refused it.
 */
HostStatus refuse_record(KernelEmbeddedHost& host, const std::string& port, uint32_t object_id,
                         const char* check) {
    std::string line = "snapshot refused at port ";
    line += port;
    line += " object ";
    line += std::to_string(object_id);
    line += ": ";
    line += check;
    (void)host.note(GODOT_LOG_SOURCE, line.c_str());
    return ase::kernel::HostStatusInvalidArgument;
}

/** The record of a port that carries the given object id; nullptr when the set has none. */
const KernelHostRecord* record_of(const std::vector<KernelHostRecord>& records, uint32_t written, uint32_t object_id) {
    for (uint32_t i = 0u; i < written; ++i) {
        if (records[i].object_id == object_id) {
            return &records[i];
        }
    }
    return nullptr;
}

}  // namespace ase::adp::godot
