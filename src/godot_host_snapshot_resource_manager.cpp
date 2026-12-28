/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_snapshot_resource_manager.cpp
 * @brief       GodotHostResourceManager snapshot - the one read of every port the host thread runs per state
 * @description GodotHostResourceManager::read_snapshot: the patch ports (read_patch_ports, read_patch_parts), the
 *              clock ports (read_clock_ports), then the organ, ground, water, template, sky, seed, rack, unit,
 *              survival, skill, weather and camp reads of the manager, the stamp of the Kinetic state and the
 *              figures last. A refused or failed read ends the snapshot with its status; an empty clock port ends it
 *              with success and the clock unknown; read_kinetic reads that stamp from the one record of
 *              host.kinetic and passes a rise of the net's cap hits on as one line. The members stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays them
 *              here, signatures unchanged, the reads after the clock ports line for line as they stood.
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
 *   Host thread (serve_hand)     GodotHostResourceManager
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ read_snapshot()│ ───────> │ patch, clock, organ, ground ...    │
 *   │                │ ───────> │ read_kinetic(), read_figures()     │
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

#include "godot_host_date_resource_manager.hpp"
#include "godot_host_patch_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker: the cap hits the hand keeps

#include <ase/adp/godot/godot_host_record.hpp>          // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_water_kinds_reader.hpp>   // VivariumWaterKindsPorts
#include <ase/adp/godot/ground_micro/types.hpp>         // GODOT_GRND_MIC_LEVEL
#include <ase/adp/godot/ground_raster/types.hpp>        // GODOT_GRND_RST_REACH_MAX
#include <ase/adp/godot/host/types.hpp>                 // GODOT_LOG_SOURCE: the source of the cap line
#include <ase/kernel/kernel_embedded_host.hpp>          // HostRasterLevelsMax
// The Kinetic record of the host: the simulated time of the state, its account and the dropped seconds (PLAN_ASE_TICK T.4)
#include <ase/kernel/kernel_host_kinetic.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

