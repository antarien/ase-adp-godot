/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_clock_resource_manager.cpp
 * @brief       GodotHostWorker clock - the clock, wake and measure helpers of the host thread's pass
 * @description The bodies of the helpers godot_host_clock_resource_manager.hpp declares: the costliest units of one
 *              tick, the stage tick ratio and its conversions, the lock taken without a wait, the host's own run
 *              question, the newest steer per figure, and the wake of the host thread at its fixed step time. They
 *              stood in the anonymous namespaces of godot_host_resource_manager.cpp; the split of that source by
 *              purpose (register D3291) lays them here, every body and comment unchanged.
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
 *   Host thread (serve_hand)     Clock part (this file)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ pass of a tick │ ───────> │ host_wake_due, sleep_until_boot    │
 *   │ stage lines    │ <─────── │ ticks_per_ns, pass_costliest_units │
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

#include "godot_host_clock_resource_manager.hpp"

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iterator>
#include <limits>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ase::adp::godot {

/**
 * THE COSTLIEST UNITS OF ONE TICK (AC-AVT-ADP-GODOT-0004, register B3121). Only the schedules one of whose units
 * ran since the last read are walked, unit by unit; every pair's running total is differenced against its cursor and the
 * cursor moves on, so the answer is the time each unit spent in this tick alone. The `named` largest come back as
 * "unit@schedule=us" in falling order. The first read lays the cursors and names the time since the start.
 * THE RUN COUNT OF A SCHEDULE IS ITS OWN (register B3270): App::schedule_runs counts the schedule's TIER and raises it
 * only when the tier's first schedule runs (TickScheduler::runs), so a phased schedule of the Cyclic tier ran in a
 * tick whose count did not move, and its time was named in the next tick of Dissemination: ase-atmosphere@
 * Preservation=2542 in the tick of probe 74 (18:12:12.275) was the pass of 18:12:11.600 (log 1796850730).
 * EVERY UNIT OF A SCHEDULE RUNS ON ITS OWN PHASE (Vigilus 2026-12-10, rr1 22:31): one sentinel per schedule missed
 * the ticks in which other units of the schedule ran without it. In Dissemination ase-hydro and ase-terrain ran in
 * 14 of 95 frames, the other 33 units in 2; the sentinel did not move in the other 12, and the time of hydro and
 * terrain there was named in the next full pass (ase-terrain@Dissemination=2758 at 22:31:17.260, while the App
 * measured 709 us for its 21 systems in that tick). So every unit seen running in a schedule is its member, the run
 * count of every member is read in every tick, and the units not seen there yet are walked whenever a member moved
 * or the schedule has no member yet.
 */
