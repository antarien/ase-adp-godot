/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_state_resource_manager.cpp
 * @brief       GodotHostResourceManager state and measurement - running, host answers, clock counts and cycle notes
 * @description What the frame thread asks about the host itself: running, has_host, the failure of a boot, the
 *              bundle, the simulation and stage seconds, tick count, steps, pending seconds, system and unit counts,
 *              threaded, the tick serial and time, the PSS of the process, the measure cursors with their cycle,
 *              step and pool notes, measure_cycle and schedule_runs. With a host thread each answer is the one the
 *              thread read after its last tick into the set the front holds, and each measure is a job the thread
 *              runs between two ticks. They stood in godot_host_resource_manager.cpp; the split of that source by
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
 *   frame thread                 host thread (ase-kernel host)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ running, ticks │ <─────── │ answers of the set after its tick  │
 *   │ measure jobs   │ ───────> │ measure cursors between two ticks  │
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

#include "godot_host_thread_resource_manager.hpp"  // front_view, front_set, front_answers, GodotHostMeasureJob

#include <ase/adp/godot/godot_cycle_measure.hpp>               // CycleMeasure, cycle_measure_begin, read_pss_kib
#include <ase/adp/godot/godot_cycle_measure_step.hpp>          // cycle_measure_line of one step
#include <ase/adp/godot/godot_host_bundle_info.hpp>            // VivariumBundleInfo
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostViews
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelEmbeddedHost

#include <cstdint>
#include <mutex>
#include <string>
#include <utility>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;

// STATE AND MEASUREMENT

/**
 * STATE AND MEASUREMENT
 */
bool GodotHostResourceManager::running() const {
    if (worker_) {
        // the host's thread read it after its last tick into the head line of the set the front holds, the line the
        // frame call read when it swapped the set in (GodotHostHandover::running)
        return worker_->front && worker_->front->running;
    }
    return host_ && host_->state() == ase::kernel::HostStateRunning;
}

bool GodotHostResourceManager::has_host() const {
    if (worker_) {
        return front_answers(worker_, answers_).present;
    }
    return host_ != nullptr;
}

const char* GodotHostResourceManager::failure_step() const {
    return front_view(worker_, failure_step_, &GodotHostViews::failure_step_);
}

HostStatus GodotHostResourceManager::failure_status() const {
    return front_view(worker_, failure_status_, &GodotHostViews::failure_status_);
}

const VivariumBundleInfo& GodotHostResourceManager::get_bundle() const {
    const GodotHostHandover* set = front_set(worker_);
    return set != nullptr ? set->bundle : bundle_;
}

/** Real seconds the host has simulated: filed, less the span of a return ase-time has not laid yet. */
double GodotHostResourceManager::simulation_seconds() const {
    return front_view(worker_, elapsed_in_s_, &GodotHostViews::elapsed_in_s_) -
           front_view(worker_, pending_s_, &GodotHostViews::pending_s_);
}

/**
 * Simulated seconds the host's App has ticked, each tick clamped to the scheduler's frame
 * (KernelEmbeddedHost::ticked_seconds) - the time a slow tier counts its interval in. 0 without
 * a running host. The landing note of a jump waits debug.settle_s of this time.
 */
double GodotHostResourceManager::stage_seconds() const {
    // Only a running host is asked, as in schedule_runs: a stopped one would log its refusal on every frame.
    double ticked_s = 0.0;
    if (worker_) {
        const GodotHostAnswers& answers = front_answers(worker_, answers_);
        return running() && answers.ticked_known ? answers.ticked_s : 0.0;
    }
    if (!running() || host_->ticked_seconds(&ticked_s) != ase::kernel::HostStatusOk) {
        return 0.0;
    }
    return ticked_s;
}

/** Ticks the host ran since boot, all calls together. */
uint64_t GodotHostResourceManager::tick_count() const {
    return front_view(worker_, tick_count_, &GodotHostViews::tick_count_);
}

/**
 * Ticks of the last advance(), and the real seconds of a return from the background the clock
 * has not been set forward over yet: the filed real position less TIM_REAL_LAID_S, 0 once laid.
 */
uint32_t GodotHostResourceManager::last_steps() const {
    return front_view(worker_, last_steps_, &GodotHostViews::last_steps_);
}

