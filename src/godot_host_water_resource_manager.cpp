/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_water_resource_manager.cpp
 * @brief       GodotHostResourceManager water - reads the current, pit and groundwater ports and tells the groundwater line
 * @description read_currents reads the river current of ase-pl-water and joins what its water carries, read_pits the
 *              water of the dug pits and read_groundwater the groundwater of every chunk of ase-pl-hydrogeology;
 *              each moves its generation only when the water differs. same_groundwater_line and groundwater_line,
 *              declared in godot_groundwater_line.hpp, give the measuring line of the groundwater port. The brooks
 *              stand in godot_host_stream_resource_manager.cpp and the salt in godot_host_salt_resource_manager.cpp. They stood
 *              in godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115)
 *              lays them here with the helpers only they call, every body unchanged.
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
 *   │ read_currents  │ <─────── │ water.current.v1, quality port     │
 *   │ read_pits      │ <─────── │ hydrogeology.pit.v1                │
 *   │ read_ground... │ <─────── │ hydrogeology.groundwater.v1        │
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

#include <ase/adp/godot/godot_groundwater_line.hpp>             // same_groundwater_line, groundwater_line
#include <ase/adp/godot/godot_host_current_view.hpp>            // VivariumCurrentView: one current cell
#include <ase/adp/godot/godot_host_groundwater_view.hpp>        // VivariumGroundwaterView: one groundwater chunk
#include <ase/adp/godot/godot_host_pit_view.hpp>                // VivariumPitView: one dug pit
#include <ase/adp/godot/godot_host_record.hpp>                  // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_SOURCE
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord
#include <ase/math/math.hpp>                                    // ase::math::floor: the whole chunk grid

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * Whether two values of a water record are the same read. A value the ase-gis cell never answered is missing from
 * the record and stands NaN; NaN equals nothing, so two unanswered reads count as the same, or every read of a port
 * with an unanswered value would be a change and the view would lay its water anew each frame.
 */
bool same_water_value(double read, double held) {
    return read == held || (std::isnan(read) && std::isnan(held));
}

/**
 * One current record as a view. false for a record without its place: the current port lays curr_x and curr_z with
 * every record it lays (ase-pl-water, WaterHostCurrExptSystem). Depth, speed and the two direction shares come only
 * where the ase-gis cell answered them; a missing one stays NaN and fails no record.
 */
bool current_view_of(const KernelHostRecord& record, VivariumCurrentView& out) {
    constexpr const char* KEY_X = "curr_x";              // WATR_HOST_KEY_CURR_X: east of the cell centre, metres
    constexpr const char* KEY_Z = "curr_z";              // WATR_HOST_KEY_CURR_Z: north of the cell centre, metres
    constexpr const char* KEY_DEPTH = "curr_depth_m";    // WATR_HOST_KEY_CURR_DEPTH: GIS_HYD_CELL_CURR_DEPTH, metres
    constexpr const char* KEY_SPEED = "curr_speed_mps";  // WATR_HOST_KEY_CURR_SPEED: GIS_HYD_CELL_CURR_SPEED, m/s
    constexpr const char* KEY_EAST = "curr_east";        // WATR_HOST_KEY_CURR_EAST: GIS_HYD_CELL_CURR_EAST, -1 to 1
    constexpr const char* KEY_NORTH = "curr_north";      // WATR_HOST_KEY_CURR_NORTH: GIS_HYD_CELL_CURR_NORTH, -1 to 1
    constexpr const char* KEY_CHUNK = "curr_chunk_m";    // WATR_HOST_KEY_CURR_CHUNK: TER_CONST_CHUNK_SIZE, metres (H.13)
    out = VivariumCurrentView{};
    out.object_id = record.object_id;
    out.x = record_value(record, KEY_X);
    out.z = record_value(record, KEY_Z);
    out.depth_m = record_value(record, KEY_DEPTH);
    out.speed_m_s = record_value(record, KEY_SPEED);
    out.east = record_value(record, KEY_EAST);
    out.north = record_value(record, KEY_NORTH);
    out.chunk_m = record_value(record, KEY_CHUNK);
    // what the water carries comes from the quality port and is joined afterwards; until then it is unanswered
    out.bloom_kg_m3 = std::nan("");
    out.rot_kg_m3 = std::nan("");
    out.salt_kg_m3 = std::nan("");
    out.hue_deg = std::nan("");
    return std::isfinite(out.x) && std::isfinite(out.z);
}

