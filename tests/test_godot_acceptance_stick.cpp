/**
 * ASE ADAPTER ACCEPTANCE TEST - THE TOUCH STICK OF THE ADAPTER, JUDGED BY ITS CRITERIA AS DATA
 *
 * @file        test_godot_acceptance_stick.cpp
 * @design      DSGN_021
 * @brief       Runs every acceptance criterion of ase-adp-godot that names stick_steer, its counter probe and its draws
 * @description The acceptance criteria of the adapter live as data in adapter/ase-adp-godot/acceptance/, one file
 *              each (shared/ase-tests/include/ase/tests/acceptance_criterion.hpp names the form). This program judges
 *              the criteria that name the scenario of the touch stick, the input the player gives on the device; the
 *              criteria of the embedded host (boot_steps, host_tick_budget, host_run_end) stand in
 *              test_godot_acceptance.cpp under the case of the host. The two programs hold different cases: the stick
 *              receives player input, the host hosts the engine, and a head names one case (register B2337).
 *
 *              THE SCENARIO stick_steer is the unit under AC-AVT-CLIENT-ANDROID-0017 (the stick leads the figure like
 *              W and Shift): it holds the thumb straight up on a stick of one unit radius at six shares, one per
 *              sixth of seconds - at the origin, at half of dead_zone of the full walk, at walk_share, at run_share,
 *              at the whole stick and back at the origin once lifted - and asks stick_wish of godot_stick_wish.hpp, the rule
 *              VivariumView::steer_figure_input runs, for the wish. It records per held share
 *
 *                wish_off the largest distance of forward, strafe, sprint and rush from the wish of that share: 0 at
 *                         the origin and under the dead zone, forward 1 and sprint 0 at walk_share, forward 1,
 *                         sprint 1 and rush 0 at run_share, forward 1, sprint 1 and rush 1 at the whole stick (the
 *                         rush, PLAN_ASE_VIVARIUM_LANDSCAPE step 3, AC-AVT-PLAYER-0004)
 *
 *              ITS VERDICT IS A FILE OF ITS OWN, verdict/stick.json beside verdict.json of the host program, written
 *              through the file name of write_verdict() as the standard test writes standard.json: two programs
 *              writing one file would each replace the rows of the other. It is written red before the first
 *              scenario runs, so a run the ctest timeout or a crash ends never leaves an older green list.
 *
 *              Every number it reads comes from the criterion, never a value of the adapter: a parameter the
 *              criterion does not name stops the scenario with an empty trace, and the measure fails on it instead
 *              of running on a default.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-12-05
 * @modified    2026-12-10
 * @version     00.00.01.00002 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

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

/** The scenario this program holds; a criterion naming it is judged here and nowhere else. */
const char* const STICK_SCENARIO = "stick_steer";

/** The verdict file of this program beside verdict.json of the host program. */
const char* const STICK_VERDICT_FILE = "stick.json";

/** The names stick_steer reads, every one required of the criterion. */
const std::vector<std::string>& stick_params() {
    static const std::vector<std::string> names = {"walk_share", "run_share", "dead_zone", "seconds"};
    return names;
}

