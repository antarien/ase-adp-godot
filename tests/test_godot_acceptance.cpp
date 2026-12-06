/**
 * ASE ADAPTER ACCEPTANCE TEST - THE START SCREEN OF THE ADAPTER, JUDGED BY ITS CRITERIA AS DATA
 *
 * @file        test_godot_acceptance.cpp
 * @design      DSGN_066
 * @brief       Runs every acceptance criterion of ase-adp-godot over the start screen's step walk, its counter probe and its draws
 * @description The acceptance criteria of the adapter live as data in adapter/ase-adp-godot/acceptance/, one file
 *              each (shared/ase-tests/include/ase/tests/acceptance_criterion.hpp names the form). This program holds
 *              no criterion of its own; it holds the scenarios a criterion can name and runs them through the
 *              acceptance kernel: the criterion as written must hold, its counter probe must break it, and every
 *              parameter set RapidCheck draws from its ranges must hold as well.
 *
 *              THE UNIT UNDER THE WINDOW (operator 2026-12-05 14:21): the window criteria
 *              AC-AVT-CLIENT-ANDROID-0005 (the loading screen lifts) and 0007 (every loading step shows) judge in the
 *              window what the adapter computes: the step that holds the start screen and the step it shows,
 *              start_hold_step and start_hold_shown of godot_start_hold.hpp, called by
 *              VivariumView::follow_initialisation (godot_vivarium_clock.cpp). Their unit criteria stand here, with a
 *              fast test that needs no Godot.
 *
 *              THE SCENARIO boot_steps walks one boot frame by frame: every part of the start configuration stands
 *              from parts_ms on (patches, brooks, ground, scene, sky and clock, figure, physics), a jump holds the
 *              whole run while jump is 1, and each frame of frame_ms asks start_hold_shown for the step the screen
 *              shows, with the milliseconds the previous step stood. It records per frame:
 *
 *                shown    the GODOT_HOLD_* step the screen shows in this frame
 *                render   1 once the screen shows GODOT_HOLD_RENDER, the step whose quiet frames lift it, else 0
 *                short    ms the step left in this frame stood below step_floor_ms; 0 in a frame without a change
 *                         and for a step that stood its floor
 *                order    1 in a frame whose new step is not the next boot step of the bar after the one it left
 *                         (the jump step is passed on a boot), else 0
 *
 *              THE SCENARIO host_tick_budget is the unit under AC-AVT-CLIENT-ANDROID-0002 (60 frames each second): it
 *              boots the embedded host on the vivarium bundle of the build, the boot the window runs
 *              (test_godot_host_support.hpp), advances it once per frame of frame_s for seconds, and records per step
 *
 *                tick_ms  last_tick_usec of the step, in milliseconds
 *                over_ms  tick_ms minus budget_ms, at least 0: a step longer than the whole frame budget leaves no
 *                         frame of its second in time, whatever the GPU and the HUD do
 *
 *              THE STICK IS JUDGED IN A PROGRAM OF ITS OWN: a criterion naming stick_steer, the unit under
 *              AC-AVT-CLIENT-ANDROID-0017, receives player input and is judged by test_godot_acceptance_stick.cpp
 *              under that case into verdict/stick.json (register B2337). This program passes it by, so each verdict
 *              file holds the criteria of one program and neither replaces the rows of the other.
 *
 *              THE SCENARIO host_run_end is the unit under AC-AVT-CLIENT-ANDROID-0006 (the game ends only when its
 *              person, in a test its test, ends it): it boots the embedded host on the vivarium bundle of the build,
 *              the boot the window runs, advances it once per frame of frame_s for seconds, and records per step
 *
 *                abort    0 when the step of the host ended OK, 1 when it ended any other way
 *
 *              A step that kills the process ends this program before its verdict turns green: the verdict stays
 *              red as written before the run, and the crash is red at this unit.
 *
 *              Every number it reads comes from the criterion, never a value of the adapter: a parameter the
 *              criterion does not name stops the scenario with an empty trace, and the measure fails on it instead
 *              of running on a default.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-05
 * @modified    2026-12-05
 * @version     00.00.01.00006 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_acceptance_draw.hpp"
#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_start_hold.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>
#include <ase/tests/acceptance_property.hpp>
#include <ase/tests/acceptance_verdict.hpp>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

using namespace ase::adp::godot;
namespace acc = ase::tests::acceptance;

namespace {

/** This program, the fault place of a criterion it cannot judge because it carries no scenario of that name. */
const char* const PROGRAM_SOURCE = "adapter/ase-adp-godot/tests/test_godot_acceptance.cpp";