HostStatus GodotHostResourceManager::read_snapshot() {
    // The patch ports first (godot_host_patch_resource_manager.cpp): the condition and stage codes and the patches,
    // then every port keyed by the patch onto them (godot_host_part_resource_manager.cpp).
    HostStatus status = read_patch_ports(host_, config_, records_, patches_, places_, pictures_);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    status = read_patch_parts(host_, config_, records_, patches_, places_, pictures_, grow_shorts_, soil_seen_, caps_,
                              cap_generation_, lods_, cnpys_, held_parts_);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    // The clock ports (godot_host_date_resource_manager.cpp), asking this manager which of them the host offers.
    // While the clock port is empty the clock stays unknown and the snapshot ends here, nothing broken.
    status = read_clock_ports(
        host_, config_,
        [](const void* manager, const char* name) {
            return static_cast<const GodotHostResourceManager*>(manager)->port_offered(name);
        },
        this, clock_);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (!clock_.known) {
        return ase::kernel::HostStatusOk;
    }
    const HostStatus organs = read_organs();
    if (organs != ase::kernel::HostStatusOk) {
        return organs;
    }
    const HostStatus knots = read_knots();
    if (knots != ase::kernel::HostStatusOk) {
        return knots;
    }
    const HostStatus terrain = read_terrain();
    if (terrain != ase::kernel::HostStatusOk) {
        return terrain;
    }
    const HostStatus streams = read_streams();
    if (streams != ase::kernel::HostStatusOk) {
        return streams;
    }
    const HostStatus currents = read_currents();
    if (currents != ase::kernel::HostStatusOk) {
        return currents;
    }
    const HostStatus pits = read_pits();
    if (pits != ase::kernel::HostStatusOk) {
        return pits;
    }
    const HostStatus groundwater = read_groundwater();
    if (groundwater != ase::kernel::HostStatusOk) {
        return groundwater;
    }
    const HostStatus salt = read_salt();
    if (salt != ase::kernel::HostStatusOk) {
        return salt;
    }
    const HostStatus water_kinds =
        water_kinds_.read(*host_, VivariumWaterKindsPorts{config_.lake_port, config_.sea_port, config_.glacier_port});
    if (water_kinds != ase::kernel::HostStatusOk) {
        return water_kinds;
    }
    // The height raster of the ground skin (usecase:101339 show the ground around plant, T.7b): only the tiles changed
    // after the revision held, onto the batch the hand-over carries.
    const size_t macro_first = grnd_rst_batch_.heads.size();
    const HostStatus raster = grnd_rst_reader_.read(*host_, config_.terrain_raster_port, grnd_rst_batch_);
    if (raster != ase::kernel::HostStatusOk) {
        return raster;
    }
    // The micro parts of the finest level (usecase:101339, P.6 point 7): ase-render-data drops the finest tile of a
    // chunk in the pass it lays its 16 parts; the parts of a chunk go onto the same batch as one tile of that level, and
    // a drop of the finest level the raster port listed in this pass for a chunk the parts lay is taken out again.
    const HostStatus micro = grnd_mic_reader_.read(*host_, config_.terrain_raster_mic_port, grnd_rst_batch_, macro_first);
    if (micro != ase::kernel::HostStatusOk) {
        return micro;
    }
    // The levelling classes of the finest level (T.25 point 2): ase-pl-ptg files them keyed as the micro parts, with the
    // class of every node as its height, so a second micro reader lays them into one tile per chunk of their own batch.
    const HostStatus flat = grnd_flat_reader_.read(*host_, config_.terrain_raster_flat_port, grnd_flat_batch_,
                                                   grnd_flat_batch_.heads.size());
    if (flat != ase::kernel::HostStatusOk) {
        return flat;
    }
    // The skin of the ground (T.7b points 1 and 3): the set ase-pl-ptg files on the ground skin port once something
    // moved, onto the batch the hand-over carries. The skin record carries the blend band, the chunk edge and the edge
    // of a levelling tile (T.25 point 5: the raster the GroundReticle snaps a stab to), one level record per drawing
    // level its level and the reach of its window; a record whose value is missing or out of its range is refused,
    // not drawn.
    if (!config_.ground_skin_port.empty() && host_->has_port(config_.ground_skin_port.c_str())) {
        uint32_t skins = 0u;
        const HostStatus skin_read = snapshot_all(*host_, config_.ground_skin_port, organ_records_, skins);
        if (skin_read != ase::kernel::HostStatusOk) {
            return skin_read;
        }
        for (uint32_t i = 0u; i < skins; ++i) {
            const double level = record_value(organ_records_[i], "skin_level");
            if (!std::isnan(level)) {
                const double reach = record_value(organ_records_[i], "skin_reach");
                if (!(level >= 0.0) || !(level < static_cast<double>(ase::kernel::HostRasterLevelsMax)) ||
                    !(reach >= 0.0) || !(reach <= static_cast<double>(GODOT_GRND_RST_REACH_MAX))) {
                    return refuse_record(*host_, config_.ground_skin_port, organ_records_[i].object_id,
                                         "ground skin level or reach missing or out of range");
                }
                grnd_rst_batch_.reaches[static_cast<uint32_t>(level)] = static_cast<uint32_t>(reach);
                if (static_cast<uint32_t>(level) == GODOT_GRND_MIC_LEVEL) {
                    // the classes lie in the window of the finest level, so draw_ground_flat finds them tile for tile
                    grnd_flat_batch_.reaches[GODOT_GRND_MIC_LEVEL] = static_cast<uint32_t>(reach);
                }
                continue;
            }
            const double band = record_value(organ_records_[i], "skin_morph_m");
            const double chunk = record_value(organ_records_[i], "skin_chunk_m");
            const double tile = record_value(organ_records_[i], "skin_tile_m");
            if (!(band > 0.0) || !(chunk > 0.0) || !(tile > 0.0)) {
                return refuse_record(*host_, config_.ground_skin_port, organ_records_[i].object_id,
                                     "ground skin band, chunk edge or tile edge missing or not positive");
            }
            grnd_rst_batch_.morph_m = static_cast<float>(band);
            grnd_rst_batch_.chunk_m = static_cast<float>(chunk);
            grnd_rst_batch_.tile_m = static_cast<float>(tile);
            grnd_flat_batch_.morph_m = static_cast<float>(band);
            grnd_flat_batch_.chunk_m = static_cast<float>(chunk);
        }
    }
    const HostStatus templates = read_templates();
    if (templates != ase::kernel::HostStatusOk) {
        return templates;
    }
    const HostStatus sky = read_sky();
    if (sky != ase::kernel::HostStatusOk) {
        return sky;
    }
    const HostStatus stars = read_stars();
    if (stars != ase::kernel::HostStatusOk) {
        return stars;
    }
    const HostStatus seeds = read_seeds();
    if (seeds != ase::kernel::HostStatusOk) {
        return seeds;
    }
    const HostStatus racks = read_racks();
    if (racks != ase::kernel::HostStatusOk) {
        return racks;
    }
    const HostStatus units = read_units();
    if (units != ase::kernel::HostStatusOk) {
        return units;
    }
    const HostStatus bodies = read_survival_bodies();
    if (bodies != ase::kernel::HostStatusOk) {
        return bodies;
    }
    const HostStatus rests = read_survival_rests();
    if (rests != ase::kernel::HostStatusOk) {
        return rests;
    }
    const HostStatus skills = read_skills();
    if (skills != ase::kernel::HostStatusOk) {
        return skills;
    }
    const HostStatus skill_qnts = read_skill_qnts();
    if (skill_qnts != ase::kernel::HostStatusOk) {
        return skill_qnts;
    }
    const HostStatus skill_prgs = read_skill_prgs();
    if (skill_prgs != ase::kernel::HostStatusOk) {
        return skill_prgs;
    }
    const HostStatus skill_lvls = read_skill_lvls();
    if (skill_lvls != ase::kernel::HostStatusOk) {
        return skill_lvls;
    }
    const HostStatus skill_bars = read_skill_bars();
    if (skill_bars != ase::kernel::HostStatusOk) {
        return skill_bars;
    }
    const HostStatus skill_sess = read_skill_sess();
    if (skill_sess != ase::kernel::HostStatusOk) {
        return skill_sess;
    }
    const HostStatus skill_evts = read_skill_evts();
    if (skill_evts != ase::kernel::HostStatusOk) {
        return skill_evts;
    }
    const HostStatus skill_levels = read_skill_levels();
    if (skill_levels != ase::kernel::HostStatusOk) {
        return skill_levels;
    }
    const HostStatus foods = read_survival_foods();
    if (foods != ase::kernel::HostStatusOk) {
        return foods;
    }
    const HostStatus comforts = read_survival_comforts();
    if (comforts != ase::kernel::HostStatusOk) {
        return comforts;
    }
    const HostStatus dangers = read_survival_dangers();
    if (dangers != ase::kernel::HostStatusOk) {
        return dangers;
    }
    const HostStatus smokes = read_survival_smokes();
    if (smokes != ase::kernel::HostStatusOk) {
        return smokes;
    }
    const HostStatus fires = read_survival_fires();
    if (fires != ase::kernel::HostStatusOk) {
        return fires;
    }
    const HostStatus left = read_survival_left();
    if (left != ase::kernel::HostStatusOk) {
        return left;
    }
    const HostStatus weather = read_weather();
    if (weather != ase::kernel::HostStatusOk) {
        return weather;
    }
    const HostStatus arc = read_arc();
    if (arc != ase::kernel::HostStatusOk) {
        return arc;
    }
    const HostStatus sap = read_sap();
    if (sap != ase::kernel::HostStatusOk) {
        return sap;
    }
    const HostStatus matl = read_matl();
    if (matl != ase::kernel::HostStatusOk) {
        return matl;
    }
    const HostStatus loose = read_loose();
    if (loose != ase::kernel::HostStatusOk) {
        return loose;
    }
    const HostStatus camp_bodies = read_camp_bodies();
    if (camp_bodies != ase::kernel::HostStatusOk) {
        return camp_bodies;
    }
    const HostStatus camp_refuels = read_camp_refuels();
    if (camp_refuels != ase::kernel::HostStatusOk) {
        return camp_refuels;
    }
    // the stamp first: the figures read next are laid into their rings with the simulated time of this state
    const HostStatus kinetic = read_kinetic();
    if (kinetic != ase::kernel::HostStatusOk) {
        return kinetic;
    }
    return read_figures();
}

