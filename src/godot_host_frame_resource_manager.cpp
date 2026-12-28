/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_frame_resource_manager.cpp
 * @brief       GodotHostResourceManager frame - the frame call of the main thread: draw clock, filing, swap
 * @description GodotHostResourceManager::advance, advance_handover and advance_span, the call the window makes once
 *              per frame: it advances the draw clock, files the frame's seconds for the host thread, takes a finished
 *              set by one load and one store and swaps it in; without a host thread it ticks the host itself.
 *              tick_host runs the one tick of the host, lays the pending start patches, files the real position and
 *              reads the snapshot; last_call_stages reads the stage times the frame call laid (P2137).
 *              They stood in godot_host_resource_manager.cpp; the split of that source by
 *              purpose (register D3291, P2115) lays them here, their bodies and comments unchanged but for the take
 *              of the set (register B2456).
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
 *   Main thread (advance)          Host thread (serve_hand)
 *   ┌──────────────────────┐      ┌────────────────────────────────────┐
 *   │ filed frames         │ ───> │ drains the frames, runs the tick   │
 *   │ load + store of ready│ <─── │ lays a set only into an empty slot │
 *   └──────────────────────┘      └────────────────────────────────────┘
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

#include "godot_host_check_resource_manager.hpp"   // file_real, carried_real: the real position of tick_host
#include "godot_host_clock_resource_manager.hpp"   // stage_tick, stage_span_ticks: the stage stamps of the call
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostHandover, front_set

#include <ase/adp/godot/godot_figure_step.hpp>  // figure_draw_clock_start, _advance, _drop: the draw clock
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>         // GODOT_AWAY_NOTE_S, GODOT_STEP_*
#include <ase/kernel/kernel_embedded_host.hpp>  // HostStatus and its values
#include <ase/utils/boot_clock.hpp>             // boot_nanos: the tick's own wall time (advance_span)

#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace ase::adp::godot {

