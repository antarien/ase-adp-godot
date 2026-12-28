/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_ground_resource_manager.cpp
 * @brief       GodotHostResourceManager ground reads - the ground material and loosened soil ports
 * @description GodotHostResourceManager::read_matl reads rust share, humus tint and ore tint of every owner on the
 *              ground from ptg.ground.matl.v1; GodotHostResourceManager::read_loose reads the compaction of every
 *              macro cell from terrain.loose.v1 into the raster of loosened soil. Both members stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays them here,
 *              signatures and bodies unchanged.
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
 *   read_snapshot()              Ground ports (ase-pl-ptg)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ matl_          │ <─────── │ ground material records            │
 *   │ loose_         │ <─────── │ loosened soil cells                │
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

#include <ase/adp/godot/godot_host_loose_view.hpp>             // VivariumLooseView
#include <ase/adp/godot/godot_host_matl_view.hpp>              // VivariumMatlView, VivariumMatlSpot
#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/loose/types.hpp>                       // GODOT_KEY_CPCT_SHARE, GODOT_KEY_CPCT_START
#include <ase/adp/godot/port/plant/types.hpp>                  // GODOT_KEY_CELL_M
#include <ase/adp/godot/port/record/types.hpp>                 // GODOT_KEY_X, GODOT_KEY_Z
#include <ase/math/math.hpp>                                   // ase::math::min, ase::math::max

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

