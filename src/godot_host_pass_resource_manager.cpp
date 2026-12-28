/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_pass_resource_manager.cpp
 * @brief       GodotHostResourceManager pass - one pass of the host thread: wake, deliver, tick, hand over
 * @description GodotHostResourceManager::serve_hand, the pass the host's own thread runs at every fixed step time:
 *              it wakes on the boot clock, takes the requests and measure jobs the front filed, delivers them,
 *              runs the tick, names the frame call's stages, the costliest units, the figure stands and the start
 *              readings, and lays the handover set the front adopts. It stood in godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3291) lays it here, its body and every comment
 *              unchanged.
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
 *   Main thread (front)          Host thread (serve_hand)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ advance()      │ <─────── │ GodotHostHandover via ready        │
 *   │ filed frames   │ ───────> │ requests, measure jobs, the tick   │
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
#include "godot_host_thread_resource_manager.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>  // VivariumStartOps: op_steer of the figure stick port
#include <ase/adp/godot/godot_vivarium_watch.hpp>  // thread_cpu_usec: the pass's own CPU time
#include <ase/adp/godot/host/types.hpp>            // GODOT_LOG_SOURCE, GODOT_HOST_WAKE_IDLE_NS
#include <ase/adp/godot/patch/types.hpp>           // GODOT_CODE_UNKNOWN: a stage not known yet
#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/utils/boot_clock.hpp>
#include <ase/utils/clock.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <sys/resource.h>  // getrusage: the page faults and switches of the tick (B3174)

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;

