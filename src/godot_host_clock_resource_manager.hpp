#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_clock_resource_manager.hpp
 * @brief       GodotHostWorker clock - the stage counter, the fixed step and the wake of the host thread
 * @description The cycle counter the frame call stamps its stages with, the fixed step of the Kinetic tier in boot
 *              nanoseconds, and the declarations of the clock, wake and measure helpers the host thread's pass
 *              (serve_hand) calls, private to the parts of GodotHostResourceManager under src. They stood in the
 *              anonymous namespaces of godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291) lays them here and their bodies into godot_host_clock_resource_manager.cpp, every
 *              name, signature and comment unchanged. No public header includes this one.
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
 *   Main thread (front)          Host thread (back_)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ stage_tick()   │ ───────> │ ticks_per_ns, ticks_to_ns          │
 *   │ stage stamps   │          │ host_wake_due, sleep_until_boot    │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostRequest: what the helpers read

#include <ase/adp/godot/godot_cycle_measure.hpp>     // CycleMeasure: the unit and schedule cursors of one pass
#include <ase/kernel/kernel_embedded_host.hpp>       // KernelEmbeddedHost: unit_time and state of the host
#include <ase/utils/boot_clock.hpp>                  // boot_nanos: the stage ticks of a target without a counter
#include <ase/utils/clock.hpp>                       // NANOS_PER_SECOND: the fixed step in boot nanoseconds

#include <cstddef>
#include <cstdint>
#include <limits>  // numeric_limits: the largest span a stage field holds (stage_span_ticks)
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#if defined(__x86_64__) || defined(__i386__)
#include <x86intrin.h>  // __rdtsc: the stage stamps of the frame call (stage_tick, register B2456)
#endif

namespace ase::adp::godot {

/**
 * THE STAGE STAMPS OF THE FRAME CALL COME OFF THE CYCLE COUNTER (register B2456, AC-AVT-ADP-GODOT-0010): a cold
 * CLOCK_BOOTTIME read goes through the vDSO page and its data line, a counter read touches no memory (probe
 * b2456_stamp_counter_1652: seven boottime reads over 1000 ticks in 399 of 400 rounds, seven counter reads in 4 of
 * 400). x86 reads the time stamp counter, arm64 the virtual counter; another target reads boot_nanos, so its ticks are
 * nanoseconds and the ratio the thread measures comes out at one.
 */
inline uint64_t stage_tick() {
#if defined(__x86_64__) || defined(__i386__)
    return __rdtsc();
#elif defined(__aarch64__)
    uint64_t value = 0u;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(value));
    return value;
#else
    return static_cast<uint64_t>(ase::utils::boot_nanos());
#endif
}

/** The ticks from one stage_tick stamp to a later one as the stage fields hold them; a counter that ran back gives 0,
 *  a span past the field gives its largest value. */
// On the frame call's stretch beside stage_tick (B2456).
inline uint32_t stage_span_ticks(uint64_t from_tick, uint64_t to_tick) {
    if (to_tick <= from_tick) {
        return 0u;
    }
    const uint64_t span = to_tick - from_tick;
    const auto field_max = static_cast<uint64_t>(std::numeric_limits<uint32_t>::max());
    return static_cast<uint32_t>(span < field_max ? span : field_max);
}

/** One fixed step of the Kinetic tier in nanoseconds of the boot clock: 1/30 s (TIER_CONFIGS[Kinetic].interval). */
inline constexpr int64_t kHostStepNs = ase::utils::NANOS_PER_SECOND / 30;

// THE CLOCK AND THE MEASURE OF ONE PASS: defined in godot_host_clock_resource_manager.cpp, called by serve_hand

/** The five costliest unit@schedule pairs of the tick just run, from the run counts of every schedule's members. */
std::string pass_costliest_units(CycleMeasure& measure, std::vector<uint64_t>& pair_runs,
                                 std::vector<std::vector<std::size_t>>& schedule_members,
                                 ase::kernel::KernelEmbeddedHost& host, std::size_t named);
/** Ticks of stage_tick per nanosecond of boot_nanos since the worker's origin; 0 while no nanosecond passed. */
double ticks_per_ns(const GodotHostWorker& hand);
/** The nanoseconds of a tick span the stage fields hold; 0 while no ratio stands, the field's largest past it. */
uint32_t ticks_to_ns(uint32_t ticks, double per_ns);
/** The boot time of a filed stage_tick stamp, the start of the first pass span; 0 for stamp 0 or without a ratio. */
int64_t boot_of_tick(const GodotHostWorker& hand, uint64_t tick, double per_ns);
/** Take the worker's lock by try_lock and yield between asks, so the mutex never turns contended (B2456). */
void take_without_wait(std::unique_lock<std::mutex>& lock);
/** Whether the host the thread holds runs: its own question, never the frame call's (read_answers, serve_hand). */
bool host_runs(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host);

// THE WAKE OF THE HOST THREAD: defined in godot_host_clock_resource_manager.cpp, called before each pass

/** Of the steers of a figure only the newest stays; in a pass without a tick it waits for the next (B1860). */
void keep_newest_steer(std::vector<GodotHostRequest>& requests, std::vector<GodotHostRequest>& waiting,
                       const std::string& port, const std::string& operation, bool ticks);
/** The boot time the host's thread wakes at next: the next fixed step time, or one idle frame before the first. */
int64_t host_wake_due(int64_t step_due_ns, int64_t frame_ns, int64_t now_ns);
/** True when the thread's next fixed step time has come: a frame was filed once and the boot clock reached it. */
bool host_step_due(int64_t step_due_ns, int64_t frame_ns, int64_t now_ns);
/** Sleep the calling thread until `due_ns` of the boot clock (ase::utils::boot_nanos, CLOCK_BOOTTIME). */
void sleep_until_boot(int64_t due_ns);

}  // namespace ase::adp::godot
