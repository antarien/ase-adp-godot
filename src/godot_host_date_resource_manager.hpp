#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_date_resource_manager.hpp
 * @brief       GodotHostResourceManager clock reads - the clock, seek, date, day, phase, season and pace ports
 * @description read_clock_ports: the clock record and the real record beside it, the seek bounds, the SURA date, the
 *              day, the day periods, the seasons and the pace, read into the clock view of the manager
 *              (godot_host_date_resource_manager.cpp). The view stays unknown (VivariumClockView::known false)
 *              while the clock port publishes no record, as read_snapshot ended there before. The arguments carry
 *              the members' own names; the port check of the manager comes as a function pointer with the manager
 *              as its context, so the body is the one that stood in read_snapshot of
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
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_snapshot()              Clock ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ clock_         │ <─────── │ clock, real, seek, date            │
 *   │                │ <─────── │ day, phase, season, pace           │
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

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // VivariumClockView, VivariumStartConfig
#include <ase/kernel/kernel_embedded_host.hpp>

#include <memory>

namespace ase::adp::godot {

/**
 * THE DAY OF THE YEAR in the day record (N0460, flora.day.v1): ase-pl-flora files it as FLORA_HOST_KEY_YEAR_DAY
 * from CAL_YEAR_DAY, the day of the VECTUM from 1. Only this unit reads it, so the key stands here and not in
 * types.hpp, which nearly every unit of the adapter includes.
 */
inline constexpr const char* kDayKeyYearDay = "year_day";

/** The port check of the manager: whether the port of the name is offered, asked of the manager given. */
using PortOfferedFn = bool (*)(const void* manager, const char* name);

/** The clock ports of one snapshot, read into the clock view; unknown while the clock port is empty (D3291). */
ase::kernel::HostStatus read_clock_ports(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                                         const VivariumStartConfig& config_, PortOfferedFn offered,
                                         const void* manager, VivariumClockView& clock_);

}  // namespace ase::adp::godot