/**
 * What the water of one current cell carries, out of its record on the quality port (ase-pl-water,
 * WaterHostCurrQltyExptSystem, D2508), into the view of the same cell. A value the ase-gis cell never answered is
 * missing from the record and stays NaN; the view computes none of them.
 */
void quality_into(const KernelHostRecord& record, VivariumCurrentView& cell) {
    constexpr const char* KEY_BLOOM = "curr_bloom_kg_m3";  // WATR_HOST_KEY_CURR_BLOOM: GIS_HYD_CELL_CURR_BLOOM, kg/m3
    constexpr const char* KEY_ROT = "curr_rot_kg_m3";      // WATR_HOST_KEY_CURR_ROT: GIS_HYD_CELL_CURR_ROT, kg/m3
    constexpr const char* KEY_SALT = "curr_salt_kg_m3";    // WATR_HOST_KEY_CURR_SALT: GIS_HYD_CELL_CURR_SALT, kg/m3
    constexpr const char* KEY_HUE = "curr_hue_deg";        // WATR_HOST_KEY_CURR_HUE: GIS_HYD_CELL_CURR_HUE, degrees
    cell.bloom_kg_m3 = record_value(record, KEY_BLOOM);
    cell.rot_kg_m3 = record_value(record, KEY_ROT);
    cell.salt_kg_m3 = record_value(record, KEY_SALT);
    cell.hue_deg = record_value(record, KEY_HUE);
}

/** Whether two reads of the current port carry the same water, cell for cell in port order. */
bool same_currents(const std::vector<VivariumCurrentView>& read, const std::vector<VivariumCurrentView>& held) {
    if (read.size() != held.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < read.size(); ++i) {
        if (read[i].object_id != held[i].object_id || read[i].x != held[i].x || read[i].z != held[i].z ||
            !same_water_value(read[i].depth_m, held[i].depth_m) ||
            !same_water_value(read[i].speed_m_s, held[i].speed_m_s) ||
            !same_water_value(read[i].east, held[i].east) || !same_water_value(read[i].north, held[i].north) ||
            !same_water_value(read[i].chunk_m, held[i].chunk_m) ||
            !same_water_value(read[i].bloom_kg_m3, held[i].bloom_kg_m3) ||
            !same_water_value(read[i].rot_kg_m3, held[i].rot_kg_m3) ||
            !same_water_value(read[i].salt_kg_m3, held[i].salt_kg_m3) ||
            !same_water_value(read[i].hue_deg, held[i].hue_deg)) {
            return false;
        }
    }
    return true;
}

/**
 * One pit record as a view. false for a record without its place: the pit port lays pit_x and pit_z with every
 * record it lays (ase-pl-hydrogeology, HydrogeologyHostPitExptSystem). The water over the floor, over the rim and
 * the ice on it come only where the ase-gis cell answered them; a missing one stays NaN and fails no record.
 */
bool pit_view_of(const KernelHostRecord& record, VivariumPitView& out) {
    constexpr const char* KEY_X = "pit_x";              // HYG_HOST_KEY_PIT_X: east of the pit centre, metres
    constexpr const char* KEY_Z = "pit_z";              // HYG_HOST_KEY_PIT_Z: north of the pit centre, metres
    constexpr const char* KEY_DEPTH = "pit_depth_m";    // HYG_HOST_KEY_PIT_DEPTH: GIS_HYD_CELL_PIT_DEPTH, metres
    constexpr const char* KEY_SPILL = "pit_spill_m3_s";  // HYG_HOST_KEY_PIT_SPILL: GIS_HYD_CELL_PIT_SPILL, m3/s
    constexpr const char* KEY_ICE = "pit_ice_m";        // HYG_HOST_KEY_PIT_ICE: GIS_HYD_CELL_PIT_ICE, metres (H.11)
    out = VivariumPitView{};
    out.object_id = record.object_id;
    out.x = record_value(record, KEY_X);
    out.z = record_value(record, KEY_Z);
    out.depth_m = record_value(record, KEY_DEPTH);
    out.spill_m3_s = record_value(record, KEY_SPILL);
    out.ice_m = record_value(record, KEY_ICE);
    return std::isfinite(out.x) && std::isfinite(out.z);
}