// THE CHAIN OF THE FRAME CALL STANDS ON ONE STRETCH OF CODE (register B3587, AC-AVT-ADP-GODOT-0010): in the adapter
// build of 2026-12-17 its functions lay on three code pages far apart (advance_handover 0x493b80, advance 0x4bca60,
// figure_draw_clock_* 0x548970 in libase_adp_godot.so), and the first frame call after the budget scenario took
// 2074 ns (run 1797476656). The attribute hot sends each of them to .text.hot, which the linker lays side by side
// before the rest of .text, so a cold call walks one or two pages instead of three
[[gnu::hot]]
HostStatus GodotHostResourceManager::advance_handover(double elapsed_s) {
    const uint64_t entry_tick = stage_tick();  // the first stage stamp (GodotHostWorker::stage_entry_ticks)
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    // A FRAME OF NEGATIVE OR UNMEASURED LENGTH IS REFUSED HERE, AS THE KERNEL REFUSES IT ON THE SINGLE-THREAD PATH
    // (KernelEmbeddedHost::advance, AC-AVT-ADP-GODOT-0005): filed into the thread's sum it would take seconds from the
    // frames before it and the step would answer OK; the main thread is told at once, the sum stays as it was. This
    // manager is the front and holds no host (host_ lives on back_, on the thread): the line goes through note(),
    // which hands it to the thread like every other line of the front.
    if (!std::isfinite(elapsed_s) || elapsed_s < 0.0) {
        const std::string line = "frame refused: elapsed_s " + std::to_string(elapsed_s) +
                                 " is negative or not finite, the host thread files nothing";
        (void)note(line.c_str());
        return ase::kernel::HostStatusInvalidArgument;
    }
    // Never capped, never dropped: the seconds of this frame join those of the frames since the thread's last drain,
    // and the thread runs its next tick with all of them. THE MAIN THREAD NEVER WAITS AND TAKES NO LOCK
    // (AC-AVT-ADP-GODOT-0010, GodotHostWorker): a frame that finds the filing slot still full keeps its seconds here
    // and files them with a later frame; the views of the last set stand meanwhile, as after a frame without a tick.
    GodotHostWorker& hand = *worker_;
    hand.stage_head_ticks.store(stage_span_ticks(hand.front_head_tick, entry_tick), std::memory_order_relaxed);
    hand.front_elapsed_s += elapsed_s;
    if (!(hand.front_longest_s >= elapsed_s)) {
        hand.front_longest_s = elapsed_s;
    }
    hand.front_frames += 1u;
    const uint64_t asked_tick = stage_tick();
    // front → host thread: the frames go in only while the thread has drained the slot (GodotHostWorker::filed)
    if (!hand.filed.load(std::memory_order_acquire)) {
        hand.elapsed_s = hand.front_elapsed_s;
        hand.longest_s = hand.front_longest_s;
        hand.frames = hand.front_frames;
        hand.call_top_ticks = hand.front_call_top_ticks;  // the longest call since the filing before, under the gate
        hand.filed_tick.store(asked_tick, std::memory_order_relaxed);  // the thread reads it as boot time (boot_of_tick)
        hand.frame_ns.store(static_cast<int64_t>(elapsed_s * static_cast<double>(ase::utils::NANOS_PER_SECOND)),
                            std::memory_order_relaxed);
        hand.filed.store(true, std::memory_order_release);
        hand.front_elapsed_s = 0.0;
        hand.front_longest_s = 0.0;
        hand.front_frames = 0u;
        hand.front_call_top_ticks = 0u;
    }
    // front → host thread: the given-up sets go by one pointer into an empty slot; the thread frees them
    if (hand.front_spent && hand.spent.load(std::memory_order_relaxed) == nullptr) {
        hand.spent.store(hand.front_spent.release(), std::memory_order_release);
    }
    // host thread → front: a finished tick, taken by one load and one store (register B2456): the thread never takes
    // a set back out of the slot (serve_hand, GodotHostWorker::waiting_set), so no exchange is needed, and the stores
    // of this call leave the store buffer after the call instead of inside it. The exchange was the one locked
    // instruction of the frame call and waited for every store before it to reach the lines the thread holds: the
    // first call of the budget run of 2026-12-27 07:26 spent lock_ns=771 of sum_ns=1070 in this stage.
    std::unique_ptr<GodotHostHandover> ready;
    if (GodotHostHandover* const laid = hand.ready.load(std::memory_order_acquire); laid != nullptr) {
        hand.ready.store(nullptr, std::memory_order_release);
        ready.reset(laid);
    }
    // no signal: the thread wakes itself at its next fixed step time (GodotHostWorker::step_due_ns, host_wake_due)
    const uint64_t locked_tick = stage_tick();
    hand.stage_entry_ticks.store(stage_span_ticks(entry_tick, asked_tick), std::memory_order_relaxed);
    hand.stage_lock_ticks.store(stage_span_ticks(asked_tick, locked_tick), std::memory_order_relaxed);
    hand.front_last_tick = locked_tick;
    if (!ready) {
        hand.stage_adopt_ticks.store(0u, std::memory_order_relaxed);
        hand.stage_swap_ticks.store(0u, std::memory_order_relaxed);
        return ase::kernel::HostStatusOk;  // no tick finished since the last frame: the views stand
    }
    // THE FRAME CALL ONLY SWAPS (AC-AVT-ADP-GODOT-0010, ARCH_ASE_KERNEL_EMBEDDED Bridge to the Drawing): the host's
    // thread finished the set whole, views, answers, stamp and the store it laid (hand_over, lay_back_store); here
    // only its head line is read and pointers change hands. Every getter reads the set it holds (front_view, running,
    // advance for the stamp), so nothing of it is copied here.
    const HostStatus status = ready->status;
    std::swap(hand.front, ready);  // ONE POINTER: the set is the front now, `ready` holds the set it drew before
    GodotHostHandover& taken = *hand.front;
    // a store the set brings goes in by pointer; the one it replaces rides back to the thread in the set given up
    if (taken.raster_store) {
        if (ready) {
            ready->raster_store = std::move(hand.front_raster);
        }
        hand.front_raster = std::move(taken.raster_store);
    }
    if (taken.flat_store) {
        if (ready) {
            ready->flat_store = std::move(hand.front_flat);
        }
        hand.front_flat = std::move(taken.flat_store);
    }
    const uint64_t adopted_tick = stage_tick();
    if (ready) {
        // the set given up goes to the thread next frame; one the thread has not taken yet waits behind it, so the
        // frame call frees nothing (the thread frees both, and gets every ground buffer back)
        ready->older = std::move(hand.front_spent);
        hand.front_spent = std::move(ready);
    }
    hand.stage_adopt_ticks.store(stage_span_ticks(locked_tick, adopted_tick), std::memory_order_relaxed);
    const uint64_t swapped_tick = stage_tick();
    hand.stage_swap_ticks.store(stage_span_ticks(adopted_tick, swapped_tick), std::memory_order_relaxed);
    hand.front_last_tick = swapped_tick;
    return status;
}

