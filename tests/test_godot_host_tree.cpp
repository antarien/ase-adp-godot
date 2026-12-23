/**
 * ASE ADAPTER TESTS - GODOT HOST GROWN TREE
 *
 * @file        test_godot_host_tree.cpp
 * @design      DSGN_024
 * @brief       Pins the bark tube of a birch grown to MADURA as the knot ports hand it to the view
 * @description Register B0295 point 4, B0677: one continuous tube per axis. A seed is poured, ase-time sets the
 *              clock of the host to the game hour ase-plant forecasts for MADURA, and the knot and foot ports are
 *              read as the view reads them (tubes_by_body takes the same records). The case walks the stem from
 *              knot to knot along the lower ring each knot names: every tip ring stands one internode length above
 *              the ring below it
 *              along that internode's own axis, every internode of the stem carries the one wave of its axis,
 *              and the share of the tip displacement grows from ring to ring up the stem as the deflection
 *              line of a beam does. A share that falls between two neighbouring rings swings them apart.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101613 - lay bark tubes
 * @actor       Tree Crown Shaper (TREECROSHA)
 * @created     2026-11-13
 * @modified    2026-12-09
 * @version     00.00.31.00043 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/adp/godot/port/record/types.hpp>
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>
#include <ase/math/math.hpp>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::environment;
using test::patch_at;
using test::patch_stage;
using test::take_log_lines;
using test::vivarium_config;

namespace {

// LINE-BUFFERED BEFORE main, as avt_headless_env.cpp does for the avt tests: doctest writes through std::cout into
// the pipe of ctest, fully buffered there, and the time bound of ctest kills the case with every line it has not
// flushed. The run of build v00.125.11.06261 timed out at 30.49 s and its log (ctest_live.log 02:10:24 to 02:10:54,
// data/probes/runs/tree_test_b1767_0213_lines.txt) holds the host's lines and not one phase line of this case (B1767).
// setvbuf may only run before the first output, so it runs in the static initialisation of this translation unit.
[[maybe_unused]] const int LineBuffered = std::setvbuf(stdout, nullptr, _IOLBF, BUFSIZ);

/** The centre of one ring and the organ it closes. */
struct RingCentre {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    uint32_t count = 0u;
    uint32_t below_organ = GODOT_LINK_NONE;  // the organ of the ring below, GODOT_LINK_NONE at a foot ring
};

}  // namespace