/** Whether two reads of the pit port carry the same water, pit for pit in port order. */
bool same_pits(const std::vector<VivariumPitView>& read, const std::vector<VivariumPitView>& held) {
    if (read.size() != held.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < read.size(); ++i) {
        if (read[i].object_id != held[i].object_id || read[i].x != held[i].x || read[i].z != held[i].z ||
            !same_water_value(read[i].depth_m, held[i].depth_m) ||
            !same_water_value(read[i].spill_m3_s, held[i].spill_m3_s) ||
            !same_water_value(read[i].ice_m, held[i].ice_m)) {
            return false;
        }
    }
    return true;
}

/**
 * One groundwater record as a view. false for a record without its chunk: the groundwater port lays the three grid
 * coordinates with every record it lays (ase-pl-hydrogeology, HydrogeologyHostGndwExptSystem). Table, standing
 * water, stock, bank flow and spring discharge come only where the ase-gis cell answered them; a missing one stays
 * NaN.
 */
bool groundwater_view_of(const KernelHostRecord& record, VivariumGroundwaterView& out) {
    constexpr const char* KEY_CHUNK_X = "chunk_x";  // HYG_HOST_KEY_CHUNK_X: chunk grid X of the row
    constexpr const char* KEY_CHUNK_Y = "chunk_y";  // HYG_HOST_KEY_CHUNK_Y: chunk grid Y of the row, the vertical slice
    constexpr const char* KEY_CHUNK_Z = "chunk_z";  // HYG_HOST_KEY_CHUNK_Z: chunk grid Z of the row
    constexpr const char* KEY_TABLE = "table_m";    // HYG_HOST_KEY_TABLE: water table below the mean ground, metres
    constexpr const char* KEY_DEPTH = "depth_m";    // HYG_HOST_KEY_DEPTH: standing water over the lowest ground, metres
    constexpr const char* KEY_STOCK = "stock_m3";   // HYG_HOST_KEY_STOCK: groundwater stock against the rest table, m3
    constexpr const char* KEY_BANK = "bank_m3_s";   // HYG_HOST_KEY_BANK: water the stock gives the brooks, m3/s
    constexpr const char* KEY_SPRN = "sprn_m3_s";   // HYG_HOST_KEY_SPRN: the spring's part of the bank, m3/s (H.2)
    out = VivariumGroundwaterView{};
    out.object_id = record.object_id;
    out.chunk_x = record_value(record, KEY_CHUNK_X);
    out.chunk_y = record_value(record, KEY_CHUNK_Y);
    out.chunk_z = record_value(record, KEY_CHUNK_Z);
    out.table_m = record_value(record, KEY_TABLE);
    out.depth_m = record_value(record, KEY_DEPTH);
    out.stock_m3 = record_value(record, KEY_STOCK);
    out.bank_m3_s = record_value(record, KEY_BANK);
    out.sprn_m3_s = record_value(record, KEY_SPRN);
    // a chunk grid coordinate is a signed whole number (types::chunk_id_to_coords), and whole() takes no negative
    // one; the grid stays far below 2^24, where ase::math::floor in float is exact
    const auto grid = [](double value) {
        return std::isfinite(value) && ase::math::floor(static_cast<float>(value)) == static_cast<float>(value);
    };
    return grid(out.chunk_x) && grid(out.chunk_y) && grid(out.chunk_z);
}

/** Whether two reads of the groundwater port carry the same water, chunk for chunk in port order. */
bool same_groundwater(const std::vector<VivariumGroundwaterView>& read,
                      const std::vector<VivariumGroundwaterView>& held) {
    if (read.size() != held.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < read.size(); ++i) {
        if (read[i].object_id != held[i].object_id || read[i].chunk_x != held[i].chunk_x ||
            read[i].chunk_y != held[i].chunk_y || read[i].chunk_z != held[i].chunk_z ||
            !same_water_value(read[i].table_m, held[i].table_m) ||
            !same_water_value(read[i].depth_m, held[i].depth_m) ||
            !same_water_value(read[i].stock_m3, held[i].stock_m3) ||
            !same_water_value(read[i].bank_m3_s, held[i].bank_m3_s) ||
            !same_water_value(read[i].sprn_m3_s, held[i].sprn_m3_s)) {
            return false;
        }
    }
    return true;
}

