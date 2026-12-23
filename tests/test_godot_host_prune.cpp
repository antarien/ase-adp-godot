/**
 * ASE ADAPTER TESTS - GODOT HOST CUT OF THE FIGURE
 *
 * @file        test_godot_host_prune.cpp
 * @design      DSGN_066
 * @brief       Pins what the prune port of one game host does with the tap of the led figure: a branch falls, the stem stands
 * @description usecase:100365 prune a branch, against the real bundle with
 *              the configuration of test_godot_host_support.hpp and the figure ports of the client's start
 *              configuration (test_godot_host_figure_support.hpp). The prune port takes the organ and the figure of
 *              the seat; ase-phytomer fells the branch and books the cut on the count of work of that figure (the
 *              booking itself is pinned in modules/ase-phytomer/tests/test_phytomer_bok.cpp, the port that carries
 *              the count to the client is B3). Here: a tap of the led figure on a branch internode fells it, a tap on
 *              the stem leaves it standing.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside test_godot_host_figure.cpp (the body, the gear
 *              and the motion of the figure, the dig and the heap) and test_godot_host_vessel.cpp (the vessel of the
 *              figure): the shoot has to grow, jump to MADURA and pass its days before a branch stands, and ctest
 *              bounds each executable at TEST_TIMEOUT_S of clients/avt-client-android/build.sh (register B1074).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100365 - prune a branch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-29
 * @modified    2026-12-09
 * @version     00.00.04.00011 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"

#include <ase/adp/godot/godot_cycle_measure.hpp>
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::figure_environment;
using test::the_figure;

TEST_CASE("usecase:100365 prune a branch: the led figure cuts a branch through the prune port, a tap on the stem fells nothing") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t figure = first->object_id;

    // THE CASE NEEDS A FOUNDER THAT BEARS LATERAL BUDS (register B1012). The founder operator of ase-genetics shifts
    // every gene by its mutation strength (GeneticsIniPlntIndvSystem, PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.2); on
    // PLT_SPEC_LAT_BUT_COUNT (0..100, betula_pendula 3) that is up to 10 buds either way, and the founders of places
    // 1 and 2 (seeds 2 and 3) land on 0: their shoots never branch. Measured 2026-12-02 for the species the bundle
    // patches lay (data/probes/runs/founder_lat_buds_b1511_1202.txt, the formula held against the founder line of
    // the figure log): place 0 (seed 1) bears 5.96 buds per node of its stem, the nearest to the catalog value of the
    // four places (place 3, seed 4: 6.66).
    constexpr uint32_t kBranchingPlace = 0u;
    // Its seed grows before the camera, as the tree case lets it (test_godot_host_tree.cpp, B0295 point 4)
    advance_frames(resources, 8u);
    // THE CAMERA WAITS FOR THE PLACE OF THE PATCH, as the tree case does (test_godot_host_tree.cpp). The patch record
    // carries y only once ase-terrain levelled its disc; a value not measured yet reads NaN (read_snapshot), and the
    // port registry refuses a request with a value that is no finite number (KernelHostPortRegistry::submit,
    // values_fit): the build of 2026-12-04 13:47 asked the view with that NaN and got HostStatusInvalidArgument (2).
    // Frames advance until the place stands whole, bounded as the tree case bounds it.
    constexpr uint32_t kLevelBoundFrames = 32u;
    for (uint32_t frame = 0u;
         frame < kLevelBoundFrames && !std::isfinite(test::patch_at(resources, kBranchingPlace).y); ++frame) {
        advance_frames(resources, 1u);
    }
    const VivariumPatchView& seen = test::patch_at(resources, kBranchingPlace);
    REQUIRE(std::isfinite(seen.x));
    REQUIRE(std::isfinite(seen.y));
    REQUIRE(std::isfinite(seen.z));
    const uint32_t cared = seen.object_id;
    REQUIRE(resources.view(seen.x, seen.y + 3.0, seen.z + 6.0, seen.x, seen.y, seen.z) == ase::kernel::HostStatusOk);
    constexpr uint32_t kSoilBoundFrames = 32u;
    REQUIRE(test::await_soil_class(resources, kSoilBoundFrames));
    const double amount_mm = test::vivarium_config(env.bundle).irrigate_amount_mm;
    const double capacity_mm = test::patch_at(resources, kBranchingPlace).capacity_mm;
    constexpr uint32_t kBoundFrames = 256u;
    // A POUR IS WAITED FOR UNTIL THE SOIL ROSE, NEVER FOR THE SHOOT (T0587). The seed sprouts on a share of the
    // capacity; one pour of 25 mm held 0.48 of 52 mm and the seed lay still (run of 2026-12-06 14:51,
    // data/probes/runs/t0587_prune_timeout_1209.txt and t0587_tree_timeout_1209.txt). Waiting the whole bound for a
    // shoot after a pour that cannot sprout it spent 18 s of the 30 s TEST_TIMEOUT_S. So each pour waits for the rise
    // of the soil it caused, the next pour follows, and the bound for the shoot runs once, after the last pour.
    for (double poured_mm = amount_mm;
         poured_mm < capacity_mm + amount_mm && resources.get_organs(GODOT_ORGAN_SEGMENT).empty();
         poured_mm += amount_mm) {
        const double before_mm = test::patch_at(resources, kBranchingPlace).soil_mm;
        REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
        for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty() &&
                                  !(test::patch_at(resources, kBranchingPlace).soil_mm > before_mm);
             ++frame) {
            advance_frames(resources, 1u);
        }
    }
    for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty(); ++frame) {
        advance_frames(resources, 1u);
    }
    REQUIRE(!resources.get_organs(GODOT_ORGAN_SEGMENT).empty());

    // The jump to the hour of MADURA: a grown shoot carries branches (order 1 and above) beside its stem (order 0)
    for (uint32_t frame = 0u; frame < kBoundFrames && !(test::patch_at(resources, kBranchingPlace).mtur_at_h > 0.0);
         ++frame) {
        advance_frames(resources, 1u);
    }
    const double mature_h = test::patch_at(resources, kBranchingPlace).mtur_at_h;
    REQUIRE(mature_h > 0.0);
    // THE CENSUS OF THE JUMP (register B1326, B1076): the jump to MADURA filled the entity index space of the registry
    // up to its mask, and EnTT aborted in a registry.create() of a module (cores of 2026-12-02 16:25 to 17:49, frame 7
    // libase_render_data.so; the operator's core frame 7 libase_recognition.so). That abort names no unit; the census
    // does: every component storage that grew since the begin, the largest first, written to the host's log every
    // kCensusFrames frames of the wait, so the last line before an abort names the storages that filled the space.
    const VivariumStartConfig config = test::vivarium_config(env.bundle);
    CycleMeasure census;
    for (const VivariumBundleUnit& unit : resources.get_bundle().units) {
        census.units.push_back(unit.unit);
    }
    for (uint32_t i = 0u; i < ase::kernel::KernelEmbeddedHost::schedule_count(); ++i) {
        census.schedules.emplace_back(ase::kernel::KernelEmbeddedHost::schedule_name(i));
    }
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        census.organ_words.emplace_back(GodotHostResourceManager::organ_word(c));
        census.organ_ports.push_back(config.organ_ports[c]);
    }
    REQUIRE(cycle_measure_valid(census));
    REQUIRE(resources.measure_begin(census));
    REQUIRE(census.pools_read);
    REQUIRE(resources.seek(1.0, mature_h, GODOT_SEEK_FORM_NONE, GODOT_SEEK_FORM_NONE) == ase::kernel::HostStatusOk);
    // The clock reaches the hour of the jump first, as in the tree case (test_godot_host_tree.cpp, B0295 point 4),
    // then the organ port pages the grown shoot: it stands when its size held over a whole run and more
    constexpr uint32_t kCensusFrames = 16u;
    uint32_t frames = 0u;
    std::string census_line;
    for (; frames < test::kShootBoundFrames; ++frames) {
        if (frames % kCensusFrames == 0u) {
            REQUIRE(resources.measure_pools_note(census, "prune census frame=" + std::to_string(frames) + " ",
                                                 census_line));
        }
        advance_frames(resources, 1u);
        const VivariumClockView& clock = resources.get_clock();
        if (clock.seconds_per_hour > 0.0 && clock.elapsed_s / clock.seconds_per_hour >= mature_h) {
            break;
        }
    }
    REQUIRE(resources.measure_pools_note(census, "prune census frame=" + std::to_string(frames) + " ", census_line));
    // THE TAPS NEED A STEM AND A BRANCH, NOT A CROWN AT REST (register T0499). The stem ends its growth in the jump
    // cycle; the crown then grows bud generation by bud generation, one per Dissemination pass, each pass bounded by the
    // entity supply of the shoot (PhytomerApexCntSystem, the scarcity rule of ARCH_ASE_HUB 2a). Measured in build
    // 4171100 (ctest #320): 29 internodes in the jump cycle, the first branches one pass after it, 838 internodes at
    // 04:18:15, still growing when the wait for a shoot at rest ran into the timeout. The wait ends at the first branch.
    std::string growth_steps;
    uint32_t still = 0u;
    for (uint32_t frame = 0u; frame < test::kShootBoundFrames && !test::shoot_branched(resources, cared); ++frame) {
        advance_frames(resources, 1u);
    }
    REQUIRE(!resources.get_organs(GODOT_ORGAN_SEGMENT).empty());  // the stem of the jump stands on the organ port
    // The days after the jump (B0988): measured 2026-11-25, the shoot stood still right after the jump with 57
    // internodes all of order 0 (data/probes/runs/figure_prune_1125.txt). Its buds burst in the cycles of the days
    // after the jump, as the birch of test_phytomer.cpp bears 10 main internodes two days past its jump (B0299,
    // data/probes/runs/phytomer_jump_branches_1125.txt); each day is a seek of one game day ahead.
    // Those days lie in summer, as the days of B0299 do: the hour of MADURA measured 2026-11-27 (3.2485e6 h) lands on
    // year day 3737, HALITRIX, where the leaves fall (growth_steps 1 → 0 leaves); one seek carries the clock to the
    // first day of IGNIX first (register T0415).
    const bool branched = test::shoot_branched(resources, cared);  // the summer and the days run only without a branch (B1012)
    CAPTURE(branched);
    // The keeper's care before every later seek (CAUSA_ASE_HYDRO, "Das Spieltempo": watering once a day holds the
    // plant, an unwatered patch falls under the wilting point in two to four sunny days, and the pace holds over a
    // jump). A reader of a jump reads the path of the soil from its start (test_hydro.cpp, the pour before a jump
    // over decades), so the patch is poured up to its capacity before each seek, as before the jump to MADURA
    // (B1224, run data/probes/runs/b1224_prune_test_0136.txt: the summer seek of 5670 h started on 2.72 mm of 40 mm
    // left by the jump and the stand died in it).
    const uint32_t pours_to_capacity = static_cast<uint32_t>(capacity_mm / amount_mm) + 1u;
    const auto pour_before_seek = [&resources, cared, amount_mm, pours_to_capacity]() {
        for (uint32_t pour = 0u; pour < pours_to_capacity; ++pour) {
            const double before_mm = test::patch_at(resources, kBranchingPlace).soil_mm;
            const double held_mm = test::patch_at(resources, kBranchingPlace).capacity_mm;
            if (!(before_mm + amount_mm <= held_mm)) break;
            REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
            for (uint32_t frame = 0u;
                 frame < kBoundFrames && !(test::patch_at(resources, kBranchingPlace).soil_mm > before_mm); ++frame) {
                advance_frames(resources, 1u);
            }
        }
    };
    double seq = 2.0;
    const double summer_h = test::hours_to_summer(resources.get_clock());
    CAPTURE(summer_h);
    REQUIRE(summer_h >= 0.0);
    if (!branched && summer_h > 0.0) {
        const VivariumClockView& clock = resources.get_clock();
        REQUIRE(clock.seconds_per_hour > 0.0);
        const double target_h = clock.elapsed_s / clock.seconds_per_hour + summer_h;
        pour_before_seek();
        REQUIRE(resources.seek(seq, GODOT_SEEK_FORM_NONE, summer_h, GODOT_SEEK_FORM_NONE) == ase::kernel::HostStatusOk);
        seq += 1.0;
        (void)test::await_hour(resources, target_h);
        growth_steps += "|summer ";
        still = test::await_still_shoot(resources, cared, growth_steps);
    }
    for (uint32_t day = 1u; !branched && day <= test::kDaysAfterJump; ++day) {
        const VivariumClockView& clock = resources.get_clock();
        REQUIRE(clock.seconds_per_hour > 0.0);
        REQUIRE(clock.hours_per_day > 0.0);
        const double target_h = clock.elapsed_s / clock.seconds_per_hour + clock.hours_per_day;
        pour_before_seek();
        REQUIRE(resources.seek(seq, GODOT_SEEK_FORM_NONE, clock.hours_per_day, GODOT_SEEK_FORM_NONE) ==
                ase::kernel::HostStatusOk);
        seq += 1.0;
        (void)test::await_hour(resources, target_h);
        growth_steps += "| ";
        still = test::await_still_shoot(resources, cared, growth_steps);
    }
    uint32_t branch = 0u;
    uint32_t stem = 0u;
    // the branch and the stem the figure taps are organs of the founder of place 0 (B1012), never of another shoot
    for (const VivariumOrganView& organ : resources.get_organs(GODOT_ORGAN_SEGMENT)) {
        if (organ.body != cared) continue;
        if (organ.order >= 1.0 && branch == 0u) branch = organ.object_id;
        if (organ.order < 1.0 && stem == 0u) stem = organ.object_id;
    }
    CAPTURE(mature_h);
    CAPTURE(frames);
    CAPTURE(growth_steps);  // frame:internodes/leaves/o<top order> at every change, "|" before each day after the jump
    CAPTURE(resources.get_organs(GODOT_ORGAN_LEAF).size());
    CAPTURE(resources.get_organs(GODOT_ORGAN_SEGMENT).size());  // growing: the shoot never held still on the last day
    REQUIRE((branched || still >= test::kShootStillFrames));
    REQUIRE(branch != 0u);
    REQUIRE(stem != 0u);

    const auto carries_organ = [&resources](uint32_t object_id) {
        for (const VivariumOrganView& organ : resources.get_organs(GODOT_ORGAN_SEGMENT)) {
            if (organ.object_id == object_id) return true;
        }
        return false;
    };

    // The tap of the figure on the branch and the tap on the stem go out together, and ONE run of frames waits for
    // both answers (register T0499): the branch falls off the port and PhytomerHubPrneSystem (STEP 3) refuses the
    // stem as no branch. Each tap is a row HUB_SHOT_PRNE_ASK of its own, and both FloraHostPrneSystem (sdk::row_each)
    // and PhytomerHubPrneSystem (hub::row_each) walk every row of a pass, so neither answer waits on the other. A
    // frame of this grown shoot is what bounds the case inside TEST_TIMEOUT_S (T0486 cut the fixed run of the stem
    // wait already); the two waits one after the other were two runs of such frames. The refusal line also says the
    // port read the cut, which a standing stem alone does not; the cut line says the same of the branch.
    CHECK(resources.prune(branch, figure) == ase::kernel::HostStatusOk);
    CHECK(resources.prune(stem, figure) == ase::kernel::HostStatusOk);
    bool cut_seen = false;
    bool refusal_seen = false;
    std::vector<std::string> lines;
    for (uint32_t frame = 0u; frame < kBoundFrames && !(cut_seen && refusal_seen && !carries_organ(branch)); ++frame) {
        advance_frames(resources, 1u);
        lines.clear();
        (void)test::take_log_lines(lines);
        cut_seen = cut_seen || test::any_line_carries(lines, "cut at organ");
        refusal_seen = refusal_seen || test::any_line_carries(lines, "which is no branch; nothing is cut");
    }
    CHECK(cut_seen);
    CHECK_FALSE(carries_organ(branch));
    CHECK(refusal_seen);
    CHECK(carries_organ(stem));
}

}  // namespace ase::adp::godot
