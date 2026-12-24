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
 *              from parts_ms on (patches, brooks, ground, scene, sky and clock, figure, physics, units), a jump holds the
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
 *              THE STEP OF THE EMBEDDED HOST (AC-AVT-ADP-GODOT-0004, 0010 and the units under AC-AVT-CLIENT-ANDROID-0002
 *              and 0006): the scenarios host_tick_budget (tick_ms and over_ms of each step against budget_ms),
 *              host_run_end (abort of each step) and main_wait (the main thread's wall time in the frame call) stand in
 *              test_godot_acceptance_host.hpp. host_tick_budget leaves in tick_diag the measure lines of the units
 *              around its last step beyond the budget; a red nominal run of it carries them in its detail
 *              (register T0715), so the red names the unit whose systems carried the step.
 *
 *              THE STICK IS JUDGED IN A PROGRAM OF ITS OWN: a criterion naming stick_steer, the unit under
 *              AC-AVT-CLIENT-ANDROID-0017, receives player input and is judged by test_godot_acceptance_stick.cpp
 *              under that case into verdict/stick.json (register B2337). This program passes it by, so each verdict
 *              file holds the criteria of one program and neither replaces the rows of the other.
 *
 *              A step that kills the process ends this program before its verdict turns green: the verdict stays
 *              red as written before the run, and the crash is red at this unit.
 *
 *              THE START WORLD RUN (AC-AVT-ADP-GODOT-0013, 0014 and 0015): the scenarios start_world_hold (the start
 *              screen lifts in the start world once the focus figure stands), host_lapse_end (the start world jumps
 *              to the place T.3 aborted and runs past it without an abort) and birch_stage_windows (the birch stands
 *              in each of its five picture windows) stand in test_godot_acceptance_world.hpp beside window_boot, the
 *              boot they share with this program.
 *
 *              THE BOOT THE WINDOW RUNS (register T0688): the window boots its host with host_thread true
 *              (godot_vivarium_node.cpp, sown.host_thread), so the passes run on a thread of their own and advance()
 *              only swaps the handover. That thread wakes itself at the frame the last filed one predicts and is never
 *              signalled (GodotHostResourceManager::serve_hand, host_wake_due): a paced scenario that leaves it waiting
 *              between its ticks judges the frame call as the window makes it (register B2456). Every scenario of this program that boots the host passes window_boot to
 *              environment(), so the one boot of the run carries host_thread as the window's does; a boot without it
 *              would run the whole pass on the calling thread and judge a host the window never runs.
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
 * @modified    2026-12-24
 * @version     00.00.01.00017 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_acceptance_amas.hpp"
#include "test_godot_acceptance_birch.hpp"
#include "test_godot_acceptance_chain.hpp"
#include "test_godot_acceptance_draw.hpp"
#include "test_godot_acceptance_entry.hpp"
#include "test_godot_acceptance_figure.hpp"
#include "test_godot_acceptance_ground.hpp"
#include "test_godot_acceptance_host.hpp"
#include "test_godot_acceptance_place.hpp"
#include "test_godot_acceptance_start_look.hpp"
#include "test_godot_acceptance_tiles.hpp"
#include "test_godot_acceptance_ui.hpp"
#include "test_godot_acceptance_units.hpp"
#include "test_godot_acceptance_world.hpp"
#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_start_hold.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>
#include <ase/tests/acceptance_property.hpp>
#include <ase/tests/acceptance_verdict.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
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
        reading.units_ready = standing;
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

/** The scenario test_godot_acceptance_stick.cpp judges into verdict/stick.json; this program passes it by. */
const char* const STICK_SCENARIO = "stick_steer";

/** The scenario a criterion names, or an empty one when this adapter has none of that name. */
acc::Scenario scenario_named(const std::string& name) {
    if (name == "boot_steps") {
        return boot_steps;
    }
    if (name == "host_tick_budget") {
        return test::host_tick_budget;
    }
    if (name == "host_run_end") {
        return test::host_run_end;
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
        return test::main_wait;
    }
    if (name == "start_world_hold") {
        return test::start_world_hold;
    }
    if (name == "unit_load_ready") {
        return test::unit_load_ready;
    }
    if (name == "start_unit_overdue") {
        return test::tile_overdue;
    }
    if (name == "start_tiles_staggered") {
        return test::tile_staggered;
    }
    if (name == "start_tiles_loaded") {
        return test::start_tiles_loaded;
    }
    if (name == "ground_laid_whole") {
        return test::ground_laid_whole;
    }
    if (name == "start_unit_floor") {
        return test::tile_floor;
    }
    if (name == "start_tiles_whole_pixels") {
        return test::tile_whole_pixels;
    }
    if (name == "start_tiles_reflow") {
        return test::tile_grid;
    }
    if (name == "start_tiles_identity") {
        return test::tile_colours;
    }
    if (name == "start_grey_open") {
        return test::tile_grey_open;
    }
    if (name == "start_backdrop") {
        return test::tile_backdrop;
    }
    if (name == "start_bar_monotone") {
        return test::tile_bar;
    }
    if (name == "host_lapse_end") {
        return test::host_lapse_end;
    }
    if (name == "birch_stage_windows") {
        return test::birch_stage_windows;
    }
    if (name == "hud_landscape_place") {
        return test::hud_landscape_place;
    }
    if (name == "ui_badge") {
        return test::ui_badge;
    }
    if (name == "ui_version_lines") {
        return test::ui_version_lines;
    }
    if (name == "ui_hex_button") {
        return test::ui_hex_button;
    }
    if (name == "ui_link") {
        return test::ui_link;
    }
    if (name == "entry_layout_table") {
        return test::entry_layout_table;
    }
    if (name == "entry_pick_series") {
        return test::entry_pick_series;
    }
    if (name == "entry_surface_files") {
        return test::entry_surface_files;
    }
    if (name == "entry_chain") {
        return test::entry_chain;
    }
    if (name == "entry_reuse") {
        return test::entry_reuse;
    }
    if (name == "start_effects") {
        return test::start_effects;
    }
    if (name == "start_shader_tokens") {
        return test::start_shader_tokens;
    }
    if (name == "route_tokens") {
        return test::route_tokens;
    }
    if (name == "figure_stature") {
        return test::figure_stature;
    }
    if (name == "entry_switches") {
        return test::entry_switches;
    }
    if (name == "entry_inside") {
        return test::entry_inside;
    }
    if (name == "material_params_passed") {
        return test::material_params_passed;
    }
    return acc::Scenario{};
}

/**
 * THE SCOPE OF A HOOK RUN (ARCH_ASE_AUT, section Der Hook-Lauf): the unit hook (tools/ase-forge/ase-harness/lib/
 * unit_acceptance.py, scope_env) names in ASE_ACCEPTANCE_ONLY what a run judges, in ASE_ACCEPTANCE_SKIP what it leaves
 * to the other scope and in ASE_ACCEPTANCE_VERDICT_FILE the verdict file of the scope, the form test_physics_acceptance.cpp
 * reads (RunScope). The drafts of ase-adp-godot run in a scope of their own (state draft, drafts.json), the active
 * criteria in the fast run (verdict.json): a draft is judged by a test build before it turns active (skill ase-aut)
 * and never leaves the fast verdict not green. Without the environment a run holds every criterion and writes verdict.json.
 */
struct RunScope {
    std::vector<std::string> only;
    std::vector<std::string> skip;
    std::string file = acc::VERDICT_FILE;
};

/** The comma separated names of `text`; empty for a null or empty text. */
std::vector<std::string> scope_names(const char* text) {
    std::vector<std::string> names;
    std::string name;
    for (const char* at = text; at != nullptr && *at != '\0'; ++at) {
        if (*at == ',') {
            if (!name.empty()) {
                names.push_back(name);
            }
            name.clear();
        } else {
            name.push_back(*at);
        }
    }
    if (!name.empty()) {
        names.push_back(name);
    }
    return names;
}

/** Whether `file` is a plain verdict file name: lower case letters, digits and underscores, ending in .json. */
bool plain_verdict_name(const std::string& file) {
    const std::string suffix = ".json";
    if (file.size() <= suffix.size() || file.compare(file.size() - suffix.size(), suffix.size(), suffix) != 0) {
        return false;
    }
    for (size_t i = 0u; i + suffix.size() < file.size(); ++i) {
        const char c = file[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return true;
}

/** The scope the environment of this run names; a file name that is no plain verdict name falls back to verdict.json. */
RunScope run_scope() {
    RunScope scope;
    scope.only = scope_names(std::getenv("ASE_ACCEPTANCE_ONLY"));
    scope.skip = scope_names(std::getenv("ASE_ACCEPTANCE_SKIP"));
    const char* file = std::getenv("ASE_ACCEPTANCE_VERDICT_FILE");
    if (file != nullptr && plain_verdict_name(file)) {
        scope.file = file;
    }
    return scope;
}

/** Whether `scope` is the draft run of the hook: it names states, and every name it names is the state draft. */
bool draft_scope(const RunScope& scope) {
    if (scope.only.empty()) {
        return false;
    }
    for (const std::string& name : scope.only) {
        if (name != "draft") {
            return false;
        }
    }
    return true;
}

/** Whether `criterion` belongs to `scope`: its state or its scenario named, never skipped. */
bool in_scope(const RunScope& scope, const acc::Criterion& criterion) {
    for (const std::string& name : scope.skip) {
        if (name == criterion.state || name == criterion.scenario) {
            return false;
        }
    }
    if (scope.only.empty()) {
        return true;
    }
    for (const std::string& name : scope.only) {
        if (name == criterion.state || name == criterion.scenario) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST_CASE("usecase:100364: every acceptance criterion of ase-adp-godot holds, breaks under its counter probe and holds for every draw") {
    const RunScope scope = run_scope();
    std::vector<acc::Criterion> criteria;
    for (const acc::Criterion& criterion : acc::load_criteria(ASE_ADP_GODOT_ACCEPTANCE_DIR)) {
        if (criterion.scenario != STICK_SCENARIO && in_scope(scope, criterion)) {
            criteria.push_back(criterion);
        }
    }
    // A DRAFT RUN OF A UNIT WITHOUT A DRAFT (B3436, Vigilus 2026-12-11 23:12): the hook chose the draft scope, and no
    // criterion of the unit is a draft when this program loads them. The run judges nothing: it writes the whole draft
    // verdict with its build and no criterion, and ends green. An active scope without a criterion stays red at the
    // REQUIRE below.
    if (criteria.empty() && draft_scope(scope)) {
        const std::string none = acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD,
                                                    criteria, {}, scope.file);
        REQUIRE_MESSAGE(none.empty(), "the draft verdict without a criterion did not land: " << none);
        return;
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
    const std::string pending = acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD,
                                                   criteria, unfinished, scope.file);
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
        // THE UNITS OF A LATE STEP (T0715): a red nominal run of host_tick_budget carries the measure lines of the
        // units around its last step beyond the budget, keyed by the budget_ms of that run.
        if (criterion.scenario == "host_tick_budget" && !outcomes[i].nominal.passed) {
            const auto diag = test::tick_diag().find(std::to_string(acc::param_of(criterion.params, "budget_ms")));
            if (diag != test::tick_diag().end()) {
                outcomes[i].nominal.detail += " · " + diag->second;
            }
        }
        // THE CAUSE OF A LONG FRAME CALL (B4830): a red main_wait names what its longest call was made of.
        if (criterion.scenario == "main_wait" && !outcomes[i].nominal.passed) {
            const auto diag = test::wait_diag().find(std::to_string(acc::param_of(criterion.params, "stall_us")));
            if (diag != test::wait_diag().end()) {
                outcomes[i].nominal.detail += " · " + diag->second;
            }
        }
        // THE STEP A RED START ENDED ON (register B4804): "the signal never reached its threshold" named neither the
        // part the screen waited for nor whether the machine gave the threads their cores.
        const char* start_param = criterion.scenario == "start_world_hold"     ? "figure_hidden"
                                  : criterion.scenario == "start_tiles_loaded" ? "withheld"
                                                                               : nullptr;
        if (start_param != nullptr && !outcomes[i].nominal.passed) {
            const auto diag = test::start_diag().find(
                criterion.scenario + std::to_string(acc::param_of(criterion.params, start_param)));
            if (diag != test::start_diag().end()) {
                outcomes[i].nominal.detail += " · " + diag->second;
            }
        }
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
    // The verdict for every session after this one: adapter/ase-adp-godot/acceptance/verdict/<scope file>.
    const std::string written = acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD,
                                                   criteria, outcomes, scope.file);
    CHECK_MESSAGE(written.empty(), "the verdict did not land: " << written);
}
