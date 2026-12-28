/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_unit_resource_manager.cpp
 * @brief       GodotHostResourceManager units - the first load of every unit of the bundle and its share
 * @description read_units reads the unit port of ase-hub until every unit of the bundle index ended its first load
 *              and its warm-up; get_units hands the views, units_ready says whether all are ready and units_share how
 *              far their load came, the start screen's two readers. They stood in godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3291, P2115) lays them here, every body unchanged.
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
 *   snapshot                     Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ read_units     │ <─────── │ hub.unit.v1, one record per unit   │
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
#include "godot_host_sky_resource_manager.hpp"     // sky_record: the record of one object id
#include "godot_host_thread_resource_manager.hpp"  // front_view

#include <ase/adp/godot/godot_host_bundle_info.hpp>             // VivariumBundleUnit
#include <ase/adp/godot/godot_host_record.hpp>                  // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_unit_view.hpp>               // VivariumUnitView, GODOT_UNIT_PORT, _KEY_*, unit_ready
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord, KernelEmbeddedHost

#include <cmath>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostRecord;

namespace {

/** true once `units` names at least one unit and each ended its first load and its warm-up. */
bool units_all_ready(const std::vector<VivariumUnitView>& units) {
    for (const VivariumUnitView& unit : units) {
        if (!unit_ready(unit)) {
            return false;
        }
    }
    return !units.empty();
}

}  // namespace

HostStatus GodotHostResourceManager::read_units() {
    // THE FIRST LOAD OF EVERY UNIT (usecase:100387): ase-hub publishes one record per loaded unit on the unit port,
    // its object id the id of the unit's name, its phase and the milliseconds its systems took. One view stands per
    // unit of the bundle index, in its order; a unit no record names stays pending. Once every one is ready the port
    // is read no more: the start screen is its only reader, and the running game pays nothing for it.
    if (units_.size() != bundle_.units.size()) {
        units_.clear();
        units_.reserve(bundle_.units.size());
        for (const VivariumBundleUnit& unit : bundle_.units) {
            VivariumUnitView view;
            view.object_id = KernelEmbeddedHost::name_id(unit.unit.c_str());
            units_.push_back(view);
        }
    }
    if (units_all_ready(units_) || !port_offered(GODOT_UNIT_PORT)) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, GODOT_UNIT_PORT, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    for (VivariumUnitView& view : units_) {
        const KernelHostRecord* record = sky_record(organ_records_, written, view.object_id);
        if (record == nullptr) {
            continue;
        }
        const double phase = record_value(*record, GODOT_UNIT_KEY_PHASE);
        const double ms = record_value(*record, GODOT_UNIT_KEY_MS);
        if (!whole(phase) || !std::isfinite(ms)) {
            return refuse_record(*host_, GODOT_UNIT_PORT, record->object_id, "unit load phase or time out of range");
        }
        VivariumUnitPhases phases;
        struct {
            const char* key;
            uint32_t*   out;
        } const numbers[] = {
            {GODOT_UNIT_KEY_PENDING, &phases.pending}, {GODOT_UNIT_KEY_INIT, &phases.init},
            {GODOT_UNIT_KEY_PRELOAD, &phases.preload}, {GODOT_UNIT_KEY_WARMUP, &phases.warmup},
            {GODOT_UNIT_KEY_READY, &phases.ready},
        };
        for (const auto& number : numbers) {
            const double value = record_value(*record, number.key);
            if (!whole(value)) {
                return refuse_record(*host_, GODOT_UNIT_PORT, record->object_id, "unit phase number out of range");
            }
            *number.out = static_cast<uint32_t>(value);
        }
        view.phase = static_cast<uint32_t>(phase);
        view.ms = ms;
        view.phases = phases;
    }
    return ase::kernel::HostStatusOk;
}

/**
 * The first load of every unit of the bundle, one view per unit in the order of the bundle index, as the unit port
 * showed it; read until every one is ready. Empty before the first read and without the port.
 */
const std::vector<VivariumUnitView>& GodotHostResourceManager::get_units() const {
    return front_view(worker_, units_, &GodotHostViews::units_);
}

/** true once every unit of the bundle has ended its first load and its warm-up. */
bool GodotHostResourceManager::units_ready() const {
    return units_all_ready(get_units());
}

/** The share of the units' first load that is over, 0 to 1: each unit counts its phase over the ready one. */
double GodotHostResourceManager::units_share() const {
    const std::vector<VivariumUnitView>& units = get_units();
    if (units.empty()) {
        return 0.0;
    }
    double phases = 0.0;
    for (const VivariumUnitView& unit : units) {
        phases += unit_load_share(unit.phases, unit.phase);
    }
    return phases / static_cast<double>(units.size());
}

}  // namespace ase::adp::godot
