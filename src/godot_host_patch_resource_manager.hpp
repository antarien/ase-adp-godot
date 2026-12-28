#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_patch_resource_manager.hpp
 * @brief       GodotHostResourceManager patch reads - the patch ports one snapshot of the host reads first
 * @description Two reads at the head of GodotHostResourceManager::read_snapshot: the condition, stage and patch
 *              ports (read_patch_ports, godot_host_patch_resource_manager.cpp), then every port keyed by the
 *              patch (forecast, soil, stem, autumn, cap, level, canopy; read_patch_parts,
 *              godot_host_part_resource_manager.cpp). Each argument is the member of the manager it fills, under
 *              the member's own name, so the bodies are the ones that stood in read_snapshot of
 *              godot_host_resource_manager.cpp, unchanged (split by purpose, register D3291). Private to the parts
 *              under src; the public class header stays as it is.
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
 *   read_snapshot()              Patch ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ patches_       │ <─────── │ cond, stage, patch                 │
 *   │ caps_, lods_   │ <─────── │ forecast, soil, stem, cap, canopy  │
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

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // the views and the start configuration
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/** The condition, stage and patch ports of one snapshot, read into the patch views (read_snapshot, D3291). */
ase::kernel::HostStatus read_patch_ports(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                                         const VivariumStartConfig& config_,
                                         std::vector<ase::kernel::KernelHostRecord>& records_,
                                         std::unordered_map<uint32_t, VivariumPatchView>& patches_,
                                         std::unordered_map<uint32_t, uint32_t>& places_,
                                         std::unordered_map<uint32_t, VivariumPictureView>& pictures_);

/** Every port keyed by the patch, read onto the patch views read_patch_ports laid (read_snapshot, D3291). */
ase::kernel::HostStatus read_patch_parts(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                                         const VivariumStartConfig& config_,
                                         std::vector<ase::kernel::KernelHostRecord>& records_,
                                         std::unordered_map<uint32_t, VivariumPatchView>& patches_,
                                         std::unordered_map<uint32_t, uint32_t>& places_,
                                         std::unordered_map<uint32_t, VivariumPictureView>& pictures_,
                                         std::unordered_map<uint32_t, double>& grow_shorts_, uint64_t& soil_seen_,
                                         std::unordered_map<uint32_t, double>& caps_, uint64_t& cap_generation_,
                                         std::unordered_map<uint32_t, VivariumLodView>& lods_,
                                         std::unordered_map<uint32_t, VivariumCnpyView>& cnpys_,
                                         uint32_t& held_parts_);

}  // namespace ase::adp::godot