// RUNNING

// on the stretch of the frame call in .text.hot, beside advance_handover and the draw clock (register B3587)
[[gnu::hot]]
/**
 * File the absolute real position (all frames so far plus `elapsed_s`, never capped, never
 * dropped - the world has no pause) on the real port, run the host for its one tick
 * (KernelEmbeddedHost::advance) and read both snapshots. A long frame is a return from the
 * background: ase-time sets its clock forward to the filed position in one write and reports
 * the position it laid (TIM_REAL_LAID_S); until then the span stands as pending.
 *
 * The host gets the frame's own seconds and nothing more. A jump is one write into ase-time's
 * clock through the seek or date port; every module computes the span up to the new time in
 * its own pass, so no time is handed in beyond the frame.
 */
HostStatus GodotHostResourceManager::advance(double elapsed_s) {
    const uint64_t head_tick = stage_tick();  // the head stage stamp (GodotHostWorker::stage_head_ticks)
    // THE COLD LINES OF THE CALL ARE ASKED AT ONCE (register B2456, AC-AVT-ADP-GODOT-0010): the first call after a pause
    // without frames measured head_ns=280, entry_ns=220 and tail_ns=210 (adapter run 2026-12-08 03:58:55.846, the call
    // right after the criterion), each stage a miss on a line the gap had evicted, taken one after the other. The lines
    // every call touches are known here: the draw clock, the mailbox, filing, front and stage lines of the worker, and
    // the head line of the set the front holds. Asked together they arrive side by side, so a cold call waits about one
    // miss instead of one per stage; a warm call finds them in its cache and the prefetch costs nothing.
    __builtin_prefetch(&draw_clock_, 1);
    if (GodotHostWorker* const cold = worker_.get(); cold != nullptr) {
        __builtin_prefetch(&cold->ready, 1);
        __builtin_prefetch(&cold->filed, 1);
        __builtin_prefetch(&cold->front, 1);
        __builtin_prefetch(&cold->stage_entry_ticks, 1);
        /* THE SETS OF THE SWAP ARE WRITTEN, NOT ONLY READ (register B3587, AC-AVT-ADP-GODOT-0010): the budget run of
         * 2026-12-20 02:51 named adopt as the largest stage of the frame call, 500 to 781 ns, while the head asked the
         * front set for reading only. adopt moves raster_store and flat_store of the set that comes in into this
         * manager, moves the stores of the front back into it and chains the front as older: both head lines of both
         * sets, the incoming one written last by the host thread, are asked here with the intent to write, side by
         * side with the other lines of the call. */
        if (GodotHostHandover* const shown = cold->front.get(); shown != nullptr) {
            __builtin_prefetch(shown, 1);
            __builtin_prefetch(&shown->older, 1);
        }
        if (GodotHostHandover* const incoming = cold->ready.load(std::memory_order_relaxed); incoming != nullptr) {
            __builtin_prefetch(incoming, 1);
            __builtin_prefetch(&incoming->older, 1);
        }
    }
    // THE DRAW CLOCK (PLAN_ASE_TICK T.5 point 1, AC-AVT-ADP-GODOT-0007). It starts at the simulated time of the wall
    // clock the boot left, the Kinetic time plus its account, or 0 before the first advance; from there it advances by
    // exactly every frame the host is given, so it stays two fixed steps behind the simulated wall clock and never
    // waits for the host's thread. Only the account's net takes time back from it (figure_draw_clock_drop).
    // With a host thread the stamp of the state stands in the head line of the set the front holds, the line the
    // frame call reads when it swaps a set in; without one it stands in this manager's members.
    if (!draw_clock_.started) {
        const GodotHostHandover* held = front_set(worker_);
        const bool known = held != nullptr ? held->kinetic_known : kinetic_known_;
        figure_draw_clock_start(draw_clock_, known ? (held != nullptr ? held->wall_s : kinetic_wall_s_) : 0.0);
    }
    figure_draw_clock_advance(draw_clock_, elapsed_s);
    if (worker_) {
        // THE HEAD OF THE CALL IS A STAGE OF ITS OWN (register B2456, AC-AVT-ADP-GODOT-0010): the four stages of
        // advance_handover summed 140 to 251 ns in red runs, so the microsecond lies before or around them.
        // advance_handover closes the head with its own entry stamp and lays it before it files the frame, so the
        // thread reads it with that frame and the head costs one clock read, not two
        worker_->front_head_tick = head_tick;
    }
    // the host ticks on its own thread: file the frame, take what it handed over; without one, tick it here
    const HostStatus status = worker_ ? advance_handover(elapsed_s) : advance_span(elapsed_s, elapsed_s);
    const GodotHostHandover* drawn = front_set(worker_);
    figure_draw_clock_drop(draw_clock_, drawn != nullptr ? drawn->dropped_s : kinetic_dropped_s_);
    if (worker_ && status == ase::kernel::HostStatusOk) {
        // the first frame call measured 321 ns from head to swap while the criterion saw a microsecond (B2456): the
        // tail after advance_handover is the last stretch of the call no stage timed. It starts at the last stamp
        // advance_handover read, so it costs one clock read; a refused frame laid no such stamp and lays no tail.
        // The thread reads it with the pass after the one that drained this frame, since the frame was filed before
        const uint64_t tail_tick = stage_tick();
        worker_->stage_tail_ticks.store(stage_span_ticks(worker_->front_last_tick, tail_tick),
                                        std::memory_order_relaxed);
        // the whole call, head to tail, raises the longest since the last filing (front_call_top_ticks), a field of
        // the front's own line: the next filing lays it into the mailbox, so no store here meets a line of the thread
        const uint32_t call_ticks = stage_span_ticks(head_tick, tail_tick);
        if (call_ticks > worker_->front_call_top_ticks) {
            worker_->front_call_top_ticks = call_ticks;
        }
    }
    return status;
}

