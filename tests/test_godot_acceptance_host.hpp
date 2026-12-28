#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE EMBEDDED HOST'S STEP
 *
 * @file        test_godot_acceptance_host.hpp
 * @design      DSGN_066
 * @brief       host_tick_budget, host_run_end and main_wait: the step of the embedded host as the window runs it
 * @description The scenarios that boot the embedded host on the vivarium bundle of the build, the boot the window runs
 *              (window_boot, test_godot_acceptance_world.hpp: the host ticks on a thread of its own), and judge one
 *              step per frame:
 *                host_tick_budget  the unit under AC-AVT-CLIENT-ANDROID-0002 (60 frames each second), judged by
 *                                  AC-AVT-ADP-GODOT-0004: advances the host once per frame of frame_s of wall time
 *                                  for seconds and records tick_ms (last_tick_usec of the step) and over_ms (tick_ms
 *                                  minus budget_ms, at least 0); stolen_ms, the time the hypervisor took, is a
 *                                  reading beside them. The loading under the start screen is no step of the game:
 *                                  the first judged step follows the frame in which every unit is ready
 *                host_run_end      the unit under AC-AVT-CLIENT-ANDROID-0006: abort is 0 when a step ended OK, else 1
 *                main_wait         AC-AVT-ADP-GODOT-0010 (PLAN_ASE_TICK): the wall time the main thread spends in
 *                                  the frame call, in microseconds
 *
 *              THE UNITS OF A LATE STEP (register T0715): host_tick_budget lays the cycle measure of the window
 *              (VivariumView::lay_cycles: every unit of the bundle, every schedule, every organ port) and has the
 *              host's thread write the line of each frame into the log of the run (measure_cycle_note), marked with
 *              the frame; at the end it reads the lines around the last step beyond the budget back (take_log_lines),
 *              the step whose sample stopped the run, since a step before from_s of the measure is never judged
 *              into tick_diag, which the program appends to the detail of a red nominal run. A red then names the
 *              unit whose systems carried the step, and binds its writer, never the writer of this program.
 *
 *              THE CAUSES OF EVERY LATE STEP (operator 2026-12-17): the last late step alone named a different system
 *              from run to run, so no session could work the causes down in order. host_tick_budget keeps every step
 *              over the budget from from_s of the measure on, reads the engine's pass systems line each of them hands
 *              over (late_causes) and lays the sum per system into the trace (LateSystem: steps, sum, maximum, the wait
 *              reading) and the late steps by whether a line named them (LateSteps). The verdict row carries both, and
 *              the judge ranks the systems by their time over the whole window (lib/goal_effect.py late_step_systems).
 *
 *              Every number comes from the criterion; a parameter the criterion does not name stops the scenario with
 *              an empty trace. ONE TARGET, ONE SOURCE (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp,
 *              the unit of ase-adp-godot-acceptance-test, includes this header and names the scenarios in
 *              scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-09
 * @modified    2026-12-27
 * @version     00.00.01.00016 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_core.hpp"
#include "test_godot_acceptance_log.hpp"
#include "test_godot_acceptance_sample.hpp"
#include "test_godot_acceptance_world.hpp"
#include "test_godot_host_support.hpp"

#include <fstream>

#include <ase/tests/acceptance_core_time.hpp>
#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace ase::adp::godot::test {

namespace host_acc = ase::tests::acceptance;

// Frames the host thread may run after the last measured one until the measure line of the last late step stands in
// the log: the thread writes a queued line between two ticks, at its next wake, and the log reaches the file later.
inline constexpr uint32_t TICK_NOTE_FLUSH_FRAMES = 60u;

/**
 * Seconds a scenario of the running game waits for the loading of the world: the bound of AC-AVT-ADP-GODOT-0013, read
 * from its file, so the start screen and the running game hold one number (R0246). A world that still loads at its end
 * is measured from there on (load_world). NaN when that file names none, which leaves the trace empty and red.
 */
inline float load_hold_s() {
    static const float hold = [] {
        const std::string file = "AC-AVT-ADP-GODOT-0013.json";
        const host_acc::Criterion start = host_acc::parse_criterion(
            file, ase::fileio::read_text(ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, file)));
        return start.fault.empty() && start.measure.bound > 0.0f ? start.measure.bound : std::nanf("");
    }();
    return hold;
}

