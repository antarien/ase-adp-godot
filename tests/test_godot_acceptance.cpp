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
 *              THE SCENARIO stick_steer is the unit under AC-AVT-CLIENT-ANDROID-0017 (the stick leads the figure like
 *              W and Shift): it holds the thumb straight up on a stick of one unit radius at five shares, one per
 *              fifth of seconds - at the origin, at half of dead_zone of the full walk, at walk_share, at run_share
 *              and back at the origin once lifted - and asks stick_wish of godot_stick_wish.hpp, the rule
 *              VivariumView::steer_figure_input runs, for the wish. It records per held share
 *
 *                wish_off the largest distance of forward, strafe and sprint from the wish of that share: 0 at the
 *                         origin and under the dead zone, forward 1 and sprint 0 at walk_share, forward 1 and
 *                         sprint 1 at run_share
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
 * @version     00.00.01.00005 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_start_hold.hpp>
#include <ase/adp/godot/godot_stick_wish.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>
#include <ase/tests/acceptance_property.hpp>
#include <ase/tests/acceptance_verdict.hpp>

#include <cmath>
#include <cstdint>
#include <string>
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

/** The names stick_steer reads, every one required of the criterion. */
const std::vector<std::string>& stick_params() {
    static const std::vector<std::string> names = {"walk_share", "run_share", "dead_zone", "seconds"};
    return names;
}

/** One held share of the thumb and the wish it asks: forward and sprint, strafe always 0 straight up. */
struct HeldShare {
    double share = 0.0;    // deflection of the thumb, share of the stick radius
    double forward = 0.0;  // the forward wish of that share
    double sprint = 0.0;   // the sprint of that share
};

/** The thumb held straight up at the shares of the stick run, the wish of each read from stick_wish of the adapter. */
acc::Trace stick_steer(const std::vector<acc::Param>& params) {
    acc::Trace trace;
    for (const std::string& name : stick_params()) {
        if (std::isnan(acc::param_of(params, name))) {
            return trace;
        }
    }
    const double walk_share = static_cast<double>(acc::param_of(params, "walk_share"));
    const double run_share = static_cast<double>(acc::param_of(params, "run_share"));
    const double dead_zone = static_cast<double>(acc::param_of(params, "dead_zone"));
    const float seconds = acc::param_of(params, "seconds");
    if (walk_share <= 0.0 || run_share <= walk_share || seconds <= 0.0f) {
        return trace;
    }
    // one unit of radius: a share of the radius is the offset of the thumb itself, up on the screen negative
    const double radius = GODOT_STICK_FULL;
    const std::vector<HeldShare> held = {
        {0.0, 0.0, 0.0},                                         // the thumb rests on the origin
        {0.5 * dead_zone * walk_share, 0.0, 0.0},                // half of the dead zone: no walk
        {walk_share, GODOT_STICK_FULL, 0.0},                     // the full walk, no run
        {run_share, GODOT_STICK_FULL, GODOT_STICK_FULL},         // the full run
        {0.0, 0.0, 0.0},                                         // lifted: the stick back on its origin
    };
    trace.dt = seconds / static_cast<float>(held.size());
    for (const HeldShare& step : held) {
        const StickWish wish = stick_wish(0.0, -step.share * radius, radius, walk_share, run_share);
        const double off = std::fmax(std::fabs(wish.forward - step.forward),
                                     std::fmax(std::fabs(wish.strafe), std::fabs(wish.sprint - step.sprint)));
        acc::record(trace, "wish_off", static_cast<float>(off));
    }
    return trace;
}

/** The scenario a criterion names, or an empty one when this adapter has none of that name. */
acc::Scenario scenario_named(const std::string& name) {
    if (name == "boot_steps") {
        return boot_steps;
    }
    if (name == "host_tick_budget") {
        return host_tick_budget;
    }
    if (name == "stick_steer") {
        return stick_steer;
    }
    if (name == "host_run_end") {
        return host_run_end;
    }
    return acc::Scenario{};
}

}  // namespace

TEST_CASE("usecase:100364: every acceptance criterion of ase-adp-godot holds, breaks under its counter probe and holds for every draw") {
    const std::vector<acc::Criterion> criteria = acc::load_criteria(ASE_ADP_GODOT_ACCEPTANCE_DIR);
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