HostStatus GodotHostResourceManager::advance_span(double elapsed_s, double longest_s) {
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    // The tick's own wall time, on the thread that runs it: advance + real position + snapshots (P0749).
    // The thread's own CPU time of the same span is taken by serve_hand on the worker thread around this call
    // (hand.tick_cpu_us): a wall time far above it is a thread that waited for a core, near it is work of the pass
    const int64_t start_ns = ase::utils::boot_nanos();
    const HostStatus status = tick_host(elapsed_s, longest_s);
    tick_usec_ = static_cast<uint64_t>(ase::utils::boot_nanos() - start_ns) / 1000u;
    tick_serial_ += 1u;
    return status;
}

HostStatus GodotHostResourceManager::tick_host(double elapsed_s, double longest_s) {
    // Never capped, never dropped: NaN and infinity reach the host unchanged and are refused there
    // with its own warning. The host runs its one tick of the frame; the absolute real position is
    // filed after it, and a long frame - the background time - moves it by the whole span at once.
    // ase-time sets its clock forward to it in one write, and every module computes the span up to
    // the new time in its own pass: a return is the same case as a jump.
    uint32_t steps = 0u;
    const HostStatus status = host_->advance(elapsed_s, &steps);
    if (status != ase::kernel::HostStatusOk) {
        return status;  // this frame is refused; the host said why
    }
    elapsed_in_s_ += elapsed_s;
    last_steps_ = steps;
    tick_count_ += steps;
    // The tick drained the scene port: the start patches still pending take the room it freed (B1298).
    const HostStatus laid = lay_patches();
    if (laid != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_LAY, laid);
    }
    // The position goes as whole real days and the seconds of that day by the length of the real day the
    // clock record carries (B1233). Before the first clock record no length stands and no position is
    // filed; the position is absolute, so the first frame after that record files it whole.
    if (clock_.known) {
        const HostStatus filed = file_real(*host_, config_, elapsed_in_s_, clock_.real_day_s);
        if (filed != ase::kernel::HostStatusOk) {
            return fail(GODOT_STEP_ADVANCE, filed);
        }
    }
    // A long frame opens a return: its seconds stand as pending until the clock record shows
    // ase-time laid the position this frame filed.
    // On the host's own thread one tick takes the seconds of every frame since the last one: the return is the
    // LONGEST single frame, never their sum, and the pending span is the whole span the clock has to lay.
    if (longest_s > GODOT_AWAY_NOTE_S) {
        return_real_s_ = elapsed_in_s_;
        pending_s_ += elapsed_s;
    }

    const HostStatus read = read_snapshot();
    if (read != ase::kernel::HostStatusOk) {
        return fail(GODOT_STEP_SNAPSHOT, read);
    }
    // The filed position and the laid one meet as whole real days and the float seconds of that day the
    // star carries; float rounding of the seconds is monotone.
    if (return_real_s_ > 0.0 && clock_.known &&
        clock_.real_laid_s >= carried_real(return_real_s_, clock_.real_day_s)) {
        return_real_s_ = 0.0;
        pending_s_ = 0.0;
    }
    return ase::kernel::HostStatusOk;
}

