/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_answer_resource_manager.cpp
 * @brief       GodotHostResourceManager answers - the host's own state for the main thread, its ports and requests
 * @description read_answers reads, on the host's thread, the state the main thread may ask for: whether the host
 *              runs, its counts, the runs of every schedule and every port the main thread asks; port_offered answers
 *              from that list on the main thread and from the host itself on its own thread; submit_request hands a
 *              request to the host's thread, or refuses a port the thread found missing at once; deliver_requests
 *              submits the handed requests on that thread and holds what a full port cannot take yet, run_measures
 *              runs the cycle measures a front queued. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays them
 *              here, every body unchanged.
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
 *   main thread                  host thread (ase-kernel host)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ port_offered   │ <─────── │ read_answers: ports, runs, counts  │
 *   │ submit_request │ ───────> │ requests, taken before the tick    │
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

#include "godot_host_clock_resource_manager.hpp"   // host_runs: the host's own state on its own thread
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostRequest, front_answers

#include <ase/adp/godot/godot_cycle_measure.hpp>                // CycleMeasure, cycle_measure_begin, cycle_measure_pools
#include <ase/adp/godot/godot_cycle_measure_step.hpp>           // cycle_measure_line_read: one cycle line
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostAnswers
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_SOURCE: the source of the host's lines
#include <ase/adp/godot/port/organ/class/types.hpp>             // GODOT_ORGAN_SEGMENT: the organ port the main thread asks
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelEmbeddedHost, KernelHostInput
#include <ase/utils/boot_clock.hpp>                             // boot_nanos: the clock of the lock wait

#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;

GodotHostAnswers GodotHostResourceManager::read_answers() const {
    GodotHostAnswers answers;
    answers.present = host_ != nullptr;
    // THE HOST'S OWN STATE, NEVER running(): this runs on the host's thread while it builds a set, and running() of a
    // worker host reads the set the front holds - the frame call's, and empty at the boot. The boot set then said
    // "not running" for good, measure_begin refused every cycle measure after the start, and the tier share scenario of
    // AC-AVT-ECS-0007 ended without its signal (hook run of 2026-12-14 02:19:25).
    answers.running = host_runs(host_);
    if (host_ == nullptr) {
        return answers;
    }
    answers.system_count = host_->system_count();
    answers.unit_count = host_->unit_count();
    if (answers.running) {
        answers.ticked_known = host_->ticked_seconds(&answers.ticked_s) == ase::kernel::HostStatusOk;
        const uint32_t schedules = KernelEmbeddedHost::schedule_count();
        answers.schedule_runs.assign(schedules, 0u);
        answers.schedule_known.assign(schedules, 0u);
        for (uint32_t i = 0u; i < schedules; ++i) {
            answers.schedule_known[i] =
                host_->schedule_runs(KernelEmbeddedHost::schedule_name(i), &answers.schedule_runs[i]) ==
                        ase::kernel::HostStatusOk
                    ? 1u
                    : 0u;
        }
    }
    // every port the main thread may ask for: the *_offered() questions, the stock and loosen checks, and the
    // ports its requests go through (a request to a port the host does not offer answers NotFound at once)
    const std::string* const asked[] = {
        &config_.toolrack_scene_port, &config_.toolrack_rack_port, &config_.survival_body_port, &config_.skill_port,
        &config_.skill_qnt_port, &config_.skill_prg_port, &config_.skill_bar_port, &config_.skill_evt_port,
        &config_.skill_level_port, &config_.skill_lvl_port, &config_.skill_sess_port,
        &config_.survival_rest_port, &config_.survival_comfort_port, &config_.survival_danger_port,
        &config_.survival_food_port, &config_.survival_smoke_port, &config_.camp_place_port, &config_.camp_hull_port,
        &config_.camp_part_port, &config_.camp_body_port, &config_.camp_refuel_port, &config_.survival_fire_port,
        &config_.survival_left_port, &config_.survival_stock_port, &config_.loosen_port, &config_.patch_port,
        &config_.level_port, &config_.brook_port, &config_.flatten_port,
        &config_.pace_port, &config_.seek_port, &config_.date_port, &config_.event_port, &config_.elevation_port,
        &config_.view_port, &config_.figure_body_port, &config_.figure_camera_port, &config_.figure_spawn_port,
        &config_.figure_stick_port, &config_.figure_orbit_port, &config_.figure_switch_port,
        &config_.figure_release_port, &config_.figure_seize_port, &config_.figure_hold_port, &config_.figure_drop_port,
        &config_.figure_don_port, &config_.figure_fill_port, &config_.figure_drain_port, &config_.figure_gear_port,
        &config_.figure_rig_port, &config_.figure_turn_port, &config_.figure_code_port, &config_.figure_area_port,
        &config_.figure_boundary_port, &config_.figure_stand_port, &config_.organ_ports[GODOT_ORGAN_SEGMENT]};
    for (const std::string* port : asked) {
        if (!port->empty()) {
            answers.ports[*port] = host_->has_port(port->c_str());
        }
    }
    return answers;
}

