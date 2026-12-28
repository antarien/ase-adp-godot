/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_clear_resource_manager.cpp
 * @brief       GodotHostResourceManager teardown - stops the embedded host and clears every view it filled
 * @description clear_all stops the thread of a front and the host before it clears anything, empties the console
 *              writer, drops every view, list and reader the host filled and raises each generation, so the view
 *              drops the geometry, ground, water and light of the old host. status_name names a host status for a
 *              log line. Both stood in godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291, P2115) lays them here, signature and body unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   stop()                       Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ clear_all      │ ───────> │ thread stopped, host stopped and   │
 *   │ (teardown)     │          │ released, console emptied, views   │
 *   │                │          │ cleared, generations raised        │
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

#include "godot_host_console_resource_manager.hpp"  // stop_console

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_camp_view.hpp>  // VivariumCampBodyView, VivariumCampRefuelView: the camp views a clear empties
#include <ase/adp/godot/port/organ/class/types.hpp>             // GODOT_ORGAN_COUNT, GODOT_DRAWN_COUNT
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>   // GodotKnotResourceManager::clear_all
#include <ase/kernel/kernel_embedded_host.hpp>                  // KernelEmbeddedHost, HostStatus

#include <cstdint>

namespace ase::adp::godot {

using HostStatus = ase::kernel::HostStatus;

/** Readable name of a HostStatus for the error panel and the log. */
const char* GodotHostResourceManager::status_name(HostStatus status) {
    if (status == ase::kernel::HostStatusOk) {
        return "Ok";
    }
    if (status == ase::kernel::HostStatusInvalidState) {
        return "InvalidState";
    }
    if (status == ase::kernel::HostStatusInvalidArgument) {
        return "InvalidArgument";
    }
    if (status == ase::kernel::HostStatusNotFound) {
        return "NotFound";
    }
    if (status == ase::kernel::HostStatusCapacity) {
        return "Capacity";
    }
    if (status == ase::kernel::HostStatusAbiMismatch) {
        return "AbiMismatch";
    }
    return "Unknown";
}

// BULK CLEANUP

/**
 * BULK CLEANUP - stop and destroy the host, drop every view and the bundle info.
 * Idempotent; the destructor calls it.
 */
void GodotHostResourceManager::clear_all() {
    // Stop BEFORE clearing: the host runs the binding teardown (App shutdown, ports released,
    // App destroyed, dlclose in reverse load order) and releases its logger last. Lines it still
    // writes go to the console or logcat at once, like every other line of the sink.
    stop_host_thread();  // the thread of a front stops and destroys its host on the thread that made it
    answers_ = GodotHostAnswers{};
    if (host_) {
        (void)host_->stop();
        host_.reset();
    }
    stop_console(console_);  // the host is gone; the writer empties its queue, later lines are written at once (P0866)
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
    records_.clear();
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        organs_[c].clear();
    }
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        instances_[c].clear();
    }
    organ_records_.clear();
    organ_runs_ = 0u;
    organ_reads_due_ = 0u;
    organ_generation_ += 1u;  // the view drops the geometry of the old host
    knots_->clear_all();      // and the knots, feet and cut faces of its bark tubes
    terrain_.clear();
    ground_cells_.clear();
    terrain_runs_ = 0u;
    terrain_reads_due_ = 0u;
    terrain_generation_ += 1u;  // and the ground of the old host
    streams_.clear();
    stream_generation_ += 1u;   // and the water of its brooks
    currents_.clear();
    current_generation_ += 1u;  // and its river current
    pits_.clear();
    pit_generation_ += 1u;      // and the water of its pits
    groundwater_.clear();
    groundwater_generation_ += 1u;  // and its groundwater
    salt_.clear();
    salt_generation_ += 1u;  // and its salt
    water_kinds_.clear();    // and its lakes, its sea and its glacier
    grnd_rst_reader_.clear();  // and the revision of its ground skin raster
    grnd_mic_reader_.clear_all();  // and the micro parts of its finest level
    grnd_rst_batch_ = GodotGrndRstBatch{};
    grnd_rst_batch_.reset = true;  // and its tiles, once the store takes this batch (T.7b)
    grnd_flat_reader_.clear_all();  // and its levelling classes (T.25 point 2)
    grnd_flat_batch_ = GodotGrndRstBatch{};
    grnd_flat_batch_.reset = true;
    template_corners_.clear();
    template_triangles_.clear();
    template_generation_ += 1u;  // and its templates
    sky_ = VivariumSkyView{};   // and its light
    seeds_.clear();             // and its seeds
    racks_.clear();             // and its tool racks
    units_.clear();             // and the first load of its units
    survival_bodies_.clear();   // and its figures' bodies
    survival_rests_.clear();    // and their rest
    skills_.clear();            // and their learning entries
    skill_bars_.clear();        // and their time slices
    skill_events_.clear();      // and their skill events
    skill_levels_.clear();      // and their perception stages
    survival_foods_.clear();    // and the spoil of their food
    survival_comforts_.clear(); // and the comfort zones of their body values
    survival_dangers_.clear();  // and the bad ends of their body values
    survival_smokes_.clear();   // and the soot in the air of their cells
    survival_fires_.clear();    // and its fire cells
    camp_bodies_.clear();       // and the bodies of its camp
    camp_refuels_.clear();      // and the keepers laying wood
    figures_.clear();           // and its figures
    figure_camera_ = VivariumFigureCameraView{};  // and the camera following one
    figure_gear_.clear();       // and what the figures carry
    figure_code_ = VivariumFigureCodeView{};  // and what their codes mean
    figure_bumps_.clear();      // and the bumps against the chunk edge
    figure_stands_.clear();     // and whether the physics holds them on their ground
    figure_rings_.clear();      // and their fixed states
    kinetic_known_ = false;     // and the stamp of the state: the next host starts its Kinetic time at 0
    kinetic_sim_s_ = 0.0;
    kinetic_wall_s_ = 0.0;
    kinetic_dropped_s_ = 0.0;
    draw_clock_ = FigureDrawClock{};  // and the draw clock, which the next boot starts anew
    bundle_ = VivariumBundleInfo{};
    manifests_.clear();
}

}  // namespace ase::adp::godot
