/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_salt_resource_manager.cpp
 * @brief       GodotHostResourceManager salt - reads the salt of every chunk from the salt port of ase-pl-hydrogeology
 * @description read_salt reads one record per chunk once the plugin offers the port, moves salt_generation only when
 *              the salt differs and then tells the salt line; salt_view_of (declared in godot_salt_records.hpp)
 *              lays one record out as a view, same_salt compares two reads and note_salt writes the measuring
 *              line of the I-4 balance. They stood in godot_host_resource_manager.cpp; the split of that source by
 *              purpose (register D3291, P2115) lays them here, every body unchanged.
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
 *   │ read_salt      │ <─────── │ hydrogeology.salt.v1               │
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

#include "godot_host_read_resource_manager.hpp"  // snapshot_all, refuse_record

#include <ase/adp/godot/godot_host_record.hpp>                  // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_salt_records.hpp>                 // salt_view_of, VivariumSaltView: one salt chunk
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_SOURCE
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord, KernelEmbeddedHost
#include <ase/math/math.hpp>                                    // ase::math::floor: the whole chunk grid

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostRecord;

/**
 * One salt record as a view (H.9, I-4). false for a record without its chunk or with a half missing: the salt port
 * lays a record only where the ase-gis cell answered the water half, the soil half and their sum
 * (ase-pl-hydrogeology, HydrogeologyHostSlntExptSystem), so a record short of one is a broken port, never a gap.
 * Declared in godot_salt_records.hpp, so the host tests lay a hand-built record out the way read_salt does.
 */
bool salt_view_of(const KernelHostRecord& record, VivariumSaltView& out) {
    constexpr const char* KEY_CHUNK_X = "chunk_x";      // HYG_HOST_KEY_CHUNK_X: chunk grid X of the row
    constexpr const char* KEY_CHUNK_Z = "chunk_z";      // HYG_HOST_KEY_CHUNK_Z: chunk grid Z of the row
    constexpr const char* KEY_HYD = "salt_hyd_kg";      // HYG_HOST_KEY_SLNT_HYD: GIS_SLNT_CHK_HYD_KG, kg
    constexpr const char* KEY_SOIL = "salt_soil_kg";    // HYG_HOST_KEY_SLNT_SOIL: GIS_SLNT_CHK_SOIL_KG, kg
    constexpr const char* KEY_SUM = "salt_kg";          // HYG_HOST_KEY_SLNT_SUM: GIS_SLNT_CHK_KG, kg
    out = VivariumSaltView{};
    out.object_id = record.object_id;
    out.chunk_x = record_value(record, KEY_CHUNK_X);
    out.chunk_z = record_value(record, KEY_CHUNK_Z);
    out.hyd_kg = record_value(record, KEY_HYD);
    out.soil_kg = record_value(record, KEY_SOIL);
    out.sum_kg = record_value(record, KEY_SUM);
    const auto grid = [](double value) {
        return std::isfinite(value) && ase::math::floor(static_cast<float>(value)) == static_cast<float>(value);
    };
    return grid(out.chunk_x) && grid(out.chunk_z) && std::isfinite(out.hyd_kg) && std::isfinite(out.soil_kg) &&
           std::isfinite(out.sum_kg);
}

namespace {

/** Whether two reads of the salt port carry the same salt, chunk for chunk in port order. */
bool same_salt(const std::vector<VivariumSaltView>& read, const std::vector<VivariumSaltView>& held) {
    if (read.size() != held.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < read.size(); ++i) {
        if (read[i].object_id != held[i].object_id || read[i].chunk_x != held[i].chunk_x ||
            read[i].chunk_z != held[i].chunk_z || read[i].hyd_kg != held[i].hyd_kg ||
            read[i].soil_kg != held[i].soil_kg || read[i].sum_kg != held[i].sum_kg) {
            return false;
        }
    }
    return true;
}

/**
 * The measuring point of a changed salt read (H.9, I-4): how many chunks the port carries and the three sums over
 * them, the water half, the soil half and the total ase-gis added. The I-4 balance of Seed 42 reads this line: the
 * total over the world stays constant while salt moves between water and soil, and the residue of total minus both
 * halves is the closing error of the addition. Nothing here feeds the image.
 */
void note_salt(KernelEmbeddedHost& host, const std::vector<VivariumSaltView>& salt) {
    double hyd_sum = 0.0;
    double soil_sum = 0.0;
    double total_sum = 0.0;
    for (const VivariumSaltView& chunk : salt) {
        hyd_sum += chunk.hyd_kg;
        soil_sum += chunk.soil_kg;
        total_sum += chunk.sum_kg;
    }
    std::string line = "salt chunks ";
    line += std::to_string(salt.size());
    line += " hyd_kg=";
    line += std::to_string(hyd_sum);
    line += " soil_kg=";
    line += std::to_string(soil_sum);
    line += " total_kg=";
    line += std::to_string(total_sum);
    line += " residue_kg=";
    line += std::to_string(total_sum - hyd_sum - soil_sum);
    (void)host.note(GODOT_LOG_SOURCE, line.c_str());
}

}  // namespace

HostStatus GodotHostResourceManager::read_salt() {
    // THE SALT OF EVERY CHUNK (H.9, I-4): ase-hydro owns the water half, ase-pedosphere the soil half, ase-gis adds
    // both under HUB_TERN_CHK and ase-pl-hydrogeology lays one record per chunk on hydrogeology.salt.v1. Read once
    // the plugin offers the port, as the groundwater.
    if (config_.salt_port.empty() || !port_offered(config_.salt_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.salt_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumSaltView> salt;
    salt.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumSaltView view;
        if (!salt_view_of(organ_records_[i], view)) {
            salt_.clear();
            return refuse_record(*host_, config_.salt_port, organ_records_[i].object_id, "salt without its chunk");
        }
        salt.push_back(view);
    }
    const bool changed = !same_salt(salt, salt_);
    salt_ = std::move(salt);
    if (changed) {
        salt_generation_ += 1u;
        note_salt(*host_, salt_);
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