bool GodotHostResourceManager::port_offered(const char* name) const {
    // The host's own thread owns the host and asks it (register B3130): the answer list serves the main thread only
    // and names the ports that thread asks; the reads of every snapshot run here and gate on ports it never names.
    if (worker_ && std::this_thread::get_id() != worker_->thread.get_id()) {
        const GodotHostAnswers& answers = front_answers(worker_, answers_);
        const auto found = answers.ports.find(name);
        return found != answers.ports.end() && found->second;
    }
    return host_ != nullptr && host_->has_port(name);
}

HostStatus GodotHostResourceManager::submit_request(const char* port, const char* operation,
                                                    const ase::kernel::KernelHostInput* input) {
    if (!worker_) {
        return host_->submit(port, operation, input);
    }
    // A port the host's thread found missing answers NotFound at once, as the host would; any other request is
    // handed to the thread, which delivers it before its next tick and says a refusal in the host's log.
    const GodotHostAnswers& answers = front_answers(worker_, answers_);
    const auto known = answers.ports.find(port);
    if (known != answers.ports.end() && !known->second) {
        return ase::kernel::HostStatusNotFound;
    }
    GodotHostRequest request;
    request.port = port;
    request.operation = operation;
    request.input = *input;
    {
        const int64_t asked_ns = ase::utils::boot_nanos();
        const std::lock_guard<std::mutex> lock(worker_->mutex);
        count_lock_wait(asked_ns);
        worker_->requests.push_back(std::move(request));
    }
    // no signal: the thread wakes itself and takes the request at its next wake (serve_hand, host_wake_due)
    return ase::kernel::HostStatusOk;
}

void GodotHostResourceManager::deliver_requests(std::vector<GodotHostRequest>& requests) {
    if (host_ == nullptr) {
        return;
    }
    // A FULL QUEUE IS NO REFUSAL. The caller got Ok when it queued the request, so the thread keeps what a port
    // cannot take yet: a port queues HostRequestsMax requests until its plugin takes them on the next tick, and the
    // camp files more hull corners than that at once (465 against 32, measured 2026-12-01; 433 corners were dropped
    // and 16 camp parts got no body). The room of a port is the kernel's (KernelHostPortRegistry): every request is
    // submitted until its port answers Capacity, and from that answer on the later requests of that port are held
    // without asking again, so their order holds. What is held stays in `requests`, in its order, and goes again at
    // the next delivery before the newer requests of its port (serve_hand).
    std::vector<GodotHostRequest> held;
    std::unordered_set<std::string> full;  // ports that answered Capacity in this delivery
    for (GodotHostRequest& request : requests) {
        if (request.note) {
            (void)host_->note(GODOT_LOG_SOURCE, request.text.c_str());
            continue;
        }
        if (full.count(request.port) != 0u) {
            held.push_back(std::move(request));  // its port answered Capacity in this delivery
            continue;
        }
        const HostStatus status = host_->submit(request.port.c_str(), request.operation.c_str(), &request.input);
        if (status == ase::kernel::HostStatusCapacity) {
            full.insert(request.port);  // the kernel said the queue is full: the rest of the port waits behind it
            held.push_back(std::move(request));
            continue;
        }
        if (status != ase::kernel::HostStatusOk) {
            // the caller got Ok when it queued the request: the refusal is said here, never dropped
            const std::string line = "request refused: port " + request.port + " operation " + request.operation +
                                     ": " + status_name(status);
            (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
        }
    }
    requests.swap(held);
}

void GodotHostResourceManager::run_measures(GodotHostWorker& hand, std::vector<GodotHostMeasureJob>& jobs) {
    if (host_ == nullptr) {
        return;
    }
    for (GodotHostMeasureJob& job : jobs) {
        if (job.begin) {
            CycleMeasure& cursors = hand.cycles[job.key] = job.measure;
            if (!cycle_measure_begin(cursors, *host_)) {
                hand.cycles.erase(job.key);
                (void)host_->note(GODOT_LOG_SOURCE, "measure cycles off - units, schedules or organ ports not readable");
            }
            continue;
        }
        const auto found = hand.cycles.find(job.key);
        if (found == hand.cycles.end()) {
            continue;  // its begin was refused and said so: the cycle never started
        }
        std::string line;
        if (job.pools) {
            (void)cycle_measure_pools(found->second, *host_, line);
        } else {
            (void)cycle_measure_line_read(found->second, *host_, line, job.pss_read);
        }
        (void)host_->note(GODOT_LOG_SOURCE, (job.prefix + line).c_str());
    }
}

}  // namespace ase::adp::godot
