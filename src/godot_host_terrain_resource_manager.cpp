/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_terrain_resource_manager.cpp
 * @brief       GodotHostResourceManager terrain - reads the terrain samples, ground cells and ground mix of a run
 * @description read_terrain reads the terrain samples and the ground cells of the same snapshot once per run of
 *              GODOT_TERRAIN_SCHEDULE, joins the material mix of ase-pl-ptg by object id and moves
 *              terrain_generation only when the ground differs from the one the view holds. Its helpers
 *              ground_cell_view_of, mix_into, same_share and same_ground serve only this read. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, signatures and bodies unchanged.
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
 *   │ read_terrain   │ <─────── │ terrain port, ground cell port,    │
 *   │ (ground view)  │          │ ground mix port of the same run    │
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

#include <ase/adp/godot/godot_host_record.hpp>                  // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_terrain_view.hpp>            // VivariumTerrainView, VivariumGroundCellView
#include <ase/adp/godot/godot_terrain_samples.hpp>              // terrain_view_of
#include <ase/adp/godot/port/cell/types.hpp>                    // GODOT_KEY_CELL_KIND
#include <ase/adp/godot/port/ground/types.hpp>                  // GODOT_KEY_SW.., GODOT_TERRAIN_SCHEDULE, _READS_PER_RUN
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_BODY
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * One ground cell record as a view. false for a record that misses a key or names no whole object id:
 * the ground cell port writes the body and all four corners of every cell (ase-pl-ptg,
 * PtgHostGrndCellExptSystem).
 */
bool ground_cell_view_of(const KernelHostRecord& record, VivariumGroundCellView& out) {
    out = VivariumGroundCellView{};
    out.object_id = record.object_id;
    const double ids[6] = {record_value(record, GODOT_KEY_BODY), record_value(record, GODOT_KEY_SW),
                           record_value(record, GODOT_KEY_SE), record_value(record, GODOT_KEY_NE),
                           record_value(record, GODOT_KEY_NW), record_value(record, GODOT_KEY_CELL_KIND)};
    for (const double id : ids) {
        if (!whole(id) || id > static_cast<double>(UINT32_MAX)) {
            return false;
        }
    }
    out.body = static_cast<uint32_t>(ids[0]);
    out.sw = static_cast<uint32_t>(ids[1]);
    out.se = static_cast<uint32_t>(ids[2]);
    out.ne = static_cast<uint32_t>(ids[3]);
    out.nw = static_cast<uint32_t>(ids[4]);
    out.kind = static_cast<uint32_t>(ids[5]);
    return true;
}

/**
 * The material mix of one terrain sample, out of its record on the ground mix port (ase-pl-ptg, ptg.ground.mix.v1),
 * into the view of the same sample. A share the vertex never carried is missing from the record and stays NaN; the
 * view derives none of them, rock is what the three leave to one (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11).
 */
void mix_into(const KernelHostRecord& record, VivariumTerrainView& sample) {
    constexpr const char* KEY_SAND = "sand";    // PTG_HOST_KEY_SAND: PtgInpGrndMixComponent.sand, 0..1
    constexpr const char* KEY_GRASS = "grass";  // PTG_HOST_KEY_GRASS: PtgInpGrndMixComponent.grass, 0..1
    constexpr const char* KEY_DIRT = "dirt";    // PTG_HOST_KEY_DIRT: PtgInpGrndMixComponent.dirt, 0..1
    sample.sand = record_value(record, KEY_SAND);
    sample.grass = record_value(record, KEY_GRASS);
    sample.dirt = record_value(record, KEY_DIRT);
    // a gallery sample carries its wall pair and the rock of its chunk on the same record (PTG_HOST_KEY_WALL_U,
    // PTG_HOST_KEY_WALL_V, PTG_HOST_KEY_ROCK: PtgInpGrndCaveMatlComponent); a sample of the open ground has none
    constexpr const char* KEY_WALL_U = "wall_u";  // PtgInpGrndCaveMatlComponent.wu, metres along the edge
    constexpr const char* KEY_WALL_V = "wall_v";  // PtgInpGrndCaveMatlComponent.wv, metres of height
    constexpr const char* KEY_ROCK = "rock";      // PtgInpGrndCaveMatlComponent.rock, HUB_LITH_CHK_CLASS
    sample.wall_u = record_value(record, KEY_WALL_U);
    sample.wall_v = record_value(record, KEY_WALL_V);
    sample.rock = record_value(record, KEY_ROCK);
}

/** Whether two shares are the same share, a NaN (no mix record) equal to a NaN. */
bool same_share(double a, double b) {
    return (std::isnan(a) && std::isnan(b)) || a == b;
}

/**
 * Whether two reads of the terrain and ground cell ports carry the same ground, sample for sample and cell
 * for cell in port order. GODOT_TERRAIN_SCHEDULE runs whether ase-terrain changed a height or not, so a
 * read alone is no change: only a ground that differs moves terrain_generation, and the view rebuilds
 * its mesh and writes its `scene ground` line once per levelling or carved bed, never twice a second.
 */