/** Per budget_ms of a run of host_tick_budget: the measure lines of the units around its last step beyond the budget. */
inline std::map<std::string, std::string>& tick_diag() {
    static std::map<std::string, std::string> diag;
    return diag;
}

/** The names host_tick_budget reads, every one required of the criterion. */
inline const std::vector<std::string>& tick_params() {
    static const std::vector<std::string> names = {"frame_s", "budget_ms", "seconds"};
    return names;
}

/**
 * The loading of the world, before any step of the game is judged: one frame each frame_s of wall time until every
 * unit of the bundle reports its first load over, as the start screen holds the window, at most load_hold_s(). False
 * when the host ends a frame in error or the hold has no number.
 */
inline bool load_world(AdapterEnvironment& env, float frame_s) {
    if (std::isnan(load_hold_s())) {
        return false;
    }
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(static_cast<double>(frame_s)));
    auto due = std::chrono::steady_clock::now();
    const auto frames = static_cast<uint32_t>(load_hold_s() / frame_s);
    for (uint32_t i = 0u; i < frames && !env.resources.units_ready(); ++i) {
        due += frame;
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return false;
        }
        std::this_thread::sleep_until(due);
    }
    return true;
}

/** The units that still load, by name with their phase; empty once every unit is ready. */
inline std::string units_loading(const AdapterEnvironment& env) {
    const std::vector<VivariumUnitView>& units = env.resources.get_units();
    std::string loading;
    for (std::size_t u = 0u; u < units.size(); ++u) {
        if (!unit_ready(units[u])) {
            loading += " " + env.resources.get_bundle().units[u].unit + " at phase " + std::to_string(units[u].phase);
        }
    }
    return loading;
}

/** The cycle measure of the window over the booted host: every unit, every schedule, every organ port. */
inline CycleMeasure host_cycles(AdapterEnvironment& env) {
    CycleMeasure cycles;
    for (const VivariumBundleUnit& unit : env.resources.get_bundle().units) {
        cycles.units.push_back(unit.unit);
    }
    for (uint32_t s = 0u; s < ase::kernel::KernelEmbeddedHost::schedule_count(); ++s) {
        cycles.schedules.emplace_back(ase::kernel::KernelEmbeddedHost::schedule_name(s));
    }
    const VivariumStartConfig start = vivarium_config(env.bundle);
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        cycles.organ_words.emplace_back(GodotHostResourceManager::organ_word(c));
        cycles.organ_ports.push_back(start.organ_ports[c]);
    }
    return cycles;
}

/**
 * The free swap of the machine in kB, read from the line SwapFree of /proc/meminfo; -1 when the line is not there.
 * THE MACHINE NAMES ITS SHARE OF A LATE STEP (P1092): in the adapter budget run judged 2026-12-18 16:46:39 the
 * costliest late entries waited, not computed (PerceptionVisGazeSystem 21519 us, 21196 of it off the core, one major
 * fault), while the swap of the machine held 148 kB free of 16777212 kB. A red detail that names the free swap at the
 * start of the window and the major faults inside it tells such a run apart from a step the engine made slow.
 */
inline int64_t swap_free_kib() {
    std::ifstream meminfo("/proc/meminfo");
    std::string line;
    while (std::getline(meminfo, line)) {
        if (line.rfind("SwapFree:", 0) == 0) {
            return std::strtoll(line.c_str() + 9, nullptr, 10);
        }
    }
    return -1;
}

