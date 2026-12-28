#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_read_resource_manager.hpp
 * @brief       GodotHostResourceManager read - the port helpers every snapshot read of the host shares
 * @description The helpers each read of a port calls: every record a port holds, a refused record that names its
 *              port, object and check, a whole number as a code, and the stage positions of the stage record. They
 *              stood in the anonymous namespace of godot_host_resource_manager.cpp; the split of that source by
 *              purpose (register D3291) declares them here, private to the parts under src, and defines them in
 *              godot_host_read_resource_manager.cpp, every name, signature and comment unchanged.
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
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

#include <ase/kernel/kernel_embedded_host.hpp>  // KernelEmbeddedHost, KernelHostRecord, HostStatus

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

// THE PORT HELPERS OF EVERY READ: defined in godot_host_read_resource_manager.cpp

/** Every record the port holds; the buffer grows once to the port's own answer. */
ase::kernel::HostStatus snapshot_all(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                     std::vector<ase::kernel::KernelHostRecord>& records, uint32_t& written);
/** A refused record names its port, its object id and the check it failed, and hands InvalidArgument back. */
ase::kernel::HostStatus refuse_record(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                      uint32_t object_id, const char* check);
/** A whole number below `count` as a code; GODOT_CODE_UNKNOWN for anything else. */
uint8_t code_of(double value, uint8_t count);
/** The key of the stage record a stage position is read under; nullptr outside the positions (D2455). */
const char* stage_key(uint8_t position);
/** Whether a stage position is read under `key` of the stage record. */
bool stage_named(uint8_t position, const char* key);
/** The record of a port that carries the given object id; nullptr when the set has none. */
const ase::kernel::KernelHostRecord* record_of(const std::vector<ase::kernel::KernelHostRecord>& records,
                                               uint32_t written, uint32_t object_id);

}  // namespace ase::adp::godot
