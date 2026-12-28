/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_handover_resource_manager.cpp
 * @brief       GodotHostResourceManager handover - lays the views into a set for the front and takes them back at the stop
 * @description visit_views pairs every view of this manager with the same view of a set, hand_over fills a set
 *              from the manager's views for the frame call, and stop_host_thread joins the host thread and swaps the
 *              set the front drew back into the manager's members. visit_views is a member template that only these
 *              two call, so the three stand in one source. They stood in godot_host_resource_manager.cpp; the split
 *              of that source by purpose (register D3291, P2115) lays them here, every body unchanged.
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
 *   host thread (back)           frame call (front)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ hand_over      │ ───────> │ GodotHostHandover: views, bundle,  │
 *   │ stop_host_...  │ <─────── │ knots, rings of the set it drew    │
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

#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostHandover: the sets of the two threads

#include <ase/adp/godot/godot_groundwater_line.hpp>             // groundwater_line: the line told at the stop
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostViews
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_SOURCE
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>   // GodotKnotResourceManager: the knots of a set
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

template <typename Visit>
void GodotHostResourceManager::visit_views(GodotHostViews& v, Visit&& visit) {
    visit(patches_, v.patches_);
    visit(places_, v.places_);
    visit(caps_, v.caps_);
    visit(cap_generation_, v.cap_generation_);
    visit(grow_shorts_, v.grow_shorts_);
    visit(pictures_, v.pictures_);
    visit(lods_, v.lods_);
    visit(cnpys_, v.cnpys_);
    visit(clock_, v.clock_);
    visit(weather_, v.weather_);
    visit(arc_, v.arc_);
    visit(almanac_, v.almanac_);
    visit(event_codes_, v.event_codes_);
    visit(sap_, v.sap_);
    visit(matl_, v.matl_);
    visit(loose_, v.loose_);
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        visit(organs_[c], v.organs_[c]);
    }
    visit(no_organs_, v.no_organs_);
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        visit(instances_[c], v.instances_[c]);
    }
    visit(no_instances_, v.no_instances_);
    visit(organ_generation_, v.organ_generation_);
    visit(organ_runs_, v.organ_runs_);
    visit(organ_reads_due_, v.organ_reads_due_);
    visit(terrain_, v.terrain_);
    visit(ground_cells_, v.ground_cells_);
    visit(terrain_generation_, v.terrain_generation_);
    visit(terrain_runs_, v.terrain_runs_);
    visit(terrain_reads_due_, v.terrain_reads_due_);
    visit(streams_, v.streams_);
    visit(stream_generation_, v.stream_generation_);
    visit(currents_, v.currents_);
    visit(current_generation_, v.current_generation_);
    visit(pits_, v.pits_);
    visit(pit_generation_, v.pit_generation_);
    visit(groundwater_, v.groundwater_);
    visit(groundwater_generation_, v.groundwater_generation_);
    visit(salt_, v.salt_);
    visit(salt_generation_, v.salt_generation_);
    visit(water_kinds_, v.water_kinds_);
    visit(template_corners_, v.template_corners_);
    visit(template_triangles_, v.template_triangles_);
    visit(template_generation_, v.template_generation_);
    visit(sky_, v.sky_);
    visit(star_generation_, v.star_generation_);
    visit(seeds_, v.seeds_);
    visit(racks_, v.racks_);
    visit(units_, v.units_);
    visit(survival_bodies_, v.survival_bodies_);
    visit(survival_rests_, v.survival_rests_);
    visit(skills_, v.skills_);
    visit(skill_bars_, v.skill_bars_);
    visit(skill_sess_, v.skill_sess_);
    visit(skill_events_, v.skill_events_);
    visit(skill_levels_, v.skill_levels_);
    visit(survival_foods_, v.survival_foods_);
    visit(survival_comforts_, v.survival_comforts_);
    visit(survival_dangers_, v.survival_dangers_);
    visit(survival_smokes_, v.survival_smokes_);
    visit(survival_fires_, v.survival_fires_);
    visit(camp_bodies_, v.camp_bodies_);
    visit(camp_refuels_, v.camp_refuels_);
    visit(figures_, v.figures_);
    visit(figure_camera_, v.figure_camera_);
    visit(figure_gear_, v.figure_gear_);
    visit(figure_code_, v.figure_code_);
    visit(figure_bumps_, v.figure_bumps_);
    visit(figure_stands_, v.figure_stands_);
    visit(failure_step_, v.failure_step_);
    visit(failure_status_, v.failure_status_);
    visit(elapsed_in_s_, v.elapsed_in_s_);
    visit(pending_s_, v.pending_s_);
    visit(return_real_s_, v.return_real_s_);
    visit(tick_count_, v.tick_count_);
    visit(last_steps_, v.last_steps_);
    visit(tick_serial_, v.tick_serial_);
    visit(tick_usec_, v.tick_usec_);
}