TEST_CASE("B0295 point 4: the stem of a birch at MADURA is one tube, its rings meet along the axis and swing as one beam") {
    // THE WALL TIME OF EACH PHASE IS PRINTED (B1769): the case ran out at 30.30 s in build v00.122.33.06133 and took
    // about 118 s alone on a loaded host (test log 21:39:53 to 21:41:51), and the rule of the test bound shortens the
    // case, never the bound (synt_avt_ctest_timeout). The phase line names where the seconds go: boot and sprout,
    // the jump up to the landing of MADURA, and the wait for the still knot and sway sets.
    const auto started = std::chrono::steady_clock::now();
    const auto seconds_since = [&started]() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    };
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const double booted_s = seconds_since();
    // each phase is printed as it is reached, so a case the time bound ends names the last phase it reached (B1767)
    MESSAGE("phase booted_s=" << booted_s);

    // The seed of place 0 sprouts after a pour, and ase-plant forecasts the hour of MADURA on the patch record.
    advance_frames(resources, 8u);
    const uint32_t cared = patch_at(resources, 0u).object_id;
    // The camera stands before the patch: only a body inside a detail band around the camera shows its organs
    // (ase-pl-flora FloraHubPartSyncSystem reads RND_LOD_BAND of ase-render-data). Without a camera the shoot
    // grows and never reaches the organ and bark ports.
    // THE CAMERA AIMS AT THE LEVELLED STEM BASE. The patch record carries y only once ase-terrain levelled the disc
    // (read_snapshot: a missing value is NOT MEASURED YET, NaN), and the port registry refuses a request with a value
    // that is no finite number (KernelHostPortRegistry::submit, values_fit): run ctest 15:25 asked the view with the
    // y of a patch not yet levelled and the request answered HostStatusInvalidArgument. Frames advance until the
    // place stands whole, bounded as the soil class is.
    constexpr uint32_t kLevelBoundFrames = 32u;
    for (uint32_t frame = 0u; frame < kLevelBoundFrames && !std::isfinite(patch_at(resources, 0u).y); ++frame) {
        advance_frames(resources, 1u);
    }
    const VivariumPatchView& seen = patch_at(resources, 0u);
    REQUIRE(std::isfinite(seen.x));
    REQUIRE(std::isfinite(seen.y));
    REQUIRE(std::isfinite(seen.z));
    REQUIRE(resources.view(seen.x, seen.y + 3.0, seen.z + 6.0, seen.x, seen.y, seen.z) == ase::kernel::HostStatusOk);
    // The seed sprouts when its soil holds the share its species needs, a share of the capacity of the cell's soil
    // class (PlantStgeGrmnSystem): a class of nFK 24 Vol.-% holds 96 mm, so one pour of Regar may not reach it. The
    // case pours Regar's amount again as a player would until the shoot stands, bounded by the pours that fill the
    // capacity once, read from the patch the port carries.
    // The bound is read only once the class stands on the port: before it the capacity is NaN, and a NaN bound
    // ended the loop below before its first pour (measured 2026-11-23 12:32: no "mm asked of ase-hydro" line of
    // FloraHostIrrgSystem in the run, data/probes/runs/adp_tree_test_1123.txt).
    constexpr uint32_t kSoilBoundFrames = 32u;
    REQUIRE(test::await_soil_class(resources, kSoilBoundFrames));
    const double amount_mm = vivarium_config(env.bundle).irrigate_amount_mm;
    const double capacity_mm = patch_at(resources, 0u).capacity_mm;
    constexpr uint32_t kBoundFrames = 256u;
    for (double poured_mm = amount_mm;
         poured_mm < capacity_mm + amount_mm && resources.get_organs(GODOT_ORGAN_SEGMENT).empty();
         poured_mm += amount_mm) {
        // A POUR IS WAITED FOR UNTIL THE SOIL ROSE, NEVER FOR THE SHOOT (T0587): one pour of 25 mm held 0.48 of
        // 52 mm and the seed lay still, while the whole bound for a shoot spent 18 s of the 30 s TEST_TIMEOUT_S (run
        // of 2026-12-06 14:50, data/probes/runs/t0587_tree_timeout_1209.txt). The bound for the shoot runs once,
        // after the last pour, below the loop.
        const double before_mm = patch_at(resources, 0u).soil_mm;
        REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
        for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty() &&
                                  !(patch_at(resources, 0u).soil_mm > before_mm);
             ++frame) {
            advance_frames(resources, 1u);
        }
        // THE SOIL THE SEED SEES IS PRINTED AFTER EVERY POUR: the seed germinates on the share of the raster cell
        // under its patch (GIS_SOIL_WATER), never on the water of the hydro patch. Run 20261204-043434 poured the
        // seed of place 0 to 0.78 in ase-hydro while the patch carried soil_rel 0.0 to the end, because the soil
        // raster writer filed only the first patches of its walk in every tick. A red case names that gap here.
        const VivariumPatchView& poured = patch_at(resources, 0u);
        MESSAGE("phase poured_mm=" << poured_mm << " soil_mm=" << poured.soil_mm << " soil_rel=" << poured.soil_rel
                                   << " capacity_mm=" << poured.capacity_mm << " " << patch_stage(poured));
    }
    for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty(); ++frame) {
        advance_frames(resources, 1u);
    }
    REQUIRE(!resources.get_organs(GODOT_ORGAN_SEGMENT).empty());
    for (uint32_t frame = 0u; frame < kBoundFrames && !(patch_at(resources, 0u).mtur_at_h > 0.0); ++frame) {
        advance_frames(resources, 1u);
    }
    const double mature_h = patch_at(resources, 0u).mtur_at_h;
    REQUIRE(mature_h > 0.0);
    const double sprouted_s = seconds_since();
    MESSAGE("phase sprouted_s=" << sprouted_s << " mature_h=" << mature_h);

    // The jump: ase-time sets the clock to that hour in one write, every module computes the span up to it.
    REQUIRE(resources.seek(1.0, mature_h, GODOT_SEEK_FORM_NONE, GODOT_SEEK_FORM_NONE) == ase::kernel::HostStatusOk);
    uint32_t frames = 0u;
    for (; frames < kBoundFrames; ++frames) {
        advance_frames(resources, 1u);
        const VivariumClockView& clock = resources.get_clock();
        if (clock.seconds_per_hour > 0.0 && clock.elapsed_s / clock.seconds_per_hour >= mature_h) {
            break;
        }
    }
    const double landed_s = seconds_since();
    MESSAGE("phase landed_s=" << landed_s << " jump_frames=" << frames);
    // the knot ports page their records (B0677): the set stands when its size held over a whole Dissemination run.
    // The sway port pages too, each page cut to the records the free entity space grants it (B1769), and the view
    // keeps the last whole sway set until the next one closes: an internode grown since carries GODOT_SWAY_NONE
    // until then. The stand counts only frames in which every stem internode of the body carries its sway.
    const GodotKnotResourceManager& store = resources.knots();
    constexpr uint32_t kStillFrames = 16u;
    std::size_t knot_size = 0u;
    uint32_t still = 0u;
    uint32_t unswayed = 0u;
    // AN UNCHANGED FOOTPRINT KEEPS ITS TILES (B1769): the occupancy rows of the grown birch are filed when its
    // footprint covers other tiles, never in every frame. Filing all 131083 tiles anew in each pass cost 2.23 to
    // 3.39 s per frame after the jump (data/probes/runs/tree_b1769_alone_1203b.txt) and ran the case past its bound.
    // THE STAND COUNTS THE KNOTS OF THE CARED BODY ONLY (B1769): every other shoot of the vivarium hands its organs
    // over from its own workshop, one workshop after another at 2 to 6 s each after the jump (build v00.125.11.06261,
    // ctest_live.log 02:10:34 to 02:10:54), and a size over all bodies reset the stand at each of these takeovers.
    // THE STAND OUTLASTS THE WIDEST MEASURED PAUSE OF THE CARED BODY (B1767): its knot set grows in steps, not in
    // every frame, and a set stands once it held longer than any pause between two of its steps in this run. The
    // run of 07:58 (ctest_live.log) changed the size at frames 2, 10, 18, 26 and 34, a pause of 8 frames, and the
    // fixed kStillFrames of 16 waited two of these pauses: the stand closed at frame 50, 29.47 s, and the time bound
    // ended the case at 30.12 s before its ring checks. kStillFrames stays the stand of a body whose set never
    // stepped within the walk, where no pause is measured.
    uint32_t last_step = 0u;
    uint32_t widest_pause = 0u;
    uint32_t stand_frames = kStillFrames;
    std::vector<std::string> before_still;
    (void)take_log_lines(before_still);
    uint32_t walked = 0u;
    for (uint32_t frame = 0u; frame < kBoundFrames && still < stand_frames; ++frame) {
        advance_frames(resources, 1u);
        ++walked;
        std::size_t size = 0u;
        for (const VivariumKnotView& knot : store.get_knots()) {
            size += knot.body == cared ? 1u : 0u;
        }
        if (size != knot_size) {
            const uint32_t pause = walked - last_step;
            widest_pause = pause > widest_pause ? pause : widest_pause;
            last_step = walked;
            stand_frames = widest_pause + 1u;
        }
        unswayed = 0u;
        for (const VivariumOrganView& organ : resources.get_organs(GODOT_ORGAN_SEGMENT)) {
            if (organ.body == cared && organ.order == 0.0 && organ.sway_freq == GODOT_SWAY_NONE) {
                ++unswayed;
            }
        }
        still = size == knot_size && size > 0u && unswayed == 0u ? still + 1u : 0u;
        // EVERY FRAME OF THE STAND NAMES WHAT HELD OR RESET IT (B1767): the run of build v00.127.01.06351 landed at
        // 6.99 s and spent the 23 s up to the time bound in this loop, about one second a frame, without a line on
        // whether the knot size of the cared body or an internode without its sway reset the stand
        // (data/probes/runs/tree_test_b1767_0347_lines.txt)
        MESSAGE("still frame=" << walked << " s=" << seconds_since() << " knots=" << size << " before=" << knot_size
                               << " unswayed=" << unswayed << " still=" << still << " stand=" << stand_frames);
        knot_size = size;
    }
    CAPTURE(widest_pause);  // the widest pause between two steps of the cared knot set, 0 where it never stepped
    CAPTURE(unswayed);  // above 0: the sway set never closed over the stem within the bound
    CAPTURE(mature_h);
    CAPTURE(frames);
    CAPTURE(knot_size);  // 0: the knot port never paged a knot after the jump; growing: it never held still
    CAPTURE(resources.get_organs(GODOT_ORGAN_SEGMENT).size());
    MESSAGE("phases booted_s=" << booted_s << " sprouted_s=" << sprouted_s << " landed_s=" << landed_s
                               << " still_s=" << seconds_since() << " jump_frames=" << frames
                               << " still_frames=" << walked);
    REQUIRE(still >= stand_frames);
    std::vector<std::string> during_still;
    (void)take_log_lines(during_still);
    uint32_t filings = 0u;
    for (const std::string& line : during_still) {
        if (line.find("[GisLthOccpHubWrtSystem]") != std::string::npos &&
            line.find("row(s) of HUB_GIS_OCC filed") != std::string::npos) {
            ++filings;
        }
    }
    CAPTURE(walked);
    CHECK(filings < walked);  // a still birch files its occupied tiles again only where its footprint moved

    const std::vector<VivariumOrganView>& internodes = resources.get_organs(GODOT_ORGAN_SEGMENT);
    const std::vector<VivariumKnotView>& knots = store.get_knots();
    std::unordered_map<uint32_t, const VivariumOrganView*> organ_of;
    for (const VivariumOrganView& organ : internodes) {
        organ_of.emplace(organ.object_id, &organ);
    }

    // the ring of every internode of the stem: the centre of its tip knot, and the foot knot of the first one; a
    // knot names the internode whose knot is its lower ring, itself at the foot of its axis
    std::unordered_map<uint32_t, RingCentre> tip_of;
    double top_y = 0.0;
    for (const VivariumKnotView& knot : knots) {
        if (knot.body != cared) {
            continue;
        }
        top_y = ase::math::max(top_y, knot.y);
        const auto organ = organ_of.find(knot.object_id);
        if (organ == organ_of.end() || organ->second->order != 0u) {
            continue;
        }
        RingCentre& ring = tip_of[knot.object_id];
        ring.x = knot.x;
        ring.y = knot.y;
        ring.z = knot.z;
        ring.count = 1u;
        ring.below_organ = knot.below == knot.object_id ? GODOT_LINK_NONE : knot.below;
    }
    RingCentre foot;
    for (const VivariumFootView& base : store.get_feet()) {
        const auto ring = tip_of.find(base.object_id);
        if (base.body == cared && ring != tip_of.end() && ring->second.below_organ == GODOT_LINK_NONE) {
            foot.x = base.x;
            foot.y = base.y;
            foot.z = base.z;
            foot.count = 1u;
        }
    }
    REQUIRE(foot.count > 0u);
    REQUIRE(!tip_of.empty());

    // the stem from its first internode up: the internode whose ring below is the foot ring has no stem parent
    std::unordered_map<uint32_t, uint32_t> child_of;
    uint32_t first = GODOT_LINK_NONE;
    for (const auto& entry : tip_of) {
        if (entry.second.below_organ == GODOT_LINK_NONE) {
            first = entry.first;
        } else {
            child_of.emplace(entry.second.below_organ, entry.first);
        }
    }
    REQUIRE(first != GODOT_LINK_NONE);

    double widest = 0.0;
    double worst_offset = 0.0;
    double worst_kink_deg = 0.0;
    double fallen_share = 0.0;
    uint32_t links = 0u;
    uint32_t wave_breaks = 0u;
    const VivariumOrganView* below_organ = nullptr;
    double below_x = foot.x;
    double below_y = foot.y;
    double below_z = foot.z;
    double below_share = organ_of.at(first)->sway_base;
    double below_ax = 0.0;
    double below_ay = 0.0;
    double below_az = 0.0;
    for (uint32_t at = first; at != GODOT_LINK_NONE;) {
        const VivariumOrganView& organ = *organ_of.at(at);
        const RingCentre& ring = tip_of.at(at);
        widest = ase::math::max(widest, organ.radius);
        // the axis of the internode: the template's y turned by its rotation
        const double ax = 2.0 * (organ.qx * organ.qy - organ.qw * organ.qz);
        const double ay = 1.0 - 2.0 * (organ.qx * organ.qx + organ.qz * organ.qz);
        const double az = 2.0 * (organ.qy * organ.qz + organ.qw * organ.qx);
        const double dx = ring.x - below_x;
        const double dy = ring.y - below_y;
        const double dz = ring.z - below_z;
        const double along = dx * ax + dy * ay + dz * az;
        const double px = dx - along * ax;
        const double py = dy - along * ay;
        const double pz = dz - along * az;
        worst_offset = ase::math::max(
            worst_offset, static_cast<double>(ase::math::sqrt(static_cast<float>(px * px + py * py + pz * pz))));
        if (below_organ != nullptr) {
            const double turn = ase::math::clamp(ax * below_ax + ay * below_ay + az * below_az, -1.0, 1.0);
            worst_kink_deg = ase::math::max(
                worst_kink_deg, static_cast<double>(ase::math::acos(static_cast<float>(turn))) * 180.0 / ase::math::PI);
            if (organ.sway_freq != below_organ->sway_freq || organ.sway_mean_x != below_organ->sway_mean_x ||
                organ.sway_mean_z != below_organ->sway_mean_z) {
                ++wave_breaks;
            }
        }
        fallen_share = ase::math::max(fallen_share, below_share - organ.sway_top);
        below_share = organ.sway_top;
        below_x = ring.x;
        below_y = ring.y;
        below_z = ring.z;
        below_ax = ax;
        below_ay = ay;
        below_az = az;
        below_organ = &organ;
        ++links;
        const auto child = child_of.find(at);
        at = child == child_of.end() ? GODOT_LINK_NONE : child->second;
    }
    // a knot stands in metres above the ground at the stem base: its highest is the height of the plant
    MESSAGE("stem internodes=" << links << " of " << tip_of.size() << " height_m=" << top_y
                               << " widest_radius_m=" << widest << " worst_offset_m=" << worst_offset
                               << " worst_kink_deg=" << worst_kink_deg << " wave_breaks=" << wave_breaks
                               << " fallen_share=" << fallen_share << " knots=" << knots.size());
    CHECK(links == tip_of.size());     // one chain: every stem ring hangs on the one below it
    CHECK(worst_offset < 1.0e-3);      // each tip ring stands along its own internode above the ring below
    CHECK(wave_breaks == 0u);          // the stem swings as one beam: one wave on every internode of the axis
    CHECK(fallen_share <= 1.0e-6);     // up the stem the share of the tip displacement never falls
}

}  // namespace ase::adp::godot