bool GodotHostResourceManager::serve_hand(GodotHostWorker& hand) {
    std::vector<GodotHostRequest> requests;
    std::vector<GodotHostMeasureJob> jobs;
    std::unique_ptr<GodotHostHandover> spent;  // freed when this pass returns, outside the lock (AC-AVT-ADP-GODOT-0010)
    double elapsed_s = 0.0;
    double longest_s = 0.0;
    uint32_t frames = 0u;
    uint32_t call_top_ticks = 0u;  // the longest frame call the front laid with these frames (call_top_ticks)
    {
        std::unique_lock<std::mutex> lock(hand.mutex, std::defer_lock);
        take_without_wait(lock);
        // THE THREAD WAKES ITSELF AT EVERY FIXED STEP TIME (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 2): the main
        // thread never signals, since waking a waiting thread is a system call in its frame; this thread sleeps
        // outside the lock until the next step time of the boot clock, so a request, a measure job or the stop is
        // seen at the latest one fixed step after it was filed, and a filed frame never wakes it.
        while (!(hand.stop || !hand.requests.empty() || !hand.measures.empty() ||
                 host_step_due(hand.step_due_ns, hand.frame_ns.load(std::memory_order_relaxed),
                               ase::utils::boot_nanos()))) {
            const int64_t due_ns = host_wake_due(hand.step_due_ns, hand.frame_ns.load(std::memory_order_relaxed),
                                                 ase::utils::boot_nanos());
            lock.unlock();
            sleep_until_boot(due_ns);
            // THE FRAME CALL'S LINES STAY WARM ON EVERY WAKE (register B3145, AC-AVT-ADP-GODOT-0010): the prefetch
            // after a tick never runs before the first frame, since no pass is due while frame_ns is 0, so the
            // lines of the first frame call went cold between the boot and that call (red adapter runs: 761 and
            // 941 ns, green ones 19 and 29 ns). The same lines are asked on every wake that runs no pass; a prefetch
            // reads no field of the front, so it races with nothing and never stalls this thread.
            __builtin_prefetch(&draw_clock_, 0, 2);
            __builtin_prefetch(&hand.ready, 0, 2);
            __builtin_prefetch(&hand.filed, 0, 2);
            __builtin_prefetch(&hand.front, 0, 2);
            __builtin_prefetch(&hand.stage_entry_ticks, 0, 2);
            __builtin_prefetch(hand.laid, 0, 2);
            take_without_wait(lock);
        }
        spent.reset(hand.spent.exchange(nullptr, std::memory_order_acquire));
        if (hand.stop) {
            return false;
        }
        requests.swap(hand.requests);
        jobs.swap(hand.measures);
    }
    // the frames the front filed (GodotHostWorker::filed): read only while the gate stands, cleared after the read,
    // so the front lays the frames it kept meanwhile with its next call
    if (hand.filed.load(std::memory_order_acquire)) {
        elapsed_s = hand.elapsed_s;
        longest_s = hand.longest_s;
        frames = hand.frames;
        call_top_ticks = hand.call_top_ticks;
        hand.filed.store(false, std::memory_order_release);
        // THE FIRST FRAME CALL, TIMED ON THIS THREAD (register B2456, AC-AVT-ADP-GODOT-0010): the frame call lays the
        // stamps of its stages and nothing more; at the first drain this thread takes them as the first call's, whole
        // (from entering the call to its last stage), and names them once below. A drain of more than one frame names
        // the stages of the newest call it holds.
        if (!hand.first_named && hand.first_call_ns.load(std::memory_order_relaxed) == 0u && frames > 0u) {
            // the frame call laid counter ticks (stage_tick); this thread turns them into nanoseconds
            const double per_ns = ticks_per_ns(hand);
            const uint64_t stages =
                static_cast<uint64_t>(ticks_to_ns(hand.stage_entry_ticks.load(std::memory_order_relaxed), per_ns)) +
                ticks_to_ns(hand.stage_lock_ticks.load(std::memory_order_relaxed), per_ns) +
                ticks_to_ns(hand.stage_adopt_ticks.load(std::memory_order_relaxed), per_ns) +
                ticks_to_ns(hand.stage_swap_ticks.load(std::memory_order_relaxed), per_ns);
            // the head of advance() before advance_handover belongs to the call, never to the four stages: the red
            // runs broke at a first call whose four stages stayed below 260 ns (B2456)
            const uint64_t call = stages + ticks_to_ns(hand.stage_head_ticks.load(std::memory_order_relaxed), per_ns);
            const uint32_t span = static_cast<uint32_t>(
                stages < std::numeric_limits<uint32_t>::max() ? stages : std::numeric_limits<uint32_t>::max());
            hand.first_stages_ns.store(span, std::memory_order_relaxed);
            hand.first_call_ns.store(static_cast<uint32_t>(call < std::numeric_limits<uint32_t>::max()
                                                               ? call
                                                               : std::numeric_limits<uint32_t>::max()),
                                     std::memory_order_relaxed);
        }
    }
    // the sets the front gave up, newest first: each ground buffer one carries was swapped out by an adopted set
    for (GodotHostHandover* given = spent.get(); given != nullptr; given = given->older.get()) {
        take_buffer_back(hand.raster_buffers, given->raster_store, true);
        take_buffer_back(hand.flat_buffers, given->flat_store, true);
    }
    // the chain, its ground buffers taken back, goes to the sets hand_over fills again (reuse_sets, B3587)
    while (spent) {
        std::unique_ptr<GodotHostHandover> next = std::move(spent->older);
        spent->older = std::move(hand.reuse_sets);
        hand.reuse_sets = std::move(spent);
        spent = std::move(next);
    }
    // between two ticks: what the main thread asked since the last one goes in first, so the tick sees it. The room
    // of a port belongs to the kernel (KernelHostPortRegistry): only its answer to a submit says whether the port
    // takes a request, never a count on this side (deliver_requests keeps only the set of ports that answered
    // Capacity in one delivery). What a full port held back goes again at every delivery, before the newer requests
    // of its port; a port that answers Capacity keeps that request and every later one of that port in hand.held, in
    // their order, so each delivery asks a full port once. The kernel writes the
    // first refusal of a full spell whole and counts the rest into one line at the take that ends it.
    hand.held.insert(hand.held.end(), std::make_move_iterator(requests.begin()),
                     std::make_move_iterator(requests.end()));
    requests.swap(hand.held);
    hand.held.clear();
    std::vector<GodotHostRequest> waiting;  // the newest steer of each figure, for the next pass that ticks (B1860)
    keep_newest_steer(requests, waiting, config_.figure_stick_port, config_.ops->op_steer, frames > 0u && host_runs(host_));
    deliver_requests(requests);
    hand.held.swap(requests);
    hand.held.insert(hand.held.end(), std::make_move_iterator(waiting.begin()),
                     std::make_move_iterator(waiting.end()));
    run_measures(hand, jobs);
    // THE STAGES OF THE LAST FRAME CALL (GodotHostWorker::stage_entry_ticks, register B2456): a sum above the longest
    // named so far gets one line, so a frame call that ran over AC-AVT-ADP-GODOT-0010 names the stage that took it.
    // the frame call laid counter ticks (stage_tick, register B2456); the line names nanoseconds
    const double stage_per_ns = ticks_per_ns(hand);
    const uint32_t stage_entry = ticks_to_ns(hand.stage_entry_ticks.load(std::memory_order_relaxed), stage_per_ns);
    const uint32_t stage_lock = ticks_to_ns(hand.stage_lock_ticks.load(std::memory_order_relaxed), stage_per_ns);
    const uint32_t stage_adopt = ticks_to_ns(hand.stage_adopt_ticks.load(std::memory_order_relaxed), stage_per_ns);
    const uint32_t stage_swap = ticks_to_ns(hand.stage_swap_ticks.load(std::memory_order_relaxed), stage_per_ns);
    const uint32_t stage_head = ticks_to_ns(hand.stage_head_ticks.load(std::memory_order_relaxed), stage_per_ns);
    // laid after the frame was filed
    const uint32_t stage_tail = ticks_to_ns(hand.stage_tail_ticks.load(std::memory_order_relaxed), stage_per_ns);
    const uint64_t stage_sum =
        static_cast<uint64_t>(stage_entry) + stage_lock + stage_adopt + stage_swap + stage_head + stage_tail;
    if (stage_sum > hand.stage_top_ns) {
        hand.stage_top_ns = static_cast<uint32_t>(stage_sum < std::numeric_limits<uint32_t>::max()
                                                      ? stage_sum
                                                      : std::numeric_limits<uint32_t>::max());
        const std::string line = "frame call stages rose: head_ns=" + std::to_string(stage_head) +
                                 " entry_ns=" + std::to_string(stage_entry) +
                                 " lock_ns=" + std::to_string(stage_lock) + " adopt_ns=" +
                                 std::to_string(stage_adopt) + " swap_ns=" + std::to_string(stage_swap) +
                                 " tail_ns=" + std::to_string(stage_tail) + " sum_ns=" + std::to_string(stage_sum);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    // THE LONGEST WHOLE CALL SINCE THE FILING BEFORE (GodotHostWorker::call_top_ticks): read under the filed gate with
    // the frames, so every call the main thread made counts and this thread writes no line the frame call writes
    const uint32_t call_top = ticks_to_ns(call_top_ticks, stage_per_ns);
    if (call_top > hand.call_top_ns) {
        hand.call_top_ns = call_top;
        const std::string line = "longest frame call rose: call_ns=" + std::to_string(call_top) +
                                 ", frames in this drain " + std::to_string(frames);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    const uint32_t first_call = hand.first_call_ns.load(std::memory_order_relaxed);
    if (!hand.first_named && first_call > 0u) {
        hand.first_named = true;
        const uint32_t first_stages = hand.first_stages_ns.load(std::memory_order_relaxed);
        const std::string line = "first frame call took " + std::to_string(first_call) + " ns, its stages " +
                                 std::to_string(first_stages) + " ns, frames in its drain " + std::to_string(frames);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    // A SET THAT WAITED FOR THE SLOT GOES IN AT THE FIRST TURN THAT FINDS IT EMPTY (register B2456): a turn without
    // a pass would otherwise leave the front one tick behind until the next pass
    if (hand.waiting_set && hand.ready.load(std::memory_order_acquire) == nullptr) {
        hand.laid = hand.waiting_set.get();
        hand.ready.store(hand.waiting_set.release(), std::memory_order_release);
    }
    // ONE PASS PER FIXED STEP TIME (PLAN_ASE_TICK T.4 point 2): the pass runs when the step time came, with the boot
    // time since the last pass; the account of the scheduler turns it into whole steps (KINETIC_STEPS_MAX). Step times
    // the thread slept through are not run one by one: the next step time is laid one step after now.
    const int64_t pass_now_ns = ase::utils::boot_nanos();
    if (!host_runs(host_) ||
        !host_step_due(hand.step_due_ns, hand.frame_ns.load(std::memory_order_relaxed), pass_now_ns)) {
        return true;
    }
    // the first pass spans from the boot time of the frame the front filed (boot_of_tick); every later one from the
    // pass before it
    const int64_t first_ns =
        boot_of_tick(hand, hand.filed_tick.load(std::memory_order_relaxed), ticks_per_ns(hand));
    const int64_t pass_from_ns = hand.step_last_ns > 0 ? hand.step_last_ns : first_ns;
    const int64_t pass_span_ns =
        pass_from_ns > 0 && pass_from_ns < pass_now_ns ? pass_now_ns - pass_from_ns : kHostStepNs;
    hand.step_last_ns = pass_now_ns;
    hand.step_due_ns = (hand.step_due_ns > 0 ? hand.step_due_ns : pass_now_ns) + kHostStepNs;
    if (hand.step_due_ns <= pass_now_ns) {
        hand.step_due_ns = pass_now_ns + kHostStepNs;
    }
    elapsed_s = static_cast<double>(pass_span_ns) / static_cast<double>(ase::utils::NANOS_PER_SECOND);
    longest_s = elapsed_s;
    // THE SLOW TIERS OF THE TICK (GodotHostWorker::tick_window_tiers): one schedule of each slow tier, its run count
    // before and after the tick; a count that grew names the tier as run inside it
    constexpr const char* tick_window_probes[] = {"Coordination", "Preservation", "Regulation"};
    uint64_t tier_runs_before[3] = {0u, 0u, 0u};
    for (uint32_t probe = 0u; probe < 3u; ++probe) {
        (void)host_->schedule_runs(tick_window_probes[probe], &tier_runs_before[probe]);
    }
    // The pass's own CPU time on this worker thread, beside its wall time tick_usec_: the outran line reads
    // hand.tick_cpu_us; advance_span runs on back_, which holds no worker_ of its own to write it into
    // and what the thread waited on beside its CPU time: page faults and switches of the tick (B3174), so a wall
    // time far above the CPU time names its wait instead of standing unexplained
    rusage usage_begun{};
    (void)::getrusage(RUSAGE_THREAD, &usage_begun);
    const uint64_t pass_cpu_begun_us = thread_cpu_usec();
    const HostStatus status = advance_span(elapsed_s, longest_s);
    hand.tick_cpu_us = thread_cpu_usec() - pass_cpu_begun_us;
    (void)::getrusage(RUSAGE_THREAD, &hand.tick_usage);
    hand.tick_usage.ru_minflt -= usage_begun.ru_minflt;
    hand.tick_usage.ru_majflt -= usage_begun.ru_majflt;
    hand.tick_usage.ru_nvcsw -= usage_begun.ru_nvcsw;
    hand.tick_usage.ru_nivcsw -= usage_begun.ru_nivcsw;
    uint32_t tick_tiers = 0u;
    for (uint32_t probe = 0u; probe < 3u; ++probe) {
        uint64_t runs_after = 0u;
        if (host_ && host_->schedule_runs(tick_window_probes[probe], &runs_after) == ase::kernel::HostStatusOk &&
            runs_after > tier_runs_before[probe]) {
            tick_tiers |= 1u << probe;
        }
    }
    // THE COSTLIEST UNITS OF THE TICK (GodotHostWorker::pass_units): laid once from the bundle and the schedules
    // ase-ecs names, read after every tick outside its own timing; the five largest pairs of the tick are named
    if (hand.pass_units.schedules.empty() && host_) {
        for (const VivariumBundleUnit& unit : bundle_.units) {
            hand.pass_units.units.push_back(unit.unit);
        }
        for (uint32_t i = 0u; i < KernelEmbeddedHost::schedule_count(); ++i) {
            hand.pass_units.schedules.emplace_back(KernelEmbeddedHost::schedule_name(i));
        }
        hand.pass_units.seen_us.assign(hand.pass_units.units.size() * hand.pass_units.schedules.size(), 0u);
        hand.pass_pair_runs.assign(hand.pass_units.units.size() * hand.pass_units.schedules.size(), 0u);
        hand.pass_schedule_members.assign(hand.pass_units.schedules.size(), std::vector<std::size_t>{});
    }
    const std::string tick_units =
        host_ ? pass_costliest_units(hand.pass_units, hand.pass_pair_runs, hand.pass_schedule_members, *host_, 5u)
              : std::string();
    // A tick over one frame (GODOT_HOST_WAKE_IDLE_NS, the frame of view.frame_budget_ms) after one within it names
    // its costliest units in the tick itself, so the last step before a run stops is read too; the line is written
    // after the handover is laid (hand.ready below), so the front never waits on it (AC-AVT-ADP-GODOT-0010)
    const bool over_frame = tick_usec_ * static_cast<uint64_t>(ase::utils::NANOS_PER_MICRO) >
                            static_cast<uint64_t>(GODOT_HOST_WAKE_IDLE_NS);
    if (over_frame) {
        hand.tick_over_frame_count += 1u;
    }
    const bool over_frame_edge =
        over_frame && host_ != nullptr && (!hand.tick_over_frame || tick_usec_ > hand.tick_over_frame_top_us);
    if (over_frame) {
        hand.tick_over_frame_top_us = hand.tick_over_frame && tick_usec_ < hand.tick_over_frame_top_us
                                          ? hand.tick_over_frame_top_us : tick_usec_;
    }
    hand.tick_over_frame = over_frame;
    // THE LONGEST TICK OF THE SECOND (GodotHostWorker::tick_window_top_us): kept per tick, named at the end of a second
    // only when it outran the frame span it served
    const int64_t tick_now_ns = ase::utils::boot_nanos();
    if (hand.tick_window_ns == 0) {
        hand.tick_window_ns = tick_now_ns;
    }
    hand.tick_window_ticks += 1u;
    if (tick_usec_ > hand.tick_window_top_us) {
        hand.tick_window_top_us = tick_usec_;
        hand.tick_window_cpu_us = hand.tick_cpu_us;
        hand.tick_window_span_us = static_cast<uint64_t>(elapsed_s * static_cast<double>(ase::utils::NANOS_PER_SECOND) /
                                                         static_cast<double>(ase::utils::NANOS_PER_MICRO));
        hand.tick_window_steps = last_steps_;
        hand.tick_window_tiers = tick_tiers;
        hand.tick_window_units = tick_units;
    }
    if (tick_now_ns - hand.tick_window_ns >= ase::utils::NANOS_PER_SECOND) {
        if (hand.tick_window_top_us > hand.tick_window_span_us) {
            std::string tiers;
            for (uint32_t probe = 0u; probe < 3u; ++probe) {
                if ((hand.tick_window_tiers & (1u << probe)) != 0u) {
                    tiers += tiers.empty() ? "" : "+";
                    tiers += tick_window_probes[probe];
                }
            }
            const std::string line = "host tick outran its frames: longest tick_us=" +
                                     std::to_string(hand.tick_window_top_us) + ", cpu_us=" +
                                     std::to_string(hand.tick_window_cpu_us) + ", wait_us=" +
                                     std::to_string(hand.tick_window_top_us > hand.tick_window_cpu_us
                                                        ? hand.tick_window_top_us - hand.tick_window_cpu_us
                                                        : 0u) +
                                     ", span_us=" +
                                     std::to_string(hand.tick_window_span_us) + ", steps=" +
                                     std::to_string(hand.tick_window_steps) + ", slow tiers in it " +
                                     (tiers.empty() ? std::string("none") : tiers) + ", ticks in second " +
                                     std::to_string(hand.tick_window_ticks) + ", costliest units " +
                                     (hand.tick_window_units.empty() ? std::string("none") : hand.tick_window_units);
            (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
        }
        hand.tick_window_ns = tick_now_ns;
        hand.tick_window_top_us = 0u;
        hand.tick_window_cpu_us = 0u;
        hand.tick_window_span_us = 0u;
        hand.tick_window_steps = 0u;
        hand.tick_window_tiers = 0u;
        hand.tick_window_units.clear();
        hand.tick_window_ticks = 0u;
    }
    // THE FRAME CALL'S LINES STAY IN THE SHARED CACHE (register B2456, AC-AVT-ADP-GODOT-0010): the first frame call
    // after a long criterion found its lines evicted (fast adapter run 2026-12-08 04:39:33, head_ns=541 entry_ns=130,
    // sum 701 ns, measured 1 us); the prefetch at the head of advance asks them too close to their first read to hide
    // the misses. This thread asks the same lines after every tick, so they stay in the cache both cores share and the
    // cold frame call waits on that cache instead of on memory. A prefetch is no access: it reads no field of the
    // front, so the main thread's lines stay its own (no data race), and it never stalls this thread.
    __builtin_prefetch(&draw_clock_, 0, 2);
    __builtin_prefetch(&hand.ready, 0, 2);
    __builtin_prefetch(&hand.filed, 0, 2);
    __builtin_prefetch(&hand.front, 0, 2);
    __builtin_prefetch(&hand.stage_entry_ticks, 0, 2);
    __builtin_prefetch(hand.laid, 0, 2);
    // THE STAND LINE (GodotHostWorker::stands_noted, AC-AVT-ADP-GODOT-0013): this thread read the figures of the pass
    // into the views of this instance (read_figures), before they leave by the handover; it names how many figures of
    // the body port the physics holds on its ground, one line per change of either count. The worker belongs to the
    // front instance, so the line stands here, where the thread holds it, and never in read_figures.
    uint32_t grounded = 0u;
    for (const VivariumFigureStandView& stand : figure_stands_) {
        grounded += stand.ground ? 1u : 0u;
    }
    const auto bodies = static_cast<uint32_t>(figures_.size());
    const uint32_t counts = (grounded << 16u) | (bodies & 0xFFFFu);
    if (counts != hand.stands_noted) {
        hand.stands_noted = counts;
        const std::string line = "figure stands changed: grounded=" + std::to_string(grounded) + " of stands=" +
                                 std::to_string(figure_stands_.size()) + ", figures=" + std::to_string(bodies);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    // THE START LINE (GodotHostWorker::start_noted): the readings of the start hold from the views this thread just
    // read, the same views the handover gives the front; the patches count as announced up to the first one whose
    // stage or condition is not known yet, as the start hold reads the beds from place 0 on
    uint32_t announced = 0u;
    for (const VivariumPatchView* bed = get_patch_at(0u);
         bed != nullptr && bed->stage != GODOT_CODE_UNKNOWN && bed->cond_known; bed = get_patch_at(announced)) {
        ++announced;
    }
    const auto streams = static_cast<uint32_t>(get_streams().size());
    const VivariumPatchView* focused = get_patch_at(0u);
    const bool terrain = terrain_generation() > 0u;
    const bool brooks = stream_generation() > 0u;
    const bool templates = template_generation() > 0u;
    const bool focus = focused != nullptr && focused->place == 0u;
    const bool sky = get_sky().known;
    const bool clock = get_clock().known;
    // a set the front gave back is filled again (B3587): its buffers keep their capacity, none goes back to the system
    std::unique_ptr<GodotHostHandover> reuse = std::move(hand.reuse_sets);
    if (reuse) {
        hand.reuse_sets = std::move(reuse->older);
    }
    std::unique_ptr<GodotHostHandover> done = hand_over(status, std::move(reuse));
    // THE READY SLOT HAS ONE FILLER AND ONE EMPTIER (register B2456, AC-AVT-ADP-GODOT-0010): this thread never takes
    // a set back out of hand.ready, since a take on both sides needs the exchange, the one locked instruction of the
    // frame call, which waited for every store of the call to reach the lines this thread holds (lock_ns=771 of
    // sum_ns=1070 in the budget run of 2026-12-27 07:26). The set held back by the pass before, which the front
    // never saw, is replaced here: its ground buffer comes back, its refusal goes on with the new set.
    std::unique_ptr<GodotHostHandover> untaken = std::move(hand.waiting_set);
    if (untaken) {
        if (untaken->status != ase::kernel::HostStatusOk && done->status == ase::kernel::HostStatusOk) {
            done->status = untaken->status;  // a refusal the front has not taken yet is not lost to the next tick
        }
        // The views of a set the front did not take are replaced whole; its tiles are numbered in the log of their
        // own tick already, so its buffer only comes back to be laid up to this one (T.7b, T.25 point 2).
        take_buffer_back(hand.raster_buffers, untaken->raster_store, false);
        take_buffer_back(hand.flat_buffers, untaken->flat_store, false);
    }
    lay_back_store(hand.raster_buffers, done->raster, done->raster_store);
    lay_back_store(hand.flat_buffers, done->flat, done->flat_store);
    // THE GROUND OF THE START LINE IS THE STORE THE FRONT WILL DRAW: with a host thread the tiles go into the buffers
    // laid just above, never into the grnd_rst_ of this manager, so the reading comes from the store this set carries;
    // a tick that laid no new store keeps the ground the line named before
    const bool ground_before = hand.start_noted != UINT64_MAX && (hand.start_noted & 1u) != 0u;
    const bool ground = done->raster_store ? done->raster_store->holds_tiles(0u) : ground_before;
    const uint64_t readings = (static_cast<uint64_t>(announced & 0xFFFFu) << 32u) |
                              (static_cast<uint64_t>(streams & 0xFFFFu) << 16u) | (ground ? 1u : 0u) |
                              (terrain ? 2u : 0u) | (brooks ? 4u : 0u) | (templates ? 8u : 0u) | (focus ? 16u : 0u) |
                              (sky ? 32u : 0u) | (clock ? 64u : 0u);
    if (readings != hand.start_noted) {
        hand.start_noted = readings;
        const std::string line =
            "start readings changed: patches_announced=" + std::to_string(announced) +
            ", streams=" + std::to_string(streams) + ", ground=" + std::to_string(ground ? 1 : 0) +
            ", terrain=" + std::to_string(terrain ? 1 : 0) + ", stream_gen=" + std::to_string(brooks ? 1 : 0) +
            ", templates=" + std::to_string(templates ? 1 : 0) + ", focus=" + std::to_string(focus ? 1 : 0) +
            ", sky=" + std::to_string(sky ? 1 : 0) + ", clock=" + std::to_string(clock ? 1 : 0);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    // the set goes in only once the front emptied the slot; until then it waits in hand.waiting_set, and the set in
    // the slot is one tick older, as after a frame the front skipped
    if (hand.ready.load(std::memory_order_acquire) == nullptr) {
        hand.laid = done.get();
        hand.ready.store(done.release(), std::memory_order_release);
    } else {
        hand.waiting_set = std::move(done);
    }
    if (over_frame_edge) {
        const std::string line = "host tick over one frame: tick_us=" + std::to_string(tick_usec_) + ", cpu_us=" +
                                 std::to_string(hand.tick_cpu_us) + ", minor_faults=" +
                                 std::to_string(hand.tick_usage.ru_minflt) + ", major_faults=" +
                                 std::to_string(hand.tick_usage.ru_majflt) + ", voluntary_switches=" +
                                 std::to_string(hand.tick_usage.ru_nvcsw) + ", involuntary_switches=" +
                                 std::to_string(hand.tick_usage.ru_nivcsw) + ", ticks over the frame since the last line " +
                                 std::to_string(hand.tick_over_frame_count) + ", costliest units " +
                                 (tick_units.empty() ? std::string("none") : tick_units);
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
        hand.tick_over_frame_count = 0u;
    }
    return true;
}

}  // namespace ase::adp::godot