/**
 * The figures of the groundwater line (H.2, H.3): how many chunks the port carries, how many of them a spring runs
 * in and with how much water, and the highest and the deepest table among them. Counted from the records as they
 * came, a value the cell never answered (NaN) counts in no sum; nothing here feeds the image.
 */
void groundwater_figures(const std::vector<VivariumGroundwaterView>& groundwater, uint32_t& springs,
                         double& spring_sum, uint32_t& tables, double& table_high, double& table_deep) {
    springs = 0u;
    tables = 0u;
    spring_sum = 0.0;
    table_high = 0.0;
    table_deep = 0.0;
    for (const VivariumGroundwaterView& chunk : groundwater) {
        if (std::isfinite(chunk.sprn_m3_s) && chunk.sprn_m3_s > 0.0) {
            springs += 1u;
            spring_sum += chunk.sprn_m3_s;
        }
        if (std::isfinite(chunk.table_m)) {
            table_high = tables == 0u || chunk.table_m < table_high ? chunk.table_m : table_high;
            table_deep = tables == 0u || chunk.table_m > table_deep ? chunk.table_m : table_deep;
            tables += 1u;
        }
    }
}

}  // namespace

/**
 * Whether two groundwater reads give the same line (register F1526). The stock and the bank of a chunk move with every
 * water balance of ase-hydro, and a read in which only they moved is a changed read of the port, never a new line:
 * the line names chunks, springs, spring water, tables and table range, and changes when one of them does.
 */
bool same_groundwater_line(const std::vector<VivariumGroundwaterView>& read,
                           const std::vector<VivariumGroundwaterView>& held) {
    uint32_t springs_read = 0u;
    uint32_t springs_held = 0u;
    uint32_t tables_read = 0u;
    uint32_t tables_held = 0u;
    double spring_read = 0.0;
    double spring_held = 0.0;
    double high_read = 0.0;
    double high_held = 0.0;
    double deep_read = 0.0;
    double deep_held = 0.0;
    groundwater_figures(read, springs_read, spring_read, tables_read, high_read, deep_read);
    groundwater_figures(held, springs_held, spring_held, tables_held, high_held, deep_held);
    return read.size() == held.size() && springs_read == springs_held && tables_read == tables_held &&
           same_water_value(spring_read, spring_held) && same_water_value(high_read, high_held) &&
           same_water_value(deep_read, deep_held);
}

/**
 * The groundwater line of a read (H.2, H.3, register F1526): the figures it is told by, then the stock and the bank
 * of all chunks as this read carried them and the changed reads of the port so far. Between two lines the stock and
 * the bank moved in as many reads as their counts differ; a value the cell never answered counts in no sum.
 */
std::string groundwater_line(const std::vector<VivariumGroundwaterView>& groundwater, uint64_t changed_reads) {
    // Two parts tell this line: read_groundwater below whenever a figure of the read changed, and stop_host_thread
    // (godot_host_handover_resource_manager.cpp) once more when the host stops; both reach it through its
    // declaration in godot_groundwater_line.hpp.
    uint32_t springs = 0u;
    uint32_t tables = 0u;
    double spring_sum = 0.0;
    double table_high = 0.0;
    double table_deep = 0.0;
    groundwater_figures(groundwater, springs, spring_sum, tables, table_high, table_deep);
    double stock_sum = 0.0;
    double bank_sum = 0.0;
    for (const VivariumGroundwaterView& chunk : groundwater) {
        stock_sum += std::isfinite(chunk.stock_m3) ? chunk.stock_m3 : 0.0;
        bank_sum += std::isfinite(chunk.bank_m3_s) ? chunk.bank_m3_s : 0.0;
    }
    std::string line = "groundwater chunks ";
    line += std::to_string(groundwater.size());
    line += " springs ";
    line += std::to_string(springs);
    line += " spring_m3_s=";
    line += std::to_string(spring_sum);
    line += " tables ";
    line += std::to_string(tables);
    line += " table_m=";
    line += std::to_string(table_high);
    line += "..";
    line += std::to_string(table_deep);
    line += " stock_m3=";
    line += std::to_string(stock_sum);
    line += " bank_m3_s=";
    line += std::to_string(bank_sum);
    line += " changed_reads=";
    line += std::to_string(changed_reads);
    return line;
}