double GodotHostResourceManager::pending_seconds() const {
    return front_view(worker_, pending_s_, &GodotHostViews::pending_s_);
}

uint32_t GodotHostResourceManager::system_count() const {
    if (worker_) {
        return front_answers(worker_, answers_).system_count;
    }
    return host_ ? host_->system_count() : 0u;
}

uint32_t GodotHostResourceManager::unit_count() const {
    if (worker_) {
        return front_answers(worker_, answers_).unit_count;
    }
    return host_ ? host_->unit_count() : 0u;
}

/**
 * THE HOST'S OWN THREAD (P0749, host clock in the picture). true while the host ticks on a thread of its own
 * (VivariumStartConfig::host_thread, set by boot()): advance() then files the frame's seconds and returns at once
 * with the views of the last finished tick, and every other call that would reach the host is answered from what
 * that thread handed over or is queued for it. false in every other case: advance() ticks on the caller's thread.
 */
bool GodotHostResourceManager::threaded() const {
    return worker_ != nullptr;
}

/** Ticks the host has run since boot (one per advance that reached it; on its own thread, per finished tick). */
uint64_t GodotHostResourceManager::tick_serial() const {
    return front_view(worker_, tick_serial_, &GodotHostViews::tick_serial_);
}

/** Wall time of the last tick in microseconds: advance + snapshots, measured on the thread that ran them. */
uint64_t GodotHostResourceManager::last_tick_usec() const {
    return front_view(worker_, tick_usec_, &GodotHostViews::tick_usec_);
}

/**
 * The proportional set size of this process in KiB, read from /proc/self/smaps_rollup - the
 * memory figure of acceptance A10 and of the reset check (PLAN 02.3). false, and out 0, when
 * the kernel offers no rollup: a missing measurement is never reported as a small one.
 */
bool GodotHostResourceManager::read_pss_kib(uint64_t& out) const {
    // ONE READER OF THE PSS: the cycle line of 03.6 (godot_cycle_measure.cpp) reads the same number
    // headless on Linux, where this manager does not exist. Qualified, because this member carries
    // the same name.
    return ::ase::adp::godot::read_pss_kib(out);
}

/**
 * The measurement line of 03.6 on this manager's host (godot_cycle_measure.hpp): begin sets the
 * cursors of every (unit, schedule) to the host's totals now, cycle writes the line of the cycle
 * that just ended. Both answer false without a host; cycle then writes "refused=no_host".
 */
bool GodotHostResourceManager::measure_begin(CycleMeasure& measure) const {
    if (worker_) {
        // The cursors are set by the host's thread between two ticks, from the totals it reads then; the
        // caller's struct names them. An unreadable unit shows as the line "measure cycles off" in the host's log.
        GodotHostMeasureJob job;
        job.key = &measure;
        job.begin = true;
        job.measure = measure;
        {
            const std::lock_guard<std::mutex> lock(worker_->mutex);
            worker_->measures.push_back(std::move(job));
        }
        return front_answers(worker_, answers_).running;
    }
    return host_ != nullptr && cycle_measure_begin(measure, *host_);
}

/**
 * The line of the cycle that just ended (godot_cycle_measure.hpp) written to the host's log as `prefix` + line,
 * and the cursors moved on. Without a thread of its own the line is written now; with one the request is queued
 * and the host's thread writes it between two ticks, from the cursors it set when measure_begin() was handed over
 * for this very `measure` - the caller's struct is not touched. true when the line went to the host's log, now or
 * by its thread; false when no host stands, and `line` then holds the refusal for the caller to print.
 */
bool GodotHostResourceManager::measure_cycle_note(CycleMeasure& measure, const std::string& prefix,
                                                  std::string& line) {
    if (worker_) {
        // THE MEMORY IS READ HERE, ON THE ASKING THREAD (PLAN_ASE_VIVARIUM_PREP_LOADER row 4.2): the kernel walks every
        // page of the process for smaps_rollup and holds its address space meanwhile; read on the host's thread
        // between two ticks, that walk lengthened the tick beside it (AC-AVT-ADP-GODOT-0004, 0010).
        GodotHostMeasureJob job;
        job.key = &measure;
        job.prefix = prefix;
        uint64_t pss_kib = 0u;
        job.pss_read = read_pss_kib(pss_kib) ? std::to_string(pss_kib) : std::string("unknown");
        {
            const std::lock_guard<std::mutex> lock(worker_->mutex);
            worker_->measures.push_back(std::move(job));
        }
        return true;
    }
    (void)measure_cycle(measure, line);
    if (host_ == nullptr) {
        return false;
    }
    return note((prefix + line).c_str()) == ase::kernel::HostStatusOk;
}

