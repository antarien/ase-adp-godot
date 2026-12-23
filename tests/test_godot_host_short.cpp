/**
 * ASE ADAPTER TESTS - GODOT HOST UNREACHABLE GROWING STAGE
 *
 * @file        test_godot_host_short.cpp
 * @design      DSGN_024
 * @brief       Pins the answer the forecast port hands to the view for the growing stage of the client's birch: the hour, no lack
 * @description Register D2676: the forecast port answers for CRESCENDO with an hour or with the growing days the stand
 *              lacks (ase-phytomer PHY_SIZE_SHRT_D, ase-plant PLT_GROW_SHRT_D, the forecast record of ase-pl-flora,
 *              GodotHostResourceManager::stage_short_d), never with neither. The case pours the seed until its shoot
 *              stands, then pours once and moves the clock one game day ahead through the seek port, day by day
 *              (the apex gets its sun factor and level only in the cycle of a whole day, and its forecast only once
 *              the root lifts water into the shoot), until the port answers.
 *
 *              THE BIRCH OF SEED 42 REACHES CRESCENDO (register B1210, D2734). The founder operator of ase-genetics
 *              shifts every gene by its mutation strength of the range width (synt_founder_shift); under the old
 *              vigor range 0.04 to 24 the stem drew the level 0.0808 and lacked growing days, and this case pinned
 *              that lack. With the range 0.04 to 2 the neutral 1 stands near the middle of the gene, the stem keeps
 *              its level near the species (0.92480737 in run 20261130-101514) and the port gives the hour, no lack
 *              beside it (avt_test_1130v: due_h 902175). The lack itself is pinned where it is computed and carried:
 *              test_phytomer.cpp (a stem whose growth time ends before the seedling bound), test_plant.cpp
 *              (PlantStgeFcstSystem publishes it, never an hour) and test_flora.cpp (FloraHubStndFcstSyncSystem).
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle. THE PATCH IS THE
 *              CLIENT'S OWN: the shared configuration of the bundle tests lays betula_pendula on seed 1 + place
 *              (test_godot_host_config.hpp), and a founder of another seed is another individual;
 *              this target lays place 0 as config/vivarium_start.json does, betula_pendula on seed 42 (T0416).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:6592 - time growth by age
 * @actor       VPS Basic Growth Time (VPSGROWTHTIME)
 * @created     2026-11-27
 * @modified    2026-12-09
 * @version     00.03.23.00183 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"
#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::environment;
using test::patch_at;
using test::vivarium_config;

namespace {

constexpr uint32_t kBirchPlace = 0u;      // the place of the birch of seed 42 in the client's start configuration
constexpr const char* kBirchSpecies = "betula_pendula";  // its species there (config/vivarium_start.json, patches[0])
constexpr uint32_t kBirchSeed = 42u;      // its seed there
constexpr uint32_t kSoilBoundFrames = 32u; // frames the case waits for the soil class of the cell at most
constexpr uint32_t kBoundFrames = 256u;   // frames the case waits for a shoot or a forecast at most
constexpr uint32_t kRootDays = 60u;       // game days of care the case gives the root at most to lift its first water
constexpr double kSettleS = 4.0;          // debug.settle_s there: simulated seconds a jump settles before it is judged

// The forecast port has answered for the growing stage: an hour or a lack.
bool answered(const GodotHostResourceManager& resources, const VivariumPatchView& patch) {
    const auto position = static_cast<uint8_t>(patch.stage + 1u);
    return resources.stage_due_h(patch, position) > 0.0 || std::isfinite(resources.stage_short_d(patch, position));
}

// Frames until the clock record says the shoot clock took the time of the last jump: ase-phytomer's growth clock
// (PHY_CLK_LAST_S, VivariumClockView::shoot_s) stands at `target_s`, the game second the jump set, or past it
// (phytomer_module.hpp, PhytomerHubClkPubSystem). It is no cycle signal: PhytomerClkCalcSystem sets the value in
// every Dissemination pass before it asks for a new day (phytomer_clk_calc_sys.cpp, STEP 4), so the cycle over the
// new day may still wait for the day count of ase-calendar; only the settle after it (await_settle) covers that.
uint32_t await_cycle(GodotHostResourceManager& resources, double target_s) {
    uint32_t frames = 0u;
    for (; frames < kBoundFrames; ++frames) {
        const VivariumClockView& clock = resources.get_clock();
        if (clock.shoot_known && clock.shoot_s >= target_s) {
            break;
        }
        advance_frames(resources, 1u);
    }
    return frames;
}

// Frames until the host simulated kSettleS at the new time since `landed_s` (stage_seconds when the clock stood at
// the jump's hour), or the port answered first: the settle of the app's own landing (VivariumView::follow_debug,
// VivariumJump::sought_run_s against debug.settle_s), after which the slower tiers ran their passes at the new time.
// The settle is reckoned for the calendar and ephemeris chain (the _lapse note there); the forecast also passes the
// 1 Hz Dissemination passes of ase-phytomer and ase-plant. An answer that lands after the settle is read in the
// frames of the next jump and ends the loop there, one game day later, never as a red check.
uint32_t await_settle(GodotHostResourceManager& resources, double landed_s) {
    uint32_t frames = 0u;
    for (; frames < kBoundFrames && resources.stage_seconds() - landed_s < kSettleS &&
           !answered(resources, patch_at(resources, kBirchPlace));
         ++frames) {
        advance_frames(resources, 1u);
    }
    return frames;
}

// The patch of place 0 as the client's start configuration lays it: the birch of seed 42.
void lay_client_birch(VivariumStartConfig& config) {
    for (VivariumPatchSpec& patch : config.patches) {
        if (patch.place == kBirchPlace) {
            patch.species = kBirchSpecies;
            patch.seed = kBirchSeed;
        }
    }
}

}  // namespace

TEST_CASE("D2676, B1210: the forecast port gives the birch of seed 42 the hour of CRESCENDO, and no lack beside it") {
    AdapterEnvironment& env = environment(&lay_client_birch);
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    advance_frames(resources, 8u);
    const uint32_t cared = patch_at(resources, kBirchPlace).object_id;
    // THE PATCH STANDS ON ITS GROUND FIRST (register B1587): its y is NaN until ase-gis answers the ground under the
    // centre and ase-pl-flora lays it on the record, and the host port refuses a view with a value that is no number
    // (KernelHostPortRegistry::submit, values_fit: build 20261202-191920 asked after 8 frames and got INPUT_REJECTED).
    // The frames advance until the record carries the height, bounded as the stem base case of the scene test is.
    for (uint32_t frame = 0u; frame < kBoundFrames && !std::isfinite(patch_at(resources, kBirchPlace).y); ++frame) {
        advance_frames(resources, 1u);
    }
    // The camera stands before the patch: only a body inside a detail band around the camera grows its organs.
    const VivariumPatchView& seen = patch_at(resources, kBirchPlace);
    REQUIRE(std::isfinite(seen.y));
    REQUIRE(resources.view(seen.x, seen.y + 3.0, seen.z + 6.0, seen.x, seen.y, seen.z) == ase::kernel::HostStatusOk);
    // The seed sprouts once its soil holds the share its species needs; the case pours as a player would, bounded by
    // the pours that fill the capacity of the cell once (the same walk as test_godot_host_tree.cpp).
    REQUIRE(test::await_soil_class(resources, kSoilBoundFrames));
    // A POUR WAITS FOR ITS SETTLE, NEVER FOR THE BOUND (register B1587): a pour that leaves the soil below the
    // germination share of the seed gives no shoot in any number of frames, and waiting the bound of frames for it
    // cost the whole bound (data/probes/runs/b1587_short_days_1209.txt: the first pour of 25 mm at 07:24:46, the
    // second at 07:25:41 after 256 frames, its shoot before 07:25:44; 83.47 s for the case against the 30 s of
    // ctest). The pour settles as the app's own landing does, debug.settle_s of simulated time, in which the 1 Hz
    // passes of ase-hydro, ase-pl-flora and ase-plant ran over the new soil water; no shoot by then, the next pour.
    const double amount_mm = vivarium_config(env.bundle).irrigate_amount_mm;
    const double capacity_mm = patch_at(resources, kBirchPlace).capacity_mm;
    uint32_t pours = 0u;
    for (double poured_mm = amount_mm;
         poured_mm < capacity_mm + amount_mm && resources.get_organs(GODOT_ORGAN_SEGMENT).empty();
         poured_mm += amount_mm) {
        REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
        ++pours;
        const double poured_s = resources.stage_seconds();
        uint32_t frame = 0u;
        for (; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty() &&
               resources.stage_seconds() - poured_s < kSettleS;
             ++frame) {
            advance_frames(resources, 1u);
        }
        CHECK(frame < kBoundFrames);
    }
    MESSAGE("shoot after " << pours << " pour(s) of " << amount_mm << " mm on a capacity of " << capacity_mm << " mm");
    REQUIRE(!resources.get_organs(GODOT_ORGAN_SEGMENT).empty());

    // The lack is measured from the apex of the shoot, and ase-phytomer lays its sun factor and its level only in the
    // cycle of a whole game day (PhytomerClkTickTag); the cycle of the sprout files no PHY_SIZE_SHRT_D yet. A game day
    // is far more than the bound of frames at the default pace, so the case moves the clock one day ahead through
    // the seek port as a player in the debug mode would, and ase-time answers it.
    // The forecast grows the stem with the water its root lifts (PhytomerMeasFcstSystem, register B1281): ase-kormus
    // lifts water into the shoot only once ase-radix measured the depth of its root (RDX_DEPTH), and a shoot without
    // water gets no hour (run 1130z2: the factor of the stand stood, the depth of the root never, the port gave nan).
    // The case therefore cares as a player does, one pour and one game day at a time, until the port answers.
    // EVERY DAY IS A SEEK OF ITS OWN NUMBER (T0500): ase-time judges each request number once, a new jump is a new
    // number (CAUSA_ASE_TIME, "The Seek Contract"). Under one number for every day the clock jumped once (run
    // t0500_short_unbound_1130: one TimeClkSeekCalcSystem line for 20 requests), every later day ran both bounds of
    // 256 frames out, and the program took 203.73 s against the 30 s bound of ctest.
    // A DAY WAITS FOR ITS CYCLE AND ITS SETTLE, NEVER FOR THE BOUND (register B1587): the answer of a day comes only
    // from the cycle of its jump, and that chain has run once the shoot stands at the clock and the host simulated
    // debug.settle_s at the new time, as the app's own landing waits. Waiting the bound of frames for an answer the
    // cycle did not give cost every unanswered day the whole bound (data/probes/short_day_profile_1203.py: 12.00 s to
    // 12.95 s a day in test_short_1203b.txt, 43.72 s in short_test_alone_1203.txt) and ran the case past the 30 s of
    // ctest though it passed (ctest_adp_red5_1203.txt: 265.36 s).
    const VivariumClockView& clock = resources.get_clock();
    REQUIRE(clock.seconds_per_hour > 0.0);
    REQUIRE(clock.hours_per_day > 0.0);
    for (uint32_t day = 0u; day < kRootDays && !answered(resources, patch_at(resources, kBirchPlace)); ++day) {
        REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
        const double target_h = clock.elapsed_s / clock.seconds_per_hour + clock.hours_per_day;
        const double seq = static_cast<double>(day + 1u);
        REQUIRE(resources.seek(seq, GODOT_SEEK_FORM_NONE, clock.hours_per_day, GODOT_SEEK_FORM_NONE) ==
                ase::kernel::HostStatusOk);
        CAPTURE(day);
        const uint32_t hour_frames = test::await_hour(resources, target_h);
        CHECK(hour_frames < test::kShootBoundFrames);
        // The settle counts from the landing, the frame in which the clock stood at the jump's hour, as the app's own
        // landing does (VivariumJump::sought_run_s): the frames the shoot clock takes to reach the jump run inside the
        // settle, never before it. Taken after await_cycle, every day added those frames to the settle (build ctest 14:43,
        // ase-adp-godot-short-test Timeout 30.26 s with the fourth day's answer still out).
        const double landed_s = resources.stage_seconds();
        const uint32_t cycle_frames = await_cycle(resources, target_h * clock.seconds_per_hour);
        CHECK(cycle_frames < kBoundFrames);
        const uint32_t settle_frames = await_settle(resources, landed_s);
        CHECK(settle_frames < kBoundFrames);
        // EVERY DAY NAMES WHERE ITS FRAMES WENT (register B1587): the ctest run of 14:43 on 2026-12-03 jumped four
        // days 4.11 s, 4.79 s and 4.75 s apart (TimeClkSeekCalcSystem, seek 1 to 4) and timed out without an answer,
        // but no line said which wait took the day; the next run reads it here.
        MESSAGE("day " << day << ": hour " << hour_frames << " cycle " << cycle_frames << " settle " << settle_frames
                       << " frames, answered " << answered(resources, patch_at(resources, kBirchPlace)));
    }
    const VivariumPatchView& birch = patch_at(resources, kBirchPlace);
    REQUIRE(birch.sprout);
    const auto grow = static_cast<uint8_t>(birch.stage + 1u);
    const double due_h = resources.stage_due_h(birch, grow);
    const double short_d = resources.stage_short_d(birch, grow);
    CAPTURE(due_h);
    CAPTURE(short_d);
    // The port answers, and for this individual the answer is the hour: a game hour ahead of the clock, no lack.
    REQUIRE(due_h > 0.0);
    CHECK(due_h > clock.elapsed_s / clock.seconds_per_hour);
    CHECK(!std::isfinite(short_d));
    // The mature stage carries no lack: ase-plant forecasts it from the age, which always grows.
    CHECK(!std::isfinite(resources.stage_short_d(birch, static_cast<uint8_t>(grow + 1u))));
}

}  // namespace ase::adp::godot