bool same_ground(const std::vector<VivariumTerrainView>& samples, const std::vector<VivariumGroundCellView>& cells,
                 const std::vector<VivariumTerrainView>& held_samples,
                 const std::vector<VivariumGroundCellView>& held_cells) {
    if (samples.size() != held_samples.size() || cells.size() != held_cells.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < samples.size(); ++i) {
        const VivariumTerrainView& a = samples[i];
        const VivariumTerrainView& b = held_samples[i];
        if (a.object_id != b.object_id || a.body != b.body || a.x != b.x || a.z != b.z || a.height != b.height ||
            a.nx != b.nx || a.ny != b.ny || a.nz != b.nz || a.u != b.u || a.v != b.v ||
            !same_share(a.sand, b.sand) || !same_share(a.grass, b.grass) || !same_share(a.dirt, b.dirt) ||
            !same_share(a.wall_u, b.wall_u) || !same_share(a.wall_v, b.wall_v) || !same_share(a.rock, b.rock)) {
            return false;
        }
    }
    for (std::size_t i = 0u; i < cells.size(); ++i) {
        const VivariumGroundCellView& a = cells[i];
        const VivariumGroundCellView& b = held_cells[i];
        if (a.object_id != b.object_id || a.body != b.body || a.sw != b.sw || a.se != b.se || a.ne != b.ne ||
            a.nw != b.nw) {
            return false;
        }
    }
    return true;
}

}  // namespace

HostStatus GodotHostResourceManager::read_terrain() {
    // THE HEIGHTS CHANGE ONLY IN ONE SCHEDULE. ase-terrain publishes changed samples in
    // GODOT_TERRAIN_SCHEDULE; the plugin's sync system reads them in the Reception and the plugin lays them
    // on the port in the Production of the frame after - the same two reads per run as the organs. The organ
    // buffer is reused: both reads run one after the other in the same snapshot.
    uint64_t runs = 0u;
    const HostStatus counted = host_->schedule_runs(GODOT_TERRAIN_SCHEDULE, &runs);
    if (counted != ase::kernel::HostStatusOk) {
        return counted;
    }
    if (runs != terrain_runs_ || terrain_generation_ == 0u) {
        terrain_runs_ = runs;
        terrain_reads_due_ = GODOT_TERRAIN_READS_PER_RUN;
    }
    if (terrain_reads_due_ == 0u) {
        return ase::kernel::HostStatusOk;
    }
    terrain_reads_due_ -= 1u;
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.terrain_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumTerrainView> samples;
    samples.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumTerrainView view;
        if (!terrain_view_of(organ_records_[i], view)) {
            terrain_.clear();
            return refuse_record(*host_, config_.terrain_port, organ_records_[i].object_id,
                                 "terrain sample incomplete or out of range");
        }
        samples.push_back(view);
    }
    // the cells of the same ground, from the same snapshot: ase-render-data lays both in one Observation
    const HostStatus cells_read = snapshot_all(*host_, config_.ground_cell_port, organ_records_, written);
    if (cells_read != ase::kernel::HostStatusOk) {
        terrain_.clear();
        return cells_read;
    }
    std::vector<VivariumGroundCellView> cells;
    cells.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumGroundCellView view;
        if (!ground_cell_view_of(organ_records_[i], view)) {
            terrain_.clear();
            ground_cells_.clear();
            return refuse_record(*host_, config_.ground_cell_port, organ_records_[i].object_id,
                                 "ground cell incomplete or out of range");
        }
        cells.push_back(view);
    }
    // THE MATERIAL OF THE GROUND (03.11): ase-pl-ptg lays the shares of sand, grass and dirt of each sample on the
    // ground mix port under the sample's object id, since the terrain record holds no more values. Joined here by
    // object id, in one pass over each port, once the plugin offers the port; a sample without a mix record keeps
    // NaN, so the ground shader splats only where ase-render-data computed a mix.
    if (!config_.ground_mix_port.empty() && port_offered(config_.ground_mix_port.c_str())) {
        std::unordered_map<uint32_t, std::size_t> sample_at;
        sample_at.reserve(samples.size());
        for (std::size_t i = 0u; i < samples.size(); ++i) {
            sample_at.emplace(samples[i].object_id, i);
        }
        uint32_t mixed = 0u;
        const HostStatus mix_read = snapshot_all(*host_, config_.ground_mix_port, organ_records_, mixed);
        if (mix_read != ase::kernel::HostStatusOk) {
            terrain_.clear();
            ground_cells_.clear();
            return mix_read;
        }
        for (uint32_t i = 0u; i < mixed; ++i) {
            const auto found = sample_at.find(organ_records_[i].object_id);
            if (found != sample_at.end()) {
                mix_into(organ_records_[i], samples[found->second]);
            }
        }
    }
    // a read that carries the ground the view already holds is no change (same_ground)
    const bool changed = !same_ground(samples, cells, terrain_, ground_cells_);
    terrain_ = std::move(samples);
    ground_cells_ = std::move(cells);
    if (changed) {
        terrain_generation_ += 1u;
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