std::string pass_costliest_units(CycleMeasure& measure, std::vector<uint64_t>& pair_runs,
                                 std::vector<std::vector<std::size_t>>& schedule_members,
                                 ase::kernel::KernelEmbeddedHost& host, std::size_t named) {
    std::vector<std::pair<uint64_t, std::size_t>> spent;
    const std::size_t width = measure.schedules.size();
    // reads one pair, books its time since the last read and answers whether it ran since then
    const auto read_pair = [&](std::size_t u, std::size_t s) {
        const std::size_t at = u * width + s;
        uint64_t now = 0u;
        uint64_t runs = 0u;
        if (host.unit_time(measure.units[u].c_str(), measure.schedules[s].c_str(), &now, &runs) !=
            ase::kernel::HostStatusOk) {
            return false;
        }
        if (now > measure.seen_us[at]) {
            spent.emplace_back(now - measure.seen_us[at], at);
        }
        measure.seen_us[at] = now;
        const bool moved = runs != pair_runs[at];
        pair_runs[at] = runs;
        return moved;
    };
    for (std::size_t s = 0u; s < width; ++s) {
        std::vector<std::size_t>& members = schedule_members[s];
        bool moved = members.empty();
        for (const std::size_t u : members) {
            moved = read_pair(u, s) || moved;
        }
        if (!moved) {
            continue;  // no member of the schedule ran in this tick
        }
        for (std::size_t u = 0u; u < measure.units.size(); ++u) {
            if (pair_runs[u * width + s] > 0u) {
                continue;  // a member, read above
            }
            (void)read_pair(u, s);
            if (pair_runs[u * width + s] > 0u) {
                members.push_back(u);
            }
        }
    }
    const std::size_t keep = spent.size() < named ? spent.size() : named;
    std::partial_sort(spent.begin(), spent.begin() + static_cast<std::ptrdiff_t>(keep), spent.end(),
                      [](const auto& a, const auto& b) { return a.first > b.first; });
    std::string line;
    for (std::size_t i = 0u; i < keep; ++i) {
        const std::size_t at = spent[i].second;
        line += (line.empty() ? "" : " ") + measure.units[at / measure.schedules.size()] + "@" +
                measure.schedules[at % measure.schedules.size()] + "=" + std::to_string(spent[i].first);
    }
    // EVERY UNIT OF THE TICK, NOT ONLY THE NAMED ONES (AC-AVT-ADP-GODOT-0004, operator 2026-12-09 18:15): the sum of
    // all unit-schedule pairs that ran in this tick, so the line that names the costliest units also says how much of
    // the tick's CPU time the units hold at all; the rest of cpu_us ran outside every unit (the App frame between the
    // systems, the handover, the page faults of a first pass). Probe 74 of the adapter budget run 18:02 named five
    // units with 9417 us of a 22634 us cpu tick, and the rest was nowhere.
    if (!spent.empty()) {
        uint64_t all_us = 0u;
        for (const auto& pair : spent) all_us += pair.first;
        line += " | all units=" + std::to_string(all_us) + " us over " + std::to_string(spent.size()) + " pairs";
    }
    return line;
}

/** Ticks of stage_tick per nanosecond of boot_nanos since the worker's origin, measured on the host thread; 0 while
 *  no nanosecond has passed since the origin. */
double ticks_per_ns(const GodotHostWorker& hand) {
    const int64_t span_ns = ase::utils::boot_nanos() - hand.tick_origin_ns;
    const uint64_t now = stage_tick();
    if (span_ns <= 0 || now <= hand.tick_origin) {
        return 0.0;
    }
    return static_cast<double>(now - hand.tick_origin) / static_cast<double>(span_ns);
}

/** The nanoseconds of a tick span the stage fields hold, at the ratio ticks_per_ns measured; 0 while no ratio
 *  stands, a span past the field gives its largest value. */
uint32_t ticks_to_ns(uint32_t ticks, double per_ns) {
    if (!(per_ns > 0.0)) {
        return 0u;
    }
    const double span_ns = static_cast<double>(ticks) / per_ns;
    const auto field_max = static_cast<double>(std::numeric_limits<uint32_t>::max());
    return span_ns < field_max ? static_cast<uint32_t>(span_ns) : std::numeric_limits<uint32_t>::max();
}

/** The boot time of a filed stage_tick stamp, the start of the host thread's first pass span (serve_hand); 0 for the
 *  stamp 0 laid before the first filed frame, and 0 while no ratio stands. */
int64_t boot_of_tick(const GodotHostWorker& hand, uint64_t tick, double per_ns) {
    if (tick == 0u || tick <= hand.tick_origin || !(per_ns > 0.0)) {
        return 0;
    }
    return hand.tick_origin_ns + static_cast<int64_t>(static_cast<double>(tick - hand.tick_origin) / per_ns);
}

/**
 * THE HOST THREAD NEVER SLEEPS ON THE LOCK (AC-AVT-ADP-GODOT-0010, register B2456). A thread that blocks in
 * std::mutex::lock marks the mutex contended, and the main thread's next unlock in advance_handover must then wake it
 * with a system call inside its frame call: the stage lines of run 1796657801 measured the lock stage at 1102 to
 * 1813 ns while frames came back to back. The host thread asks with try_lock and gives its core away between two
 * asks; the main thread holds the lock only for a handful of stores, so a later ask finds it free, and the mutex
 * never turns contended through this side.
 */