HostStatus GodotHostResourceManager::read_currents() {
    // THE RIVER CURRENT (PLAN_ASE_VIVARIUM_PHASE_10_HYDRO H.13): ase-hydro computes it per cell, ase-gis answers it and
    // ase-pl-water lays one record per current cell on water.current.v1. The port stands only once the plugin closed
    // its first set, so it is read once it is offered, and until then the view holds no current; that the start of
    // the view never waits on it keeps a plugin without its range rows from holding the whole scene. Only water that
    // differs moves current_generation, so the view lays it anew when ase-hydro changed it and not per frame.
    if (config_.current_port.empty() || !port_offered(config_.current_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.current_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumCurrentView> currents;
    currents.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumCurrentView view;
        if (!current_view_of(organ_records_[i], view)) {
            currents_.clear();
            return refuse_record(*host_, config_.current_port, organ_records_[i].object_id,
                                 "current cell without its place");
        }
        currents.push_back(view);
    }
    // WHAT THE WATER CARRIES (D2508): ase-pl-water lays the algae, rot and salt of each current cell on the quality
    // port under the same row id. Joined here by object id, in one pass over each port; a cell without a quality
    // record keeps NaN, so the lake shader draws no bloom where ase-hydro measured none.
    if (!config_.quality_port.empty() && port_offered(config_.quality_port.c_str())) {
        std::unordered_map<uint32_t, std::size_t> cell_at;
        cell_at.reserve(currents.size());
        for (std::size_t i = 0u; i < currents.size(); ++i) {
            cell_at.emplace(currents[i].object_id, i);
        }
        uint32_t carried = 0u;
        const HostStatus quality_status = snapshot_all(*host_, config_.quality_port, organ_records_, carried);
        if (quality_status != ase::kernel::HostStatusOk) {
            return quality_status;
        }
        for (uint32_t i = 0u; i < carried; ++i) {
            const auto found = cell_at.find(organ_records_[i].object_id);
            if (found != cell_at.end()) {
                quality_into(organ_records_[i], currents[found->second]);
            }
        }
    }
    const bool changed = !same_currents(currents, currents_);
    currents_ = std::move(currents);
    if (changed) {
        current_generation_ += 1u;
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_pits() {
    // THE WATER OF THE DUG PITS (H.4): ase-hydro computes it over the pit floor, ase-gis answers it and
    // ase-pl-hydrogeology lays one record per pit on hydrogeology.pit.v1. Read once the plugin offers the port, as the
    // current; the pit surface stands depth_m over the floor the ground of the view already carries.
    if (config_.pit_port.empty() || !port_offered(config_.pit_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.pit_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumPitView> pits;
    pits.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumPitView view;
        if (!pit_view_of(organ_records_[i], view)) {
            pits_.clear();
            return refuse_record(*host_, config_.pit_port, organ_records_[i].object_id, "pit without its place");
        }
        pits.push_back(view);
    }
    const bool changed = !same_pits(pits, pits_);
    pits_ = std::move(pits);
    if (changed) {
        pit_generation_ += 1u;
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_groundwater() {
    // THE GROUNDWATER OF EVERY CHUNK (H.3): ase-hydro computes table, standing water, stock and bank flow per chunk,
    // ase-gis answers them under HUB_TERN_CHK and ase-pl-hydrogeology lays one record per chunk on
    // hydrogeology.groundwater.v1. Read once the plugin offers the port, as the current.
    if (config_.groundwater_port.empty() || !port_offered(config_.groundwater_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.groundwater_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumGroundwaterView> groundwater;
    groundwater.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumGroundwaterView view;
        if (!groundwater_view_of(organ_records_[i], view)) {
            groundwater_.clear();
            return refuse_record(*host_, config_.groundwater_port, organ_records_[i].object_id,
                                 "groundwater without its chunk");
        }
        groundwater.push_back(view);
    }
    // A changed read counts for the view; the line is told only when a figure it names changed (register F1526): the
    // stock and the bank move with every water balance, and 84 of 85 lines of the window run of 2026-12-02 11:55 were
    // alike word for word. The first read compares against the empty held view and is told whole.
    const bool changed = !same_groundwater(groundwater, groundwater_);
    const bool told = !same_groundwater_line(groundwater, groundwater_);
    groundwater_ = std::move(groundwater);
    if (changed) {
        groundwater_generation_ += 1u;
    }
    if (told) {
        (void)host_->note(GODOT_LOG_SOURCE, groundwater_line(groundwater_, groundwater_generation_).c_str());
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