HostStatus GodotHostResourceManager::read_matl() {
    // THE MATERIAL STATE OF THE GROUND IS READ EVERY SNAPSHOT (PLAN_ASE_AMAS UC-AMAS-29, AC-AVT-ADP-GODOT-0043):
    // ase-render-data files rust share, humus tint and ore tint of every owner as its row HUB_RND_MATL, and ase-pl-ptg
    // (PtgHostGrndMatlExptSystem) files one record per row on ptg.ground.matl.v1, object id = the owner, because the
    // drawing reads no hub. The adapter
    // keeps every record whose square lies on the ground (half above 0) as it came and computes no tint. A port not
    // offered leaves the view unknown; a record with a value missing or out of its range is left out of the paint
    // and never refuses the frame, so the ground stays drawn.
    matl_ = VivariumMatlView{};
    constexpr const char* kMatlPort = "ptg.ground.matl.v1";
    if (!host_ || !port_offered(kMatlPort)) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, kMatlPort, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    matl_.known = true;
    for (uint32_t i = 0u; i < written; ++i) {
        const auto& record = organ_records_[i];
        VivariumMatlSpot spot;
        spot.owner = record.object_id;
        spot.x = record_value(record, "x");
        spot.z = record_value(record, "z");
        spot.half = record_value(record, "half");
        spot.rust = record_value(record, "rust");    // HUB_RND_MATL_RUST
        spot.humus = record_value(record, "humus");  // HUB_RND_MATL_HUMUS
        spot.ore = record_value(record, "ore");      // HUB_RND_MATL_ORE
        const bool placed = std::isfinite(spot.x) && std::isfinite(spot.z) && std::isfinite(spot.half) && spot.half > 0.0;
        const bool tinted = std::isfinite(spot.rust) && spot.rust >= 0.0 && spot.rust <= 1.0 &&
                            std::isfinite(spot.humus) && spot.humus >= 0.0 && spot.humus <= 1.0 &&
                            std::isfinite(spot.ore) && spot.ore >= 0.0 && spot.ore <= 1.0;
        if (placed && tinted) {
            matl_.spots.push_back(spot);
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_loose() {
    // THE LOOSENED SOIL IS THE SOIL'S OWN, READ EVERY SNAPSHOT (N0456, m.html patchLoose): ase-terrain keeps the
    // compaction of every macro cell (TerrainStaMcroCpctComponent, ase-gis GIS_CAT_LITHO_CPCT), the spade lowers it,
    // rain settles it back, and its rows HUB_TERN_MCRO reach the host through ase-pl-ptg (PtgHostCpctExptSystem):
    // one record per cell on terrain.loose.v1 with the cell's centre x and z, its edge cell_m, cpct_share 0..1 and
    // cpct_start, the owner's compaction of undisturbed topsoil (TER_CONST_SOIL_CPCT_START) the rain settles a cell
    // back to. The looseness the HUD draws is how far the share lies below that start, (start - share) / start, 0
    // on untouched ground and on ground packed harder than it: measured 2026-11-25, the complement 1 - share read the
    // untouched ground at 0.43 as 0.57 loose and laid crumbs over the whole map. The adapter keeps the cells as the
    // grid they form and never computes a compaction. A port not offered or no record filed leaves the raster
    // unknown and the HUD's loose bridge draws the mockup's grid. Cells of different edges, a share out of 0..1, a
    // start share not above 0 and up to 1, a cell twice or a cell missing from the grid the records span is a broken
    // raster and refused.
    loose_ = VivariumLooseView{};
    if (config_.loose_port.empty() || !port_offered(config_.loose_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.loose_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written == 0u) {
        return ase::kernel::HostStatusOk;
    }
    const double cell_m = record_value(organ_records_[0], GODOT_KEY_CELL_M);
    if (!std::isfinite(cell_m) || !(cell_m > 0.0)) {
        return refuse_record(*host_, config_.loose_port, organ_records_[0].object_id, "loose cell without an edge");
    }
    double west_x = record_value(organ_records_[0], GODOT_KEY_X);
    double east_x = west_x;
    double south_z = record_value(organ_records_[0], GODOT_KEY_Z);
    double north_z = south_z;
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        const double x = record_value(record, GODOT_KEY_X);
        const double z = record_value(record, GODOT_KEY_Z);
        const double share = record_value(record, GODOT_KEY_CPCT_SHARE);
        const double start = record_value(record, GODOT_KEY_CPCT_START);
        if (!std::isfinite(x) || !std::isfinite(z) || record_value(record, GODOT_KEY_CELL_M) != cell_m ||
            !std::isfinite(share) || share < 0.0 || share > 1.0 || !std::isfinite(start) || !(start > 0.0) ||
            start > 1.0) {
            return refuse_record(*host_, config_.loose_port, record.object_id,
                                 "loose cell incomplete: x, z, the raster's cell_m, cpct_share 0..1 and cpct_start "
                                 "above 0 up to 1 come together");
        }
        west_x = ase::math::min(west_x, x);
        east_x = ase::math::max(east_x, x);
        south_z = ase::math::min(south_z, z);
        north_z = ase::math::max(north_z, z);
    }
    const int64_t columns = std::llround((east_x - west_x) / cell_m) + 1;
    const int64_t rows = std::llround((north_z - south_z) / cell_m) + 1;
    if (columns * rows != static_cast<int64_t>(written)) {
        return refuse_record(*host_, config_.loose_port, organ_records_[0].object_id,
                             "loose raster with gaps: every cell of its grid comes exactly once");
    }
    std::vector<double> loose(static_cast<size_t>(written), std::nan(""));
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        const int64_t column = std::llround((record_value(record, GODOT_KEY_X) - west_x) / cell_m);
        const int64_t row = std::llround((record_value(record, GODOT_KEY_Z) - south_z) / cell_m);
        const size_t cell = static_cast<size_t>(row * columns + column);
        if (!std::isnan(loose[cell])) {
            return refuse_record(*host_, config_.loose_port, record.object_id, "loose cell filed twice");
        }
        const double start = record_value(record, GODOT_KEY_CPCT_START);
        loose[cell] = ase::math::max(0.0, (start - record_value(record, GODOT_KEY_CPCT_SHARE)) / start);
    }
    loose_.known = true;
    loose_.loose = std::move(loose);
    loose_.columns = columns;
    loose_.rows = rows;
    loose_.west_x = west_x;
    loose_.south_z = south_z;
    loose_.cell_m = cell_m;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
