/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_boot_resource_manager.cpp
 * @brief       GodotHostResourceManager boot - creates the embedded host, loads its units and lays the start scene
 * @description boot_host refuses a configuration the host could never run, creates the host, reads bundle and
 *              manifests, loads the unit set, checks every port it needs, starts the host and lays relief, patches,
 *              ground, brooks, animals and the figure before the first snapshot; the reader of the bundle index it
 *              loads from stands in godot_host_index_resource_manager.cpp (register P2153). They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays them
 *              here, signatures and bodies unchanged.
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
 *   boot()                       Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ boot_host      │ ───────> │ create, bundle, manifests, units,  │
 *   │ (start scene)  │          │ ports, start, relief, patches,     │
 *   │                │          │ ground, brooks, animals, figure    │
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

#include "godot_host_check_resource_manager.hpp"    // ports_named, patches_layable
#include "godot_host_console_resource_manager.hpp"  // start_console, queue_host_line

#include <ase/adp/godot/godot_host_bundle_order.hpp>            // bundle_load_order: the units in the order they load
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_start_ops.hpp>               // VivariumStartOps: the operation names behind config_.ops
#include <ase/adp/godot/host/types.hpp>                         // GODOT_STEP_*, GODOT_LOG_SOURCE
#include <ase/adp/godot/port/organ/class/types.hpp>             // GODOT_ORGAN_COUNT, GODOT_DRAWN_COUNT
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>   // GodotKnotResourceManager::clear_all, called by fail
#include <ase/kernel/kernel_embedded_host.hpp>                  // KernelEmbeddedHost, HostStatus
#include <ase/kernel/kernel_host_port.hpp>                      // KernelHostInput: one request of a port

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostInput;
using ase::kernel::KernelHostRecord;
using ase::kernel::KernelHostUnit;

