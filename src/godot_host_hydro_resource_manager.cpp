/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_hydro_resource_manager.cpp
 * @brief       GodotHostResourceManager water views - brooks, currents, pits, groundwater, salt, lakes, seas, glaciers
 * @description The getters the frame thread reads the waters with: the brooks, the river currents, the dug pits, the
 *              groundwater and the salt of every chunk, the lake and pond bodies, the sea chunks and the glacier
 *              chunks, each with the generation that grows when its set differs from the last read. Each reads the
 *              set the front holds through front_view, or the manager's own store before the first. They stood in
 *              godot_host_look_resource_manager.cpp; the class header hands every function doc to its definition
 *              (register P2153, INST_ASE_LINT 8.1), and with the docs that part would pass the dedication floor, so
 *              the water getters take their own part, every body unchanged.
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
 *   host thread                  frame thread
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ handover set   │ ───────> │ front_view: get_streams, get_pits, │
 *   │ (back → front) │          │ get_lakes, get_glaciers            │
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

#include "godot_host_thread_resource_manager.hpp"  // front_view, GodotHostWorker: the set the front holds

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostViews

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The brooks with water as the stream port showed them, read with every snapshot. */
const std::vector<VivariumStreamView>& GodotHostResourceManager::get_streams() const {
    return front_view(worker_, streams_, &GodotHostViews::streams_);
}

/** Grows by one every time the water of a brook differs from the last read; the view lays it anew then. */
uint64_t GodotHostResourceManager::stream_generation() const {
    return front_view(worker_, stream_generation_, &GodotHostViews::stream_generation_);
}

/**
 * The river cells with flowing water as the current port of ase-pl-water showed them, read with every snapshot
 * once the plugin offers the port; empty before.
 */
const std::vector<VivariumCurrentView>& GodotHostResourceManager::get_currents() const {
    return front_view(worker_, currents_, &GodotHostViews::currents_);
}

/** Grows by one every time the current of a cell differs from the last read; the view lays it anew then. */
uint64_t GodotHostResourceManager::current_generation() const {
    return front_view(worker_, current_generation_, &GodotHostViews::current_generation_);
}

/**
 * The dug pits with their water as the pit port of ase-pl-hydrogeology showed them, read with every snapshot
 * once the plugin offers the port; empty before.
 */
const std::vector<VivariumPitView>& GodotHostResourceManager::get_pits() const {
    return front_view(worker_, pits_, &GodotHostViews::pits_);
}

/** Grows by one every time the water of a pit differs from the last read; the view lays it anew then. */
uint64_t GodotHostResourceManager::pit_generation() const {
    return front_view(worker_, pit_generation_, &GodotHostViews::pit_generation_);
}

/**
 * The groundwater of every chunk as the groundwater port of ase-pl-hydrogeology showed it, read with every
 * snapshot once the plugin offers the port; empty before.
 */
const std::vector<VivariumGroundwaterView>& GodotHostResourceManager::get_groundwater() const {
    return front_view(worker_, groundwater_, &GodotHostViews::groundwater_);
}

/** Grows by one every time the groundwater of a chunk differs from the last read. */
uint64_t GodotHostResourceManager::groundwater_generation() const {
    return front_view(worker_, groundwater_generation_, &GodotHostViews::groundwater_generation_);
}

/**
 * The salt of every chunk as the salt port of ase-pl-hydrogeology showed it (H.9, I-4): water half, soil half
 * and sum, read with every snapshot once the plugin offers the port; empty before.
 */
const std::vector<VivariumSaltView>& GodotHostResourceManager::get_salt() const {
    return front_view(worker_, salt_, &GodotHostViews::salt_);
}

/** Grows by one every time the salt of a chunk differs from the last read. */
uint64_t GodotHostResourceManager::salt_generation() const {
    return front_view(worker_, salt_generation_, &GodotHostViews::salt_generation_);
}

/**
 * The lake and pond bodies as the lake port of ase-pl-water showed them (H.13): one box per standing body with its
 * depth and kind code, read with every snapshot once the plugin offers the port; empty before.
 */
const std::vector<VivariumLakeView>& GodotHostResourceManager::get_lakes() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).get_lakes();
}

/** Grows by one every time a lake or pond body differs from the last read. */
uint64_t GodotHostResourceManager::lake_generation() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).lake_generation();
}

/** The salt chunks of the sea as the sea port of ase-pl-water showed them (H.13); empty before the port stands. */
const std::vector<VivariumSeaView>& GodotHostResourceManager::get_seas() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).get_seas();
}

/** Grows by one every time a sea chunk differs from the last read. */
uint64_t GodotHostResourceManager::sea_generation() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).sea_generation();
}

/** The chunks with glacier ice as the glacier port of ase-pl-water showed them (H.13); empty before the port stands. */
const std::vector<VivariumGlacierView>& GodotHostResourceManager::get_glaciers() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).get_glaciers();
}

/** Grows by one every time a glacier chunk differs from the last read. */
uint64_t GodotHostResourceManager::glacier_generation() const {
    return front_view(worker_, water_kinds_, &GodotHostViews::water_kinds_).glacier_generation();
}

}  // namespace ase::adp::godot
