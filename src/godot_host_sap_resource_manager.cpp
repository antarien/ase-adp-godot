/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_sap_resource_manager.cpp
 * @brief       GodotHostResourceManager sap read - the tap of the birch on flora.sap.v1
 * @description GodotHostResourceManager::read_sap reads the one record ase-pl-flora files for the birch's tap each
 *              snapshot: whether it runs, the litres the bark vessel holds now and the litres it holds when full.
 *              The member stood in godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              D3291) lays it here, signature and body unchanged.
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
 *   read_snapshot()              Sap port (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ sap_           │ <─────── │ one tap record                     │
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
#include "godot_host_sap_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_sap_view.hpp>               // VivariumSapView

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

HostStatus GodotHostResourceManager::read_sap() {
    // THE SAP IS READ EVERY SNAPSHOT (N0457): ase-pl-flora files one record for the birch's tap on flora.sap.v1, whether
    // it runs, the litres the bark vessel holds now and the litres it holds when full; the vessel fills on the owner's
    // side, never in this adapter. A port not offered or no record filed leaves the sap unknown and the HUD's bridge
    // draws SHA's tap; a second record or a key that stands out of range is refused.
    sap_ = VivariumSapView{};
    if (config_.sap_port.empty() || !port_offered(config_.sap_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.sap_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written == 0u) {
        return ase::kernel::HostStatusOk;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.sap_port, organ_records_[1].object_id, "more than one sap record");
    }
    const auto& record = organ_records_[0];
    const double running = record_value(record, kSapKeyRunning);
    const double held_l = record_value(record, kSapKeyHeldL);
    const double cap_l = record_value(record, kSapKeyCapL);
    const bool flag = running == 0.0 || running == 1.0;
    if (!flag || !std::isfinite(held_l) || held_l < 0.0 || !std::isfinite(cap_l) || !(cap_l > 0.0)) {
        return refuse_record(*host_, config_.sap_port, record.object_id,
                             "sap incomplete: running 1 or 0, held_l from 0 and cap_l above 0 come together");
    }
    sap_.known = true;
    sap_.running = running == 1.0;
    sap_.held_l = held_l;
    sap_.cap_l = cap_l;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