void take_without_wait(std::unique_lock<std::mutex>& lock) {
    while (!lock.try_lock()) {
        std::this_thread::yield();
    }
}

// The host's thread asks its own host whether it runs (read_answers, serve_hand). running() is the frame call's
// question and reads the set the front holds: the frame thread's, without a lock, and empty at the boot.
bool host_runs(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host) {
    return host && host->state() == ase::kernel::HostStateRunning;
}

/**
 * THE STICK IS A STATE, NOT AN EVENT (register B1860). The view files one steer per frame while the stick is off its
 * rest and once when it comes back (godot_vivarium_figure.cpp, follow_figure), and AvatarHostStikSystem writes the
 * NET_INP_* of the figure from every steer it takes, so of the steers one tick takes only the newest acts. Delivered
 * as filed, every steer since the last pass met the port before one tick: with frames faster than ticks 33 steers met
 * the queue of HostRequestsMax and KernelHostPortRegistry refused one at every tick (window run 2026-12-03 12:22:
 * 471 full spells of avatar.stick.v1). Of the steers of a figure only the newest stays: walked from the newest, an
 * older steer of a figure already seen is dropped, its state was overwritten before any tick read it. In a pass that
 * ticks the newest goes to the port before the tick; in a pass without a tick it waits in `waiting`, so the port
 * takes at most one steer per figure and tick. Every other request keeps its place and its order.
 */
void keep_newest_steer(std::vector<GodotHostRequest>& requests, std::vector<GodotHostRequest>& waiting,
                       const std::string& port, const std::string& operation, bool ticks) {
    std::vector<GodotHostRequest> kept;
    kept.reserve(requests.size());
    std::unordered_set<uint32_t> steered;  // the figures whose newest steer is already kept or waiting
    for (auto it = requests.rbegin(); it != requests.rend(); ++it) {
        const bool steer = !it->note && it->port == port && it->operation == operation;
        if (steer && !steered.insert(it->input.object_id).second) {
            continue;  // an older stick state of a figure whose newer one stands
        }
        if (steer && !ticks) {
            waiting.push_back(std::move(*it));  // the pass runs no tick: the state goes with the next one that does
            continue;
        }
        kept.push_back(std::move(*it));
    }
    requests.assign(std::make_move_iterator(kept.rbegin()), std::make_move_iterator(kept.rend()));
}

/**
 * The boot time the host's thread wakes at next (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 2): the next fixed
 * step time `step_due_ns`. Before the first frame (`frame_ns` 0) the thread looks again after GODOT_HOST_WAKE_IDLE_NS;
 * a step time already passed wakes it at once.
 */
int64_t host_wake_due(int64_t step_due_ns, int64_t frame_ns, int64_t now_ns) {
    if (frame_ns <= 0) {
        return now_ns + GODOT_HOST_WAKE_IDLE_NS;
    }
    return step_due_ns > now_ns ? step_due_ns : now_ns;
}

/** True when the thread's next fixed step time has come: a frame was filed once and the boot clock reached it. */
bool host_step_due(int64_t step_due_ns, int64_t frame_ns, int64_t now_ns) {
    return frame_ns > 0 && now_ns >= step_due_ns;
}

/** Sleep the calling thread until `due_ns` of the boot clock (ase::utils::boot_nanos, CLOCK_BOOTTIME). */
void sleep_until_boot(int64_t due_ns) {
    timespec due{};
    due.tv_sec = static_cast<time_t>(due_ns / ase::utils::NANOS_PER_SECOND);
    due.tv_nsec = static_cast<long>(due_ns % ase::utils::NANOS_PER_SECOND);
    while (::clock_nanosleep(CLOCK_BOOTTIME, TIMER_ABSTIME, &due, nullptr) == EINTR) {
    }
}

}  // namespace ase::adp::godot
