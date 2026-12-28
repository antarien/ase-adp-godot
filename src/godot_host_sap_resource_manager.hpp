#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_sap_resource_manager.hpp
 * @brief       GodotHostResourceManager sap - the keys of the sap record of the birch's tap
 * @description The keys of the one record ase-pl-flora files for the birch's tap on flora.sap.v1. They stood in the
 *              anonymous namespace of godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              D3291) declares them here, private to the parts under src, read by
 *              GodotHostResourceManager::read_sap in godot_host_sap_resource_manager.cpp, every name, value and
 *              comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_sap()                   Sap port (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ sap_           │ <─────── │ running, held_l, cap_l             │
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

namespace ase::adp::godot {

/**
 * THE KEYS OF THE SAP PORT (N0457): one record for the birch's tap, whether it runs, the litres the bark vessel
 * holds now and the litres it holds when full. Only this unit reads them, so they stand here and not in types.hpp.
 */
inline constexpr const char* kSapKeyRunning = "running";              // sap record: 1 while the tap in the birch runs, else 0
inline constexpr const char* kSapKeyHeldL = "held_l";                 // sap record: litres in the bark vessel now, from 0
inline constexpr const char* kSapKeyCapL = "cap_l";                   // sap record: litres the vessel holds when full, above 0

}  // namespace ase::adp::godot
