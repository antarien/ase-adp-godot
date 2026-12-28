#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_sky_resource_manager.hpp
 * @brief       GodotHostResourceManager sky - the readers of the sky port and the stars port records
 * @description The record lookup of the sky port, the view of its four records with every moon, comet, planet,
 *              companion, half, belt and shower, and the visible star set of the stars port. They stood in the
 *              anonymous namespace of godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              D3291, P2115) declares them here, private to the parts under src, read by
 *              GodotHostResourceManager::read_sky and read_stars in godot_host_sky_resource_manager.cpp and by
 *              read_units, every name, signature and comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_sky(), read_stars()     Sky ports (ase-pl-sky)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ sky_           │ <─────── │ sun, ambient, moon, comet records  │
 *   │ sky_.star      │ <─────── │ star records, turn record          │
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

#include <ase/adp/godot/godot_host_sky_view.hpp>  // VivariumSkyView, VivariumStarView
#include <ase/kernel/kernel_embedded_host.hpp>    // KernelHostRecord

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The record of one object id among the first `written` records of a snapshot; nullptr when absent. */
const ase::kernel::KernelHostRecord* sky_record(const std::vector<ase::kernel::KernelHostRecord>& records,
                                                uint32_t written, uint32_t id);
/** The four records of the sky port and its moons, comets, planets, companions, halves, belts and showers as one
 *  view; false for a set without one of the four records or with a broken one. */
bool sky_view_of(const std::vector<ase::kernel::KernelHostRecord>& records, uint32_t written, VivariumSkyView& out);
/** The visible star set out of the records of the stars port; false and out empty on any broken record. */
bool stars_view_of(const std::vector<ase::kernel::KernelHostRecord>& records, uint32_t written,
                   std::vector<VivariumStarView>& out);

}  // namespace ase::adp::godot