void GodotHostResourceManager::stop_host_thread() {
    if (!worker_) {
        return;
    }
    {
        const std::lock_guard<std::mutex> lock(worker_->mutex);
        worker_->stop = true;
    }
    // the thread sees the stop at its next wake, at most one frame later (serve_hand, host_wake_due)
    if (worker_->thread.joinable()) {
        worker_->thread.join();
    }
    if (worker_->front) {
        // The set the front drew goes back into the manager's members, the thread being joined: after the stop the
        // getters answer from them again, and clear_all counts every generation on from the last one a reader saw.
        // The knots take their generation over the front's floor, as the frame call left it when it swapped the set in.
        GodotHostHandover& front = *worker_->front;
        visit_views(front.views, [](auto& mine, auto& theirs) {
            using std::swap;
            swap(mine, theirs);
        });
        using std::swap;
        swap(bundle_, front.bundle);
        swap(answers_, front.answers);
        figure_rings_.swap(front.rings);
        if (worker_->front_raster) {
            swap(grnd_rst_, *worker_->front_raster);
        }
        if (worker_->front_flat) {
            swap(grnd_flat_, *worker_->front_flat);
        }
        if (front.knots) {
            knots_->take_from(*front.knots);
        }
    }
    if (back_) {
        back_->hand_ = nullptr;  // the thread is joined: the back lays no ring through a worker that is gone (B4053)
    }
    worker_.reset();
    // The groundwater line still standing at the stop, with the changed reads since it was told (register F1526): the
    // thread is joined, no read runs beside this one.
    if (host_ && !groundwater_.empty()) {
        (void)host_->note(GODOT_LOG_SOURCE,
                          ("stopped on " + groundwater_line(groundwater_, groundwater_generation_)).c_str());
    }
}

// back: what a finished tick hands over, filled into `reuse` (a set the front gave back, B3587) or a new set
std::unique_ptr<GodotHostHandover> GodotHostResourceManager::hand_over(HostStatus status,
                                                                      std::unique_ptr<GodotHostHandover> reuse) {
    // A SET THE FRONT GAVE BACK IS FILLED AGAIN (B3587, AC-AVT-ADP-GODOT-0010): its views, bundle, knots and rings are
    // assigned over, so their vectors and maps keep their capacity; every field this function does not lay below goes
    // back to what a new set holds. Its ground stores were taken back before (take_buffer_back) and `older` was
    // unchained when it left reuse_sets, so both stand empty.
    std::unique_ptr<GodotHostHandover> handover = reuse ? std::move(reuse) : std::make_unique<GodotHostHandover>();
    handover->raster_fresh = 0u;
    handover->flat_fresh = 0u;
    handover->raster_refused = false;
    handover->flat_refused = false;
    handover->raster_front_rev = 0u;
    handover->flat_front_rev = 0u;
    handover->cap_hits = 0.0;
    handover->turns.clear();
    handover->courses.clear();
    handover->camera_eyes = FigureStepRing{};
    handover->camera_aims = FigureStepRing{};
    handover->camp_drawn.clear();
    handover->camp_drawn_s = 0.0;
    handover->camp_drawn_known = false;
    handover->figures_drawn.clear();
    handover->figures_drawn_s = 0.0;
    handover->figures_drawn_known = false;
    handover->camera_drawn = VivariumFigureCameraView{};
    handover->camera_drawn_s = 0.0;
    handover->camera_drawn_known = false;
    visit_views(handover->views, [](auto& mine, auto& theirs) { theirs = mine; });
    handover->bundle = bundle_;
    if (!handover->knots) {
        handover->knots = std::make_unique<GodotKnotResourceManager>();
    }
    handover->knots->assign_from(*knots_);
    handover->raster = std::move(grnd_rst_batch_);  // only the changed tiles travel; the back holds no store of them
    grnd_rst_batch_ = GodotGrndRstBatch{};
    handover->flat = std::move(grnd_flat_batch_);  // the class tiles travel the same way (T.25 point 2)
    grnd_flat_batch_ = GodotGrndRstBatch{};
    handover->answers = read_answers();
    handover->running = handover->answers.running;  // in the line the frame call reads (AC-AVT-ADP-GODOT-0010)
    handover->status = status;
    // THE SET CARRIES THE SIMULATED TIME OF ITS STATE AND THE STATES BEFORE IT (PLAN_ASE_TICK T.4 point 3): the rings
    // stay on the back, which lays every read state into them, so a set the front did not take loses no state.
    handover->kinetic_known = kinetic_known_;
    handover->sim_s = kinetic_sim_s_;
    handover->wall_s = kinetic_wall_s_;
    handover->dropped_s = kinetic_dropped_s_;
    handover->rings = figure_rings_;
    if (hand_ != nullptr) {
        handover->cap_hits = hand_->kinetic_cap_hits;  // the cap of the net beside the dropped seconds (T.4 point 4)
        handover->turns = hand_->camp_turns;  // the turns of the camp bodies beside their place rings (T.5 point 2)
        handover->courses = hand_->figure_courses;  // the courses of the figures beside their place rings (T.5 point 2)
        handover->camera_eyes = hand_->camera_eyes;  // the eyes and aims of the player camera, same times (T.5 point 2)
        handover->camera_aims = hand_->camera_aims;
    }
    return handover;
}

}  // namespace ase::adp::godot
