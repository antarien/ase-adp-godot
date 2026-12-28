/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_stream_resource_manager.cpp
 * @brief       GodotHostResourceManager streams - reads the brooks of the stream port of ase-pl-water
 * @description read_streams reads one record per brook every snapshot and moves stream_generation only when the
 *              water differs, or at the first answered read; stream_view_of lays one record out as a view and
 *              same_streams compares two reads brook for brook. They stood in godot_host_resource_manager.cpp; the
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
 *   snapshot                     Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ read_streams   │ <─────── │ the stream port of ase-pl-water    │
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
#include <ase/adp/godot/godot_host_stream_view.hpp>             // VivariumStreamView: one brook
#include <ase/adp/godot/port/ground/types.hpp>                  // GODOT_KEY_END_X, _HALF, _WATER_DEPTH, ...: the brook keys
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_X, GODOT_KEY_Z: the place keys
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * One stream record as a view. false for a record that misses one of the eight keys the stream port writes for
 * every brook it names (ase-pl-water, WaterHostStrmExptSystem). The groundwater beside the bed (B0286) is read
 * from its own two keys and fails no record: the plugin files them only while ase-gis has mapped the cell at the
 * start of the bed (N0484: layer GIS_LYR_HYD_LEVEL, answered as GIS_HYD_CELL_LEVEL); before, record_value gives
 * NaN, the fields keep it, and the view's bridge logs the gap on its edge (VivariumView::follow_scene).
 */
bool stream_view_of(const KernelHostRecord& record, VivariumStreamView& out) {
    constexpr const char* KEY_GROUNDWATER_LEVEL = "groundwater_level_m";  // FLORA_HOST_KEY_GNDW_LEVEL: GIS_HYD_CELL_LEVEL, world metres above NN0
    constexpr const char* KEY_GROUNDWATER_REACH = "groundwater_reach_m";  // FLORA_HOST_KEY_GNDW_REACH: HYD_CONST_GNDW_REACH, metres
    out = VivariumStreamView{};
    out.object_id = record.object_id;
    out.x = record_value(record, GODOT_KEY_X);
    out.z = record_value(record, GODOT_KEY_Z);
    out.end_x = record_value(record, GODOT_KEY_END_X);
    out.end_z = record_value(record, GODOT_KEY_END_Z);
    out.half_m = record_value(record, GODOT_KEY_HALF);
    out.depth_m = record_value(record, GODOT_KEY_WATER_DEPTH);
    out.velocity_m_s = record_value(record, GODOT_KEY_VELOCITY);
    out.discharge_m3_s = record_value(record, GODOT_KEY_DISCHARGE);
    out.groundwater_level_m = record_value(record, KEY_GROUNDWATER_LEVEL);
    out.groundwater_reach_m = record_value(record, KEY_GROUNDWATER_REACH);
    return std::isfinite(out.x) && std::isfinite(out.z) && std::isfinite(out.end_x) && std::isfinite(out.end_z) &&
           std::isfinite(out.half_m) && std::isfinite(out.depth_m) && std::isfinite(out.velocity_m_s) &&
           std::isfinite(out.discharge_m3_s);
}

/**
 * Whether two reads of the stream port carry the same water, brook for brook in port order. The groundwater pair
 * is NaN while the port carries none, and NaN equals nothing, so two reads without it count as the same there;
 * otherwise every read would be a change and the water table would be laid again each frame.
 */
bool same_streams(const std::vector<VivariumStreamView>& read, const std::vector<VivariumStreamView>& held) {
    if (read.size() != held.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < read.size(); ++i) {
        const bool level_same = read[i].groundwater_level_m == held[i].groundwater_level_m ||
                                (std::isnan(read[i].groundwater_level_m) && std::isnan(held[i].groundwater_level_m));
        const bool reach_same = read[i].groundwater_reach_m == held[i].groundwater_reach_m ||
                                (std::isnan(read[i].groundwater_reach_m) && std::isnan(held[i].groundwater_reach_m));
        if (read[i].object_id != held[i].object_id || read[i].x != held[i].x || read[i].z != held[i].z ||
            read[i].end_x != held[i].end_x || read[i].end_z != held[i].end_z || read[i].half_m != held[i].half_m ||
            read[i].depth_m != held[i].depth_m || read[i].velocity_m_s != held[i].velocity_m_s ||
            read[i].discharge_m3_s != held[i].discharge_m3_s || !level_same || !reach_same) {
            return false;
        }
    }
    return true;
}

}  // namespace

HostStatus GodotHostResourceManager::read_streams() {
    // A handful of records per snapshot, one per brook: read every time, and only water that differs moves
    // stream_generation, so the view lays the ribbon anew when ase-hydro changed it and not per frame. The
    // organ buffer is reused: the reads run one after the other in the same snapshot.
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.stream_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumStreamView> streams;
    streams.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumStreamView view;
        if (!stream_view_of(organ_records_[i], view)) {
            streams_.clear();
            return refuse_record(*host_, config_.stream_port, organ_records_[i].object_id,
                                 "brook water incomplete or out of range");
        }
        streams.push_back(view);
    }
    // THE FIRST READ IS A GENERATION OF ITS OWN (AC-AVT-ADP-GODOT-0013): a world whose brook set stays empty never
    // changes it, and a generation that never leaves 0 held scene_built and with it the start screen for good. From
    // the first answered snapshot on the set is known, empty or not; the water of a configured brook is waited on by
    // the brooks step of the start hold (streams against the brooks of the start file), never by this count.
    const bool changed = !same_streams(streams, streams_) || stream_generation_ == 0u;
    streams_ = std::move(streams);
    if (changed) {
        stream_generation_ += 1u;
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