/** The major page faults of the whole test process (host thread included) since its start. */
inline uint64_t major_faults_process() {
    struct rusage use {};
    if (getrusage(RUSAGE_SELF, &use) != 0) {
        return 0u;
    }
    return static_cast<uint64_t>(use.ru_majflt);
}

/** Steps of the embedded host, one per frame, over the boot the window runs; an empty trace when it does not boot. */
inline host_acc::Trace host_tick_budget(const std::vector<host_acc::Param>& params) {
    host_acc::Trace trace;
    for (const std::string& name : tick_params()) {
        if (std::isnan(host_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = host_acc::param_of(params, "frame_s");
    const float budget_ms = host_acc::param_of(params, "budget_ms");
    const float seconds = host_acc::param_of(params, "seconds");
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    // AN EMPTY TRACE NAMES ITS EXIT (PLAN_ASE_TICK P2): the budget run of 12-12 09:12 judged 0004 "the scenario
    // recorded no signal over_ms" after 34.7 s and no line said whether the boot or the loading ended it; the reason
    // stands in tick_diag under the budget_ms of the run, which the program appends to the red nominal detail.
    const std::string run_key = std::to_string(budget_ms);
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        tick_diag()[run_key] = "the host did not boot: status " + std::to_string(static_cast<int>(env.booted));
        return trace;
    }
    // THE LOADING IS WAITED FOR, NEVER JUDGED HERE (register B5098): a unit that still loads at the end of the hold is
    // the red of AC-AVT-ADP-GODOT-0023, and the steps from there on are judged like every other. Once per process: the
    // counter probe steps the same host and does not wait a second hold.
    static const bool stepped = load_world(env, frame_s);
    const std::string loading = units_loading(env);
    if (!stepped) {
        tick_diag()[run_key] = "the host refused a step of the loading, or AC-AVT-ADP-GODOT-0013 names no hold; units "
                               "loading:" + loading;
        return trace;
    }
    const std::string beside = loading.empty() ? "" : "; the steps were judged beside units still loading after " +
                                                      std::to_string(load_hold_s()) + " s:" + loading;
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    // THE FRAME IS PACED TO frame_s OF WALL TIME (B2328): with host_thread the step runs on the host's thread and
    // advance() only swaps the handover, so a loop without pacing ends before the host finished a step and
    // last_tick_usec keeps the 0 of the boot (run 1796650356: 300 calls in 9 log lines, the counter never broke).
    // The window draws one frame each frame_s, so each sample is the step the handover of that frame carries.
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(static_cast<double>(frame_s)));
    // THE UNITS OF EACH STEP (T0715): the line is written between two ticks, outside the step last_tick_usec measures.
    CycleMeasure cycles = host_cycles(env);
    const bool cycles_valid = cycle_measure_valid(cycles);
    const bool cycles_ready = cycles_valid && env.resources.measure_begin(cycles);
    std::vector<std::string> earlier;
    (void)take_log_lines(earlier);  // the cursor past every line before this run
    tick_diag().erase(run_key);
    uint32_t late_over = frames;
    // every late step of the judged window, the measure's own window and bound where the run is watched (late_causes)
    std::vector<uint32_t> late;
    const uint32_t judged_from = host_acc::detail::index_from(frame_s, trace.watch.armed ? trace.watch.from_s : 0.0f);
    const float late_bound = trace.watch.armed ? trace.watch.bound : 0.0f;
    const int64_t swap_free_start = swap_free_kib();
    const uint64_t faults_start = major_faults_process();
    step_sample_begin();
    std::vector<host_acc::StolenSample> stolen = {host_acc::stolen_sample()};  // one before the run, one after each frame
    auto due = std::chrono::steady_clock::now();
    for (uint32_t i = 0u; i < frames; ++i) {
        if (host_acc::stopped(trace)) {
            break;
        }
        due += frame;
        const ase::kernel::HostStatus advanced = env.resources.advance(static_cast<double>(frame_s));
        if (advanced != ase::kernel::HostStatusOk) {
            // the third exit names itself as the boot and the loading do: the frame and the status the host answered
            tick_diag()[run_key] = "the host refused step " + std::to_string(i) + " of " + std::to_string(frames) +
                                   ": status " + std::to_string(static_cast<int>(advanced)) + beside;
            step_sample_end();
            return host_acc::Trace{};
        }
        const float tick_ms = static_cast<float>(env.resources.last_tick_usec()) / 1000.0f;
        // the criterion judges the whole time of the step; the time the hypervisor took in the frames it spans is a
        // reading beside it (stolen_between, acceptance_core_time.hpp), never taken off
        stolen.push_back(host_acc::stolen_sample());
        const size_t spanned = static_cast<size_t>(std::ceil(tick_ms / (frame_s * 1000.0f))) + 1u;
        const size_t from = stolen.size() > spanned ? stolen.size() - 1u - spanned : 0u;
        const float stolen_ms = static_cast<float>(host_acc::stolen_between(stolen[from], stolen.back()) * 1000.0);
        const float over_ms = tick_ms > budget_ms ? tick_ms - budget_ms : 0.0f;
        host_acc::record(trace, "stolen_ms", stolen_ms);
        host_acc::record(trace, "tick_ms", tick_ms);
        host_acc::record(trace, "over_ms", over_ms);
        if (over_ms > 0.0f) {
            late_over = i;
        }
        if (i >= judged_from && over_ms > late_bound) {
            late.push_back(i);
        }
        if (cycles_ready) {
            std::string refused;
            (void)env.resources.measure_step_note(cycles, tick_mark(i), refused);
        }
        std::this_thread::sleep_until(due);
    }
    step_sample_end();
    const uint64_t faults_window = major_faults_process() - faults_start;
    if (!cycles_ready) {
        // no mark stands in the log, so no late step can be named: each counts as unnamed, never as none
        trace.late_steps.unnamed = static_cast<uint32_t>(late.size());
        tick_diag()[run_key] = std::string("no late step is named: ") +
                               (cycles_valid ? "measure_begin" : "cycle_measure_valid") + " refused the cycle measure" + beside;
        return trace;
    }
    if (late_over == frames) {
        return trace;
    }
    // the lines up to the one of the last late frame, read as the host's thread writes them
    std::vector<std::string> lines;
    const std::string wanted = tick_mark(late_over);
    bool written = false;
    for (uint32_t k = 0u; k < TICK_NOTE_FLUSH_FRAMES && !written; ++k) {
        due += frame;
        (void)env.resources.advance(static_cast<double>(frame_s));
        std::this_thread::sleep_until(due);
        std::vector<std::string> fresh;
        (void)take_log_lines(fresh);
        for (const std::string& line : fresh) {
            written = written || plain_line(line).find(wanted) != std::string::npos;
            lines.push_back(line);
        }
    }
    // the time the hypervisor took inside the late steps, a reading beside the verdict, never taken off
    const host_acc::Series* taken = host_acc::series_of(trace, "stolen_ms");
    double taken_late_ms = 0.0;
    for (const uint32_t step : late) {
        taken_late_ms += taken != nullptr && step < taken->samples.size() ? static_cast<double>(taken->samples[step]) : 0.0;
    }
    const std::string unread = written ? "" : "; the log of the run holds no line of that frame, " +
                                              std::to_string(lines.size()) + " lines read";
    late_causes(lines, late, trace);
    tick_diag()[run_key] = late_units(lines, late_over) + unread + "; machine: swap free " + std::to_string(swap_free_start) +
                           " kB at the window start, " + std::to_string(faults_window) +
                           " major page faults of the process in the window, " + std::to_string(taken_late_ms) +
                           " ms stolen by the hypervisor inside the " + std::to_string(late.size()) + " late steps" + beside;
    return trace;
}

/** The names host_run_end reads, every one required of the criterion. */
inline const std::vector<std::string>& run_end_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds"};
    return names;
}

