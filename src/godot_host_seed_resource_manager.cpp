/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_seed_resource_manager.cpp
 * @brief       GodotHostResourceManager seeds and racks - the flying seeds and the laid tool racks of every snapshot
 * @description read_seeds reads the seed port of ase-pl-flora and read_racks the rack port of ase-pl-toolrack in
 *              every snapshot, each record through its view (seed_view_of, rack_view_of), and refuse a record that
 *              misses a key; get_seeds and get_racks hand the frame call the views of the set the front holds, and
 *              rack_offered says whether both rack ports stand. They stood in godot_host_resource_manager.cpp; the
 *              split of that source by purpose (register D3291, P2115) lays them here, every body unchanged.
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
 *   frame thread                 host thread (ase-kernel host)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ get_seeds      │ <─────── │ read_seeds: seed port of the flora │
 *   │ get_racks      │ <─────── │ read_racks: rack port of the rack  │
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

#include "godot_host_read_resource_manager.hpp"    // snapshot_all, refuse_record
#include "godot_host_thread_resource_manager.hpp"  // front_view, GodotHostViews

#include <ase/adp/godot/godot_host_rack_view.hpp>               // VivariumRackView
#include <ase/adp/godot/godot_host_record.hpp>                  // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_seed_view.hpp>               // VivariumSeedView
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_BODY, GODOT_KEY_X, _Y, _Z
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord

#include <cmath>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * One seed record as a view. false for a record that misses a key or carries a value that is no finite
 * number: the seed port writes body, x, y and z of every seed (ase-pl-flora, FloraHostSeedExptSystem), so a
 * gap is a broken port, never a seed drawn at the stem base.
 */
bool seed_view_of(const KernelHostRecord& record, VivariumSeedView& out) {
    out = VivariumSeedView{};
    out.object_id = record.object_id;
    const double body = record_value(record, GODOT_KEY_BODY);
    out.x = record_value(record, GODOT_KEY_X);
    out.y = record_value(record, GODOT_KEY_Y);
    out.z = record_value(record, GODOT_KEY_Z);
    if (!whole(body) || body > static_cast<double>(UINT32_MAX) || !std::isfinite(out.x) ||
        !std::isfinite(out.y) || !std::isfinite(out.z)) {
        return false;
    }
    out.body = static_cast<uint32_t>(body);
    return true;
}

/**
 * One rack record as a view. false for a record that misses a key or carries a value that is no finite
 * number: the rack port writes x, y and z of every rack (ase-pl-toolrack, ToolrackHostBodyExptSystem), so a
 * gap is a broken port, never a rack drawn at the stem foot.
 */
bool rack_view_of(const KernelHostRecord& record, VivariumRackView& out) {
    out = VivariumRackView{};
    out.object_id = record.object_id;
    out.x = record_value(record, GODOT_KEY_X);
    out.y = record_value(record, GODOT_KEY_Y);
    out.z = record_value(record, GODOT_KEY_Z);
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}

}  // namespace

HostStatus GodotHostResourceManager::read_seeds() {
    // THE SEEDS ARE READ EVERY SNAPSHOT. ase-physics moves a flying seed in every kinetic step and the plugin
    // lays the port anew in every Production run (FloraHostSeedExptSystem); no schedule count saves a read of
    // a set that changes every frame. An empty set is a scene without a shattered fruit stand, nothing broken.
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.seed_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    seeds_.clear();
    seeds_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumSeedView view;
        if (!seed_view_of(organ_records_[i], view)) {
            seeds_.clear();
            return refuse_record(*host_, config_.seed_port, organ_records_[i].object_id,
                                 "seed body incomplete or out of range");
        }
        seeds_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_racks() {
    // THE RACKS ARE READ EVERY SNAPSHOT (usecase:101625): ase-physics drops a laid rack in its kinetic steps and
    // ase-pl-toolrack lays the rack port anew in every Production run (ToolrackHostBodyExptSystem). A host
    // without the plugin offers no rack port: no rack, nothing broken.
    racks_.clear();
    if (!rack_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.toolrack_rack_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    racks_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumRackView view;
        if (!rack_view_of(organ_records_[i], view)) {
            racks_.clear();
            return refuse_record(*host_, config_.toolrack_rack_port, organ_records_[i].object_id,
                                 "rack body incomplete or out of range");
        }
        racks_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

/**
 * The seed bodies as the seed port showed them, read with every snapshot: ase-physics moves them in
 * every kinetic step, and a seed that came down keeps its place. Empty while no fruit stand shattered.
 */
const std::vector<VivariumSeedView>& GodotHostResourceManager::get_seeds() const {
    return front_view(worker_, seeds_, &GodotHostViews::seeds_);
}

/**
 * The tool rack bodies as the rack port showed them, read with every snapshot: ase-physics drops a laid
 * rack in its kinetic steps and keeps its rest place. Empty while no rack is laid or the host offers no
 * rack port.
 */
const std::vector<VivariumRackView>& GodotHostResourceManager::get_racks() const {
    return front_view(worker_, racks_, &GodotHostViews::racks_);
}

/** true when the running host offers both rack ports of the start configuration. */
bool GodotHostResourceManager::rack_offered() const {
    // both rack ports of the configuration, or none: a rack laid where it cannot be read is no rack
    return has_host() &&!config_.toolrack_scene_port.empty() && !config_.toolrack_rack_port.empty() &&
           port_offered(config_.toolrack_scene_port.c_str()) && port_offered(config_.toolrack_rack_port.c_str());
}

}  // namespace ase::adp::godot