HostStatus GodotHostResourceManager::read_kinetic() {
    // THE SIMULATED TIME OF THE STATE (PLAN_ASE_TICK T.4 point 3). The host files the Kinetic state after every advance
    // as the one record of host.kinetic (kernel_host_kinetic.hpp): the time after the last fixed step, the rest on the
    // account and the seconds beyond its bound. Before the first advance the port holds no record; the stamp then
    // stays unknown and the figures are drawn at the newest place of their port.
    kinetic_known_ = false;
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, ase::kernel::HOST_KINETIC_PORT, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written == 0u) {
        return ase::kernel::HostStatusOk;
    }
    if (written > 1u) {
        return refuse_record(*host_, ase::kernel::HOST_KINETIC_PORT, records_[1].object_id,
                             "more than one kinetic record");
    }
    const double time_s = record_value(records_[0], ase::kernel::HOST_KINETIC_KEY_TIME_S);
    const double account_s = record_value(records_[0], ase::kernel::HOST_KINETIC_KEY_ACCOUNT_S);
    const double dropped_s = record_value(records_[0], ase::kernel::HOST_KINETIC_KEY_DROPPED_S);
    if (!std::isfinite(time_s) || !std::isfinite(account_s) || !std::isfinite(dropped_s)) {
        return refuse_record(*host_, ase::kernel::HOST_KINETIC_PORT, records_[0].object_id,
                             "kinetic time, account or dropped seconds missing or not finite");
    }
    kinetic_known_ = true;
    kinetic_sim_s_ = time_s;
    kinetic_wall_s_ = time_s + account_s;
    kinetic_dropped_s_ = dropped_s;
    // THE CAP OF THE NET, PASSED THROUGH (PLAN_ASE_TICK T.4 point 4): the count TickScheduler::cap_hits hands through
    // App and KernelEmbeddedHost goes into the handover; a rise gets one line, a count that stands gets none
    const double cap_hits = record_value(records_[0], ase::kernel::HOST_KINETIC_KEY_CAP_HITS);
    if (hand_ != nullptr && std::isfinite(cap_hits) && cap_hits > hand_->kinetic_cap_hits) {
        hand_->kinetic_cap_hits = cap_hits;
        const std::string line = "kinetic net held whole steps back: cap_hits=" +
                                 std::to_string(static_cast<uint64_t>(cap_hits)) +
                                 ", dropped_s=" + std::to_string(dropped_s);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