/**
 * How each step of the embedded host ends over the boot the window runs, one sample per frame: 0 when it ended OK,
 * 1 otherwise. The frame goes to the host as the criterion names it, so a frame the host refuses is an abort the
 * measure sees; an empty trace when the host does not boot.
 */
inline host_acc::Trace host_run_end(const std::vector<host_acc::Param>& params) {
    host_acc::Trace trace;
    for (const std::string& name : run_end_params()) {
        if (std::isnan(host_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = host_acc::param_of(params, "frame_s");
    const float seconds = host_acc::param_of(params, "seconds");
    if (frame_s == 0.0f || seconds <= 0.0f) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    const float step_s = std::fabs(frame_s);
    trace.dt = step_s;
    const auto frames = static_cast<uint32_t>(seconds / step_s);
    for (uint32_t i = 0u; i < frames; ++i) {
        const bool ended_ok = env.resources.advance(static_cast<double>(frame_s)) == ase::kernel::HostStatusOk;
        host_acc::record(trace, "abort", ended_ok ? 0.0f : 1.0f);
    }
    return trace;
}

/** Per stall_us of a run of main_wait: what its longest call was made of, which the program appends to a red row. */
inline std::map<std::string, std::string>& wait_diag() {
    static std::map<std::string, std::string> diag;
    return diag;
}

/**
 * What the longest frame call was made of: its wall time, the part the main thread ran on its core, the part it did
 * not (another thread, an interrupt or the hypervisor held the core, or the thread slept), its switches and its page
 * faults. The readings lie outside the measured call, so the time on the core reads slightly high and the time off
 * it never too high. The cause is named beside the sample and never taken off it (ARCH_ASE_AUT).
 */
inline std::string wait_cause(uint32_t frame, int64_t wall_ns, const CallReading& call) {
    const int64_t off_ns = wall_ns > call.cpu_ns ? wall_ns - call.cpu_ns : 0;
    return "longest call: frame " + std::to_string(frame) + ", " + std::to_string(wall_ns) + " ns, of it " +
           std::to_string(off_ns) + " ns off the core, " + std::to_string(call.cpu_ns) +
           " ns on it with the readings, " + std::to_string(call.nivcsw) + " time(s) pushed off the core, " +
           std::to_string(call.nvcsw) + " time(s) gone to sleep, " + std::to_string(call.minflt) + " page fault(s)";
}

/** The names main_wait reads, every one required of the criterion. */
inline const std::vector<std::string>& wait_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds", "stall_us"};
    return names;
}

/**
 * AC-AVT-ADP-GODOT-0010 (PLAN_ASE_TICK): the wall time the main thread spends in the frame call
 * of the host manager over the boot the window runs, in microseconds, one sample per frame. The main thread waits
 * for nothing but the swap of the handover (ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing), on the boot with
 * host_thread the window runs (window_boot). stall_us (the counter probe) adds that much wall time inside every
 * measured call. An empty trace when the host does not boot.
 */
inline host_acc::Trace main_wait(const std::vector<host_acc::Param>& params) {
    host_acc::Trace trace;
    for (const std::string& name : wait_params()) {
        if (std::isnan(host_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = host_acc::param_of(params, "frame_s");
    const float seconds = host_acc::param_of(params, "seconds");
    const float stall_us = host_acc::param_of(params, "stall_us");
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    // THE LINE OF THE SAMPLES (register B3587): the budget run of 2026-12-16 16:38 broke at sample 1 with 2 us while
    // the stage lines of the host named calls of 440 to 2534 ns, and no line said which frame of this scenario waited,
    // how long, or after which pause. The run names its first sample, its longest with the frame, and the wall time
    // of the whole scenario; the verdict reads only the trace.
    // THE SOURCE OF A WAIT (register B3587): the budget run of 2026-12-17 00:23 broke at sample 247 with 5019 ns, and
    // its stage line of the frame call had risen during the boot already, so no line named the stage or the cause of
    // that call. The cores of the budget fence are not isolated and tick at 1000 Hz; the faults and switches of the
    // main thread and the interrupts of its core over the scenario name what can land inside one call. Both readings
    // stand outside the measured calls (test_godot_acceptance_core.hpp).
    const CoreReading core_from = core_reading();
    const auto scenario_from = std::chrono::steady_clock::now();
    int64_t first_ns = -1;
    int64_t top_ns = -1;
    uint32_t top_frame = 0u;
    // THE LONGEST CALL NAMES WHAT IT WAS (2026-12-23): the run of 22:03 broke at frame 221 with 5871 ns, no switch and
    // no interrupt on the core, one page fault somewhere in the scenario, and no line tied that fault to the frame.
    CallReading top_call;
    GodotHostCallStages top_stages;  // read after the measured call, only when it is the longest so far (P2137)
    // THE INTERRUPTS OF THE LONGEST CALL ALONE (B4997): the line of the core counts over all calls of the scenario, so
    // its LOC=1 named no call. Two texts around each call, kept for the longest, read after the last one.
    static InterruptText texts[4];
    InterruptText* irq_from = &texts[0];
    InterruptText* irq_to = &texts[1];
    InterruptText* top_irq_from = &texts[2];
    InterruptText* top_irq_to = &texts[3];
    for (uint32_t i = 0u; i < frames; ++i) {
        interrupt_text(*irq_from);
        const CallReading call_from = call_reading();
        const auto begin = std::chrono::steady_clock::now();
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return host_acc::Trace{};
        }
        if (stall_us > 0.0f) {
            std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int64_t>(stall_us)));
        }
        const auto end = std::chrono::steady_clock::now();
        const CallReading call_to = call_reading();
        interrupt_text(*irq_to);
        const auto waited = std::chrono::duration_cast<std::chrono::microseconds>(end - begin);
        const int64_t waited_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count();
        first_ns = first_ns < 0 ? waited_ns : first_ns;
        top_frame = waited_ns > top_ns ? i : top_frame;
        if (waited_ns > top_ns) {
            top_call = CallReading{call_to.cpu_ns - call_from.cpu_ns, call_to.minflt - call_from.minflt,
                                   call_to.nvcsw - call_from.nvcsw, call_to.nivcsw - call_from.nivcsw};
            top_stages = env.resources.last_call_stages();
            std::swap(irq_from, top_irq_from);
            std::swap(irq_to, top_irq_to);
        }
        top_ns =waited_ns > top_ns ? waited_ns : top_ns;
        host_acc::record(trace, "main_wait_usec", static_cast<float>(waited.count()));
    }
    const double scenario_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - scenario_from).count();
    const std::string landed = core_landed_line("main_wait_core", core_from);
    const std::string staged = stage_cause(top_ns, top_stages);
    wait_diag()[std::to_string(stall_us)] = wait_cause(top_frame, top_ns, top_call) + staged +
                                            ", irqs around this call:" + call_landed_line(*top_irq_from, *top_irq_to) +
                                            "; all calls: " + landed;
    // the scenario of back-to-back calls lasts well under a millisecond: microseconds, so its wall time reads above 0
    std::printf("main_wait frames=%u first_ns=%lld top_ns=%lld top_frame=%u top_cpu_ns=%lld top_minflt=%lld top_nvcsw=%lld "
                "top_nivcsw=%lld scenario_s=%.6f%s\n%s\n", frames,
                static_cast<long long>(first_ns), static_cast<long long>(top_ns), top_frame,
                static_cast<long long>(top_call.cpu_ns), static_cast<long long>(top_call.minflt),
                static_cast<long long>(top_call.nvcsw), static_cast<long long>(top_call.nivcsw), scenario_s,
                staged.c_str(), landed.c_str());
    return trace;
}

}  // namespace ase::adp::godot::test