/**
 * The stage times of the last call of advance() on the main thread (P2137): the six stamps the call laid into its
 * worker (GodotHostWorker::stage_*_ticks, register B2456), each turned into nanoseconds with the counter rate the
 * host thread logs them with. All 0 on a manager without a thread of its own, where the call has no stages.
 */
GodotHostCallStages GodotHostResourceManager::last_call_stages() const {
    GodotHostCallStages stages;
    if (!worker_) {
        return stages;
    }
    const double per_ns = ticks_per_ns(*worker_);
    stages.entry_ns = ticks_to_ns(worker_->stage_entry_ticks.load(std::memory_order_relaxed), per_ns);
    stages.lock_ns = ticks_to_ns(worker_->stage_lock_ticks.load(std::memory_order_relaxed), per_ns);
    stages.adopt_ns = ticks_to_ns(worker_->stage_adopt_ticks.load(std::memory_order_relaxed), per_ns);
    stages.swap_ns = ticks_to_ns(worker_->stage_swap_ticks.load(std::memory_order_relaxed), per_ns);
    stages.head_ns = ticks_to_ns(worker_->stage_head_ticks.load(std::memory_order_relaxed), per_ns);
    stages.tail_ns = ticks_to_ns(worker_->stage_tail_ticks.load(std::memory_order_relaxed), per_ns);
    return stages;
}

}  // namespace ase::adp::godot