// THE HOST'S OWN THREAD (P0749). The front manager (worker_ set) never calls the host: it hands the frame's
// seconds, its requests and its measure jobs to the back manager (worker_->back), which boots, ticks and reads
// on the thread that created the host, and takes the finished views, the bundle, the knots and the answers
// from it by a move. The back is a manager that runs as it always did (worker_ null, host_thread false).
HostStatus GodotHostResourceManager::boot_host() {
    failure_step_ = GODOT_STEP_NONE;
    failure_status_ = ase::kernel::HostStatusOk;
    elapsed_in_s_ = 0.0;
    pending_s_ = 0.0;
    return_real_s_ = 0.0;
    tick_count_ = 0u;
    last_steps_ = 0u;
    patches_laid_ = 0u;
    tick_serial_ = 0u;
    tick_usec_ = 0u;

    // A configuration the host could never run is refused before a host exists: an empty name
    // would be a NotFound later, an empty real port a clock that never learns of a return.
    if (config_.read_stage == nullptr || config_.files_dir.empty() || config_.files_dir[0] != '/' ||
        !ports_named(config_) || !patches_layable(config_.patches) ||
        !std::isfinite(config_.irrigate_amount_mm) || !(config_.irrigate_amount_mm > 0.0)) {
        return fail(GODOT_STEP_CONFIG, ase::kernel::HostStatusInvalidArgument);
    }

    const char* log_file = config_.log_file.empty() ? nullptr : config_.log_file.c_str();
#if !defined(__ANDROID__)
    start_console(console_, sink_usec_);  // the host's lines leave its thread through the writer (P0866)
#endif
    HostStatus status = KernelEmbeddedHost::create(host_, &queue_host_line, this, log_file);
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_CREATE, status);
    }
    // THE START MODE BELONGS TO THE HOST'S CREATION: it is named before any unit loads, so the pass
    // that reads back the last state of the owners already finds it in its first tick.
    if (config_.start_fresh) {
        status = host_->set_start_fresh();
        if (status != ase::kernel::HostStatusOk) {
            return fail(GODOT_STEP_CREATE, status);
        }
    }

    status = read_bundle();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_BUNDLE, status);
    }
    status = read_manifests();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_MANIFEST, status);
    }
    status = load_set(*host_);
    if (status != ase::kernel::HostStatusOk) {
        return fail(failure_step_ == GODOT_STEP_NONE ? GODOT_STEP_LOAD : failure_step_, status);
    }

    bool offered = port_offered(config_.patch_port.c_str()) && port_offered(config_.forecast_port.c_str()) &&
                   port_offered(config_.soil_port.c_str()) &&
                   port_offered(config_.cond_port.c_str()) &&
                   port_offered(config_.stage_port.c_str()) &&
                   port_offered(config_.stem_port.c_str()) &&
                   port_offered(config_.autumn_port.c_str()) &&
                   port_offered(config_.cap_port.c_str()) &&
                   port_offered(config_.lod_port.c_str()) &&
                   port_offered(config_.cnpy_port.c_str()) &&
                   port_offered(config_.clock_port.c_str()) &&
                   port_offered(config_.date_port.c_str()) &&
                   port_offered(config_.scene_port.c_str()) && port_offered(config_.ground_port.c_str()) &&
                   port_offered(config_.brook_port.c_str()) && port_offered(config_.terrain_port.c_str()) &&
                   port_offered(config_.ground_cell_port.c_str()) && port_offered(config_.sky_port.c_str()) &&
                   port_offered(config_.stars_port.c_str()) &&
                   port_offered(config_.seed_port.c_str()) && port_offered(config_.tile_port.c_str()) &&
                   port_offered(config_.lineage_port.c_str()) &&
                   port_offered(config_.sway_port.c_str()) && port_offered(config_.bend_port.c_str()) &&
                   port_offered(config_.tint_port.c_str()) && port_offered(config_.atlas_port.c_str()) &&
                   port_offered(config_.knot_port.c_str()) && port_offered(config_.foot_port.c_str()) &&
                   port_offered(config_.scar_port.c_str()) &&
                   port_offered(config_.stream_port.c_str()) &&
                   port_offered(config_.level_port.c_str()) && port_offered(config_.flatten_port.c_str()) &&
                   port_offered(config_.elevation_port.c_str()) &&
                   port_offered(config_.template_corner_port.c_str()) &&
                   port_offered(config_.template_triangle_port.c_str()) &&
                   port_offered(config_.template_tangent_port.c_str()) &&
                   port_offered(config_.real_port.c_str());
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        offered = offered && port_offered(config_.organ_ports[c].c_str());
    }
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        offered = offered && port_offered(config_.instance_ports[c].c_str());
    }
    if (!offered) {
        return fail(GODOT_STEP_PORT, ase::kernel::HostStatusNotFound);
    }

    status = host_->start();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_START, status);
    }

    // THE RELIEF OF THE GROUND FIRST: ase-pl-ptg takes the shape request in Ingestion of the first
    // frame, ase-terrain reads the contract in Reception, and the first chunk is generated in Dynamics
    // with it - so the patches, the square and the brooks lie on the configured relief from the start.
    status = shape(config_.ground.height_scale_m, config_.ground.base_height_m);
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_ELEVATION, status);
    }
    // THE PATCHES OF THE START CONFIGURATION: with a host present ase-pl-flora lays none of its own
    // and takes these requests in its next Reception run; the patch port shows them from then on.
    status = lay_patches();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_LAY, status);
    }
    // THE GROUND OF THE SCENE (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8): the measured square and the
    // brooks, each on its own port; ase-terrain shapes and measures them, the terrain port shows them.
    status = lay_ground();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_GROUND, status);
    }
    status = lay_brooks();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_BROOK, status);
    }
    // THE ANIMALS OF THE SCENE (PLAN_ASE_VIVARIUM_PHASE_11_TERR P.3, A-12, usecase:100932): one spawn request per
    // record on the spawn port of ase-pl-fauna, which files the spawn row for ase-creature. A start file without
    // animals or without the port lays none; a host whose unit set carries no ase-pl-fauna offers no spawn port,
    // and the view then draws its scene without animals and names the gap.
    if (!config_.animals.empty() && !config_.animal_spawn_port.empty()) {
        if (port_offered(config_.animal_spawn_port.c_str())) {
            status = lay_animals();
            if (status != ase::kernel::HostStatusOk) {
                return fail(GODOT_STEP_LAY, status);
            }
        } else {
            (void)host_->note(GODOT_LOG_SOURCE,
                              "animal spawn port not offered: ase-pl-fauna is not in the unit set, no animal");
        }
    }
    // THE FIGURE OF THIS SEAT (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.8): one spawn request on the spawn port of
    // ase-pl-avatar, ase-player spawns the figure at the configured place. A host whose unit set carries no
    // ase-pl-avatar offers no figure port: the view then draws its scene without a figure and names the gap.
    if (figure_offered()) {
        status = spawn_figure(config_.figure_seat, config_.figure_x, config_.figure_z);
        if (status != ase::kernel::HostStatusOk) {
            return fail(GODOT_STEP_LAY, status);
        }
    } else {
        (void)host_->note(GODOT_LOG_SOURCE, "figure ports not offered: ase-pl-avatar is not in the unit set, no figure");
    }

    records_.assign(ase::kernel::HostRecordsMax, KernelHostRecord{});
    status = read_snapshot();
    if (status != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_SNAPSHOT, status);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::lay_ground() {
    const KernelHostInput input = ground_input(config_.ground);
    return submit_request(config_.ground_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

HostStatus GodotHostResourceManager::lay_brooks() {
    for (const VivariumBrookSpec& brook : config_.brooks) {
        const KernelHostInput input = brook_input(brook);
        const HostStatus status = host_->submit(config_.brook_port.c_str(), config_.ops->op_lay.c_str(), &input);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::lay_animals() {
    for (const VivariumAnimalSpec& animal : config_.animals) {
        const KernelHostInput input = animal_input(animal);
        const HostStatus status = host_->submit(config_.animal_spawn_port.c_str(), config_.ops->op_spawn.c_str(), &input);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::lay_patches() {
    // The scene port queues HostRequestsMax requests until ase-pl-flora takes them in its Reception run. A start
    // file with more patches than that (the V9 stand of the measure run) is filed as the port drains: a full queue
    // keeps the rest pending for the next tick, nothing is dropped and nothing already laid is touched (B1298).
    while (patches_laid_ < config_.patches.size()) {
        const KernelHostInput input = lay_input(config_.patches[patches_laid_]);
        const HostStatus status = host_->submit(config_.scene_port.c_str(), config_.ops->op_lay.c_str(), &input);
        if (status == ase::kernel::HostStatusCapacity) {
            return ase::kernel::HostStatusOk;
        }
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        patches_laid_ += 1u;
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::fail(const char* step, HostStatus status) {
    failure_step_ = step;
    failure_status_ = status;
    patches_.clear();
    places_.clear();
    caps_.clear();
    cap_generation_ += 1u;
    grow_shorts_.clear();
    pictures_.clear();
    lods_.clear();
    cnpys_.clear();
    clock_ = VivariumClockView{};
    weather_ = VivariumWeatherView{};
    arc_ = VivariumArcView{};
    almanac_ = VivariumAlmanacView{};
    event_codes_ = VivariumEventCodeView{};
    sap_ = VivariumSapView{};
    matl_ = VivariumMatlView{};
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        organs_[c].clear();
    }
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        instances_[c].clear();
    }
    organ_generation_ += 1u;
    knots_->clear_all();
    terrain_.clear();
    ground_cells_.clear();
    terrain_generation_ += 1u;
    streams_.clear();
    stream_generation_ += 1u;
    currents_.clear();
    current_generation_ += 1u;
    pits_.clear();
    pit_generation_ += 1u;
    groundwater_.clear();
    groundwater_generation_ += 1u;
    salt_.clear();
    salt_generation_ += 1u;
    water_kinds_.clear();
    grnd_rst_reader_.clear();
    grnd_mic_reader_.clear_all();  // the micro parts and the tiles they laid belong to the old host as well
    grnd_rst_batch_ = GodotGrndRstBatch{};
    grnd_rst_batch_.reset = true;  // the store drops the tiles of the old host when it takes this batch (T.7b)
    grnd_flat_reader_.clear_all();  // and its levelling classes (T.25 point 2)
    grnd_flat_batch_ = GodotGrndRstBatch{};
    grnd_flat_batch_.reset = true;
    template_corners_.clear();
    template_triangles_.clear();
    template_generation_ += 1u;
    sky_ = VivariumSkyView{};
    seeds_.clear();
    racks_.clear();
    units_.clear();
    figures_.clear();
    figure_camera_ = VivariumFigureCameraView{};
    figure_gear_.clear();
    figure_code_ = VivariumFigureCodeView{};
    figure_bumps_.clear();
    figure_stands_.clear();
    figure_rings_.clear();
    if (!host_) {
        return status;  // no host, no logger: the node shows and prints the failure itself
    }
    // The host stays, STOPPED: its units are unloaded, but its logger still carries this line.
    (void)host_->stop();
    std::string line = "boot or run failed at ";
    line += step;
    line += ": ";
    line += status_name(status);
    line += " (";
    line += std::to_string(status);
    line += ")";
    (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    return status;
}

HostStatus GodotHostResourceManager::read_bundle() {
    std::string index;
    if (!config_.read_stage(GODOT_BUNDLE_INDEX, index, config_.read_stage_user) || index.empty()) {
        return ase::kernel::HostStatusNotFound;
    }
    if (!parse_index(index, bundle_)) {
        return ase::kernel::HostStatusInvalidArgument;
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_manifests() {
    manifests_.clear();
    for (const VivariumBundleUnit& unit : bundle_.units) {
        std::string manifest;
        if (!config_.read_stage(unit.manifest.c_str(), manifest, config_.read_stage_user) || manifest.empty()) {
            manifests_.clear();
            return ase::kernel::HostStatusNotFound;
        }
        manifests_.push_back(manifest);
    }
    // the units stand in the order the kernel loads them from here on, and the start screen lights its tiles in it
    // (B4327); a bundle without such an order keeps the one of its index, and load_units refuses it by name
    (void)bundle_load_order(bundle_, manifests_);
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::load_set(KernelEmbeddedHost& host) {
    // THE DATA ROOT FIRST: every unit finds it in the App's context from its on_load on.
    const std::string data_root = config_.files_dir + "/" + bundle_.data_root;
    HostStatus status = host.set_data_root(data_root.c_str());
    if (status != ase::kernel::HostStatusOk) {
        failure_step_ = GODOT_STEP_DATA_ROOT;
        return status;
    }
    // The paths must outlive the call; KernelHostUnit only points at them.
    std::vector<std::string> paths;
    paths.reserve(bundle_.units.size());
    std::vector<KernelHostUnit> units;
    units.reserve(bundle_.units.size());
    for (size_t i = 0; i < bundle_.units.size() && i < manifests_.size(); ++i) {
        paths.push_back(library_path(bundle_.units[i].library));
        KernelHostUnit unit;
        unit.library_path = paths.back().c_str();
        unit.manifest_text = manifests_[i].c_str();
        unit.manifest_length = static_cast<uint32_t>(manifests_[i].size());
        units.push_back(unit);
    }
    status = host.load_units(units.data(), static_cast<uint32_t>(units.size()));
    if (status != ase::kernel::HostStatusOk) {
        failure_step_ = GODOT_STEP_LOAD;
    }
    return status;
}

/** The string load_units takes for one library: its path under library_dir, or its bare name. */
std::string GodotHostResourceManager::library_path(const std::string& library) const {
    // No directory: the libraries of an APK lie in its native library directory, which the app's
    // linker namespace searches by file name - the bare name is the whole address there.
    return config_.library_dir.empty() ? library : config_.library_dir + "/" + library;
}

}  // namespace ase::adp::godot