/**
 * measure_cycle_note for a run that writes a line per step: the line names no memory of the process, whose read
 * lengthens the tick beside it (godot_cycle_measure_step.hpp).
 */
bool GodotHostResourceManager::measure_step_note(CycleMeasure& measure, const std::string& prefix,
                                                 std::string& line) {
    if (worker_) {
        GodotHostMeasureJob job;
        job.key = &measure;
        job.prefix = prefix;
        {
            const std::lock_guard<std::mutex> lock(worker_->mutex);
            worker_->measures.push_back(std::move(job));
        }
        return true;
    }
    if (host_ == nullptr) {
        line = "cycle=" + std::to_string(measure.cycle + 1u) + " refused=no_host";
        return false;
    }
    (void)cycle_measure_line(measure, *host_, line, false);
    return note((prefix + line).c_str()) == ase::kernel::HostStatusOk;
}

/**
 * The census line of the run (B1076, cycle_measure_pools) written to the host's log as `prefix` + line: the storages
 * that grew since measure_begin() took the census, and the live entities at both points. The census reads the
 * registry, so it runs where the registry lives: with a thread of its own the request is queued to it, like
 * measure_cycle_note, and never read from the caller's thread. Same answer as measure_cycle_note.
 */
bool GodotHostResourceManager::measure_pools_note(CycleMeasure& measure, const std::string& prefix,
                                                  std::string& line) {
    if (worker_) {
        GodotHostMeasureJob job;
        job.key = &measure;
        job.pools = true;
        job.prefix = prefix;
        {
            const std::lock_guard<std::mutex> lock(worker_->mutex);
            worker_->measures.push_back(std::move(job));
        }
        return true;
    }
    if (host_ == nullptr) {
        line = "pools refused=no_host";
        return false;
    }
    (void)cycle_measure_pools(measure, *host_, line);
    return note((prefix + line).c_str()) == ase::kernel::HostStatusOk;
}

bool GodotHostResourceManager::measure_cycle(CycleMeasure& measure, std::string& line) {
    if (worker_) {
        line = "cycle=" + std::to_string(measure.cycle + 1u) + " refused=host_thread";  // measure_cycle_note is the way
        return false;
    }
    if (host_ == nullptr) {
        line = "cycle=" + std::to_string(measure.cycle + 1u) + " refused=no_host";
        return false;
    }
    return cycle_measure_line(measure, *host_, line);
}

/**
 * How often the host's App ran the named schedule - counted by its tick scheduler, never
 * derived here from simulated time. Answers like KernelEmbeddedHost::schedule_runs;
 * HostStatusInvalidState without a running host, which is then not asked at all. runs is 0
 * on every answer but HostStatusOk.
 */
HostStatus GodotHostResourceManager::schedule_runs(const char* schedule, uint64_t* runs) const {
    if (runs != nullptr) {
        *runs = 0u;
    }
    // Only a running host is asked: a stopped one would log its refusal, and the view measures on
    // every focus change - after a failed boot that would be one warning per window switch.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (worker_) {
        // the host's thread read every schedule after its last tick; the name finds the index
        const GodotHostAnswers& answers = front_answers(worker_, answers_);
        for (uint32_t i = 0u; i < answers.schedule_runs.size(); ++i) {
            if (std::string(KernelEmbeddedHost::schedule_name(i)) == schedule) {
                if (runs != nullptr) {
                    *runs = answers.schedule_runs[i];
                }
                return answers.schedule_known[i] != 0u ? ase::kernel::HostStatusOk : ase::kernel::HostStatusInvalidState;
            }
        }
        return ase::kernel::HostStatusNotFound;
    }
    return host_->schedule_runs(schedule, runs);
}

}  // namespace ase::adp::godot