/** The names boot_steps reads, every one required of the criterion. */
const std::vector<std::string>& boot_params() {
    static const std::vector<std::string> names = {"frame_ms", "parts_ms", "step_floor_ms", "jump", "seconds"};
    return names;
}

/** The boot step the bar shows after `step` on a boot without a jump: the jump step is passed. */
uint8_t next_boot_step(uint8_t step) {
    const auto next = static_cast<uint8_t>(step + 1u);
    return next == GODOT_HOLD_JUMP ? GODOT_HOLD_RENDER : next;
}

/** One boot of the start screen, frame by frame, over start_hold_shown of the adapter. */
acc::Trace boot_steps(const std::vector<acc::Param>& params) {
    acc::Trace trace;
    for (const std::string& name : boot_params()) {
        if (std::isnan(acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_ms = acc::param_of(params, "frame_ms");
    const float parts_ms = acc::param_of(params, "parts_ms");
    const float floor_ms = acc::param_of(params, "step_floor_ms");
    const bool jump = acc::param_of(params, "jump") >= 0.5f;
    const float seconds = acc::param_of(params, "seconds");
    if (frame_ms <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    trace.dt = frame_ms / 1000.0f;
    const auto frames = static_cast<uint32_t>(seconds * 1000.0f / frame_ms);
    uint8_t shown = GODOT_HOLD_STEPS;
    float since_ms = 0.0f;
    for (uint32_t i = 0u; i < frames; ++i) {
        const float now_ms = static_cast<float>(i) * frame_ms;
        const bool standing = now_ms >= parts_ms;
        StartHoldReading reading;
        reading.patches_announced = standing;
        reading.brooks_carried = standing;
        reading.ground_laid = standing;
        reading.scene_built = standing;
        reading.sky_and_clock = standing;
        reading.figure_loading = !standing;
        reading.figures_standing = standing;
        reading.jumping = jump;
        const auto stood_ms = static_cast<uint64_t>(std::floor(now_ms - since_ms));
        const uint8_t next = start_hold_shown(shown, shown == GODOT_HOLD_STEPS ? 0u : stood_ms, reading);
        float short_ms = 0.0f;
        float order = 0.0f;
        if (next != shown) {
            if (shown != GODOT_HOLD_STEPS) {
                const float stood = now_ms - since_ms;
                short_ms = stood < floor_ms ? floor_ms - stood : 0.0f;
                order = (standing && !jump && next != next_boot_step(shown)) ? 1.0f : 0.0f;
            }
            shown = next;
            since_ms = now_ms;
        }
        acc::record(trace, "shown", static_cast<float>(shown));
        acc::record(trace, "render", shown == GODOT_HOLD_RENDER ? 1.0f : 0.0f);
        acc::record(trace, "short", short_ms);
        acc::record(trace, "order", order);
    }
    return trace;
}

/** The names host_tick_budget reads, every one required of the criterion. */
const std::vector<std::string>& tick_params() {
    static const std::vector<std::string> names = {"frame_s", "budget_ms", "seconds"};
    return names;
}

/** Steps of the embedded host, one per frame, over the boot the window runs; an empty trace when it does not boot. */
acc::Trace host_tick_budget(const std::vector<acc::Param>& params) {
    acc::Trace trace;
    for (const std::string& name : tick_params()) {
        if (std::isnan(acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = acc::param_of(params, "frame_s");
    const float budget_ms = acc::param_of(params, "budget_ms");
    const float seconds = acc::param_of(params, "seconds");
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    test::AdapterEnvironment& env = test::environment();
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    for (uint32_t i = 0u; i < frames; ++i) {
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return acc::Trace{};
        }
        const float tick_ms = static_cast<float>(env.resources.last_tick_usec()) / 1000.0f;
        const float over_ms = tick_ms > budget_ms ? tick_ms - budget_ms : 0.0f;
        acc::record(trace, "tick_ms", tick_ms);
        acc::record(trace, "over_ms", over_ms);
    }
    return trace;
}

/** The names host_run_end reads, every one required of the criterion. */
const std::vector<std::string>& run_end_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds"};
    return names;
}

/**
 * How each step of the embedded host ends over the boot the window runs, one sample per frame: 0 when it ended OK,
 * 1 otherwise. The frame goes to the host as the criterion names it, so a frame the host refuses is an abort the
 * measure sees; an empty trace when the host does not boot.
 */
acc::Trace host_run_end(const std::vector<acc::Param>& params) {
    acc::Trace trace;
    for (const std::string& name : run_end_params()) {
        if (std::isnan(acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = acc::param_of(params, "frame_s");
    const float seconds = acc::param_of(params, "seconds");
    if (frame_s == 0.0f || seconds <= 0.0f) {
        return trace;
    }
    test::AdapterEnvironment& env = test::environment();
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    const float step_s = std::fabs(frame_s);
    trace.dt = step_s;
    const auto frames = static_cast<uint32_t>(seconds / step_s);
    for (uint32_t i = 0u; i < frames; ++i) {
        const bool ended_ok = env.resources.advance(static_cast<double>(frame_s)) == ase::kernel::HostStatusOk;
        acc::record(trace, "abort", ended_ok ? 0.0f : 1.0f);
    }
    return trace;
}

/** The names main_wait reads, every one required of the criterion. */
const std::vector<std::string>& wait_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds", "stall_us"};
    return names;
}

/**
 * AC-AVT-ADP-GODOT-0010 (PLAN_ASE_TICK): the wall time the main thread spends in the frame call
 * of the host manager over the boot the window runs, in microseconds, one sample per frame. The main thread waits
 * for nothing but the swap of the handover in the design (ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing); today
 * advance() runs the pass on the calling thread. stall_us (the counter probe) adds that much wall time inside every
 * measured call. An empty trace when the host does not boot.
 */
acc::Trace main_wait(const std::vector<acc::Param>& params) {
    acc::Trace trace;
    for (const std::string& name : wait_params()) {
        if (std::isnan(acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = acc::param_of(params, "frame_s");
    const float seconds = acc::param_of(params, "seconds");
    const float stall_us = acc::param_of(params, "stall_us");
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    test::AdapterEnvironment& env = test::environment();
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    for (uint32_t i = 0u; i < frames; ++i) {
        const auto begin = std::chrono::steady_clock::now();
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return acc::Trace{};
        }
        if (stall_us > 0.0f) {
            std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int64_t>(stall_us)));
        }
        const auto waited = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin);
        acc::record(trace, "main_wait_usec", static_cast<float>(waited.count()));
    }
    return trace;
}

/** The scenario test_godot_acceptance_stick.cpp judges into verdict/stick.json; this program passes it by. */
const char* const STICK_SCENARIO = "stick_steer";

/** The scenario a criterion names, or an empty one when this adapter has none of that name. */
acc::Scenario scenario_named(const std::string& name) {
    if (name == "boot_steps") {
        return boot_steps;
    }
    if (name == "host_tick_budget") {
        return host_tick_budget;
    }
    if (name == "host_run_end") {
        return host_run_end;
    }
    if (name == "figure_drawn_pace") {
        return test::figure_drawn_pace;
    }
    if (name == "draw_clock") {
        return test::draw_clock;
    }
    if (name == "hud_rebuild") {
        return test::hud_rebuild;
    }
    if (name == "main_wait") {
        return main_wait;
    }
    return acc::Scenario{};
}

}  // namespace

TEST_CASE("usecase:100364: every acceptance criterion of ase-adp-godot holds, breaks under its counter probe and holds for every draw") {
    std::vector<acc::Criterion> criteria;
    for (const acc::Criterion& criterion : acc::load_criteria(ASE_ADP_GODOT_ACCEPTANCE_DIR)) {
        if (criterion.scenario != STICK_SCENARIO) {
            criteria.push_back(criterion);
        }
    }
    REQUIRE(!criteria.empty());
    // Every criterion gets its outcome, a fault included, so the verdict below names every one of them.
    std::vector<acc::Outcome> outcomes(criteria.size());
    // RED UNTIL THE RUN ENDS: the verdict is written red before the first scenario runs, so a run the ctest timeout
    // or a crash ends never leaves the green verdict of an older build standing. The write at the end replaces it.
    std::vector<acc::Outcome> unfinished(criteria.size());
    for (acc::Outcome& outcome : unfinished) {
        outcome.fault = "the run did not finish: ended by the ctest timeout or a crash before its verdict";
    }
    const std::string pending =
        acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD, criteria, unfinished);
    CHECK_MESSAGE(pending.empty(), "the red verdict before the run did not land: " << pending);
    for (uint32_t i = 0u; i < criteria.size(); ++i) {
        const acc::Criterion& criterion = criteria[i];
        CAPTURE(criterion.file);
        CAPTURE(criterion.statement);
        CHECK_MESSAGE(criterion.fault.empty(), criterion.fault);
        if (!criterion.fault.empty()) {
            continue;
        }
        const acc::Scenario scenario = scenario_named(criterion.scenario);
        CHECK_MESSAGE(static_cast<bool>(scenario), "no scenario " << criterion.scenario << " in ase-adp-godot");
        if (!scenario) {
            outcomes[i].fault = "no scenario " + criterion.scenario + " in ase-adp-godot";
            outcomes[i].fault_source = PROGRAM_SOURCE;
            continue;
        }
        outcomes[i] = acc::assess(criterion, scenario);
        const acc::Outcome& outcome = outcomes[i];
        MESSAGE(criterion.id << " [" << criterion.state << "] " << criterion.statement << " · nominal: "
                             << outcome.nominal.detail << " · counter: " << outcome.counter.detail << " · draws over "
                             << outcome.drawn_ranges << " ranges " << (outcome.property_held ? "held" : "FAILED"));
        // A fault is red in every state: a draft with missing data fails the run like an active criterion.
        CHECK_MESSAGE(outcome.fault.empty(), criterion.id << " cannot be judged: " << outcome.fault);
        // A DRAFT IS JUDGED, NEVER ENFORCED (skill ase-aut): it turns active only after a test build judged its
        // nominal run and its counter probe; until then its outcome stands in the verdict alone.
        if (criterion.state != "active") {
            continue;
        }
        CHECK_MESSAGE(outcome.nominal.passed, criterion.id << " does not hold: " << outcome.nominal.detail);
        CHECK_MESSAGE(outcome.counter_broke,
                      criterion.id << " cannot see its fault: the counter probe passed, " << outcome.counter.detail);
        CHECK_MESSAGE(outcome.property_held, criterion.id << " fails for a drawn parameter set, see RapidCheck above");
    }
    // The verdict for every session after this one: adapter/ase-adp-godot/acceptance/verdict/verdict.json.
    const std::string written =
        acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD, criteria, outcomes);
    CHECK_MESSAGE(written.empty(), "the verdict did not land: " << written);
}