/** One held share of the thumb and the wish it asks: forward, sprint and rush, strafe always 0 straight up. */
struct HeldShare {
    double share = 0.0;    // deflection of the thumb, share of the stick radius
    double forward = 0.0;  // the forward wish of that share
    double sprint = 0.0;   // the sprint of that share
    double rush = 0.0;     // the rush of that share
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
        {0.0, 0.0, 0.0, 0.0},                                                  // the thumb rests on the origin
        {0.5 * dead_zone * walk_share, 0.0, 0.0, 0.0},                         // half of the dead zone: no walk
        {walk_share, GODOT_STICK_FULL, 0.0, 0.0},                              // the full walk, no run
        {run_share, GODOT_STICK_FULL, GODOT_STICK_FULL, 0.0},                  // the full run, no rush
        {GODOT_STICK_FULL, GODOT_STICK_FULL, GODOT_STICK_FULL, GODOT_STICK_FULL},  // the whole stick: the full rush
        {0.0, 0.0, 0.0, 0.0},                                                  // lifted: the stick back on its origin
    };
    trace.dt = seconds / static_cast<float>(held.size());
    for (const HeldShare& step : held) {
        const StickWish wish = stick_wish(0.0, -step.share * radius, radius, walk_share, run_share);
        const double off = std::fmax(std::fabs(wish.forward - step.forward),
                                     std::fmax(std::fabs(wish.strafe), std::fmax(std::fabs(wish.sprint - step.sprint),
                                                                                 std::fabs(wish.rush - step.rush))));
        acc::record(trace, "wish_off", static_cast<float>(off));
    }
    return trace;
}

}  // namespace

TEST_CASE("usecase:101554: every stick criterion of ase-adp-godot holds, breaks under its counter probe and holds for every draw") {
    std::vector<acc::Criterion> criteria;
    for (const acc::Criterion& criterion : acc::load_criteria(ASE_ADP_GODOT_ACCEPTANCE_DIR)) {
        if (criterion.scenario == STICK_SCENARIO) {
            criteria.push_back(criterion);
        }
    }
    REQUIRE(!criteria.empty());
    std::vector<acc::Outcome> outcomes(criteria.size());
    // RED UNTIL THE RUN ENDS: the verdict is written red before the first scenario runs; the write at the end replaces it.
    std::vector<acc::Outcome> unfinished(criteria.size());
    for (acc::Outcome& outcome : unfinished) {
        outcome.fault = "the run did not finish: ended by the ctest timeout or a crash before its verdict";
    }
    const std::string pending = acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD,
                                                   criteria, unfinished, STICK_VERDICT_FILE);
    CHECK_MESSAGE(pending.empty(), "the red verdict before the run did not land: " << pending);
    for (uint32_t i = 0u; i < criteria.size(); ++i) {
        const acc::Criterion& criterion = criteria[i];
        CAPTURE(criterion.file);
        CAPTURE(criterion.statement);
        CHECK_MESSAGE(criterion.fault.empty(), criterion.fault);
        if (!criterion.fault.empty()) {
            continue;
        }
        outcomes[i] = acc::assess(criterion, stick_steer);
        const acc::Outcome& outcome = outcomes[i];
        MESSAGE(criterion.id << " [" << criterion.state << "] " << criterion.statement << " · nominal: "
                             << outcome.nominal.detail << " · counter: " << outcome.counter.detail << " · draws over "
                             << outcome.drawn_ranges << " ranges " << (outcome.property_held ? "held" : "FAILED"));
        CHECK_MESSAGE(outcome.fault.empty(), criterion.id << " cannot be judged: " << outcome.fault);
        // A DRAFT IS JUDGED, NEVER ENFORCED (skill ase-aut): its outcome stands in the verdict alone.
        if (criterion.state != "active") {
            continue;
        }
        CHECK_MESSAGE(outcome.nominal.passed, criterion.id << " does not hold: " << outcome.nominal.detail);
        CHECK_MESSAGE(outcome.counter_broke,
                      criterion.id << " cannot see its fault: the counter probe passed, " << outcome.counter.detail);
        CHECK_MESSAGE(outcome.property_held, criterion.id << " fails for a drawn parameter set, see RapidCheck above");
    }
    // The verdict for every session after this one: adapter/ase-adp-godot/acceptance/verdict/stick.json.
    const std::string written = acc::write_verdict(ASE_ADP_GODOT_ACCEPTANCE_DIR, "ase-adp-godot", ASE_ACCEPTANCE_BUILD,
                                                   criteria, outcomes, STICK_VERDICT_FILE);
    CHECK_MESSAGE(written.empty(), "the verdict did not land: " << written);
}
