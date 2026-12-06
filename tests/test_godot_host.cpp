/**
 * ASE ADAPTER TESTS - GODOT HOST
 *
 * @file        test_godot_host.cpp
 * @design      DSGN_021
 * @brief       Pins the one game host of GodotHostResourceManager against the real bundle: boot of the whole
 *              set, the log, pouring, the organ and instance ports, the cycle line and the teardown
 * @description PLAN_ASE_VIVARIUM_PHASE_01_INTEG, the parts of L1 and L3 that do not need a window, and
 *              PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.6 and 03.11; the clock of L5 stands in
 *              test_godot_host_clock.cpp on a game host of its own. The manager boots the SAME bundle Godot
 *              loads: every unit's library and staged manifest, the data root and the index, side by side
 *              in the build's bundle directory (clients/avt-client-android/cmake/AvtRuntime.cmake), with
 *              the configuration and the game host of test_godot_host_support.hpp. No Godot in this
 *              process - that is why the host part carries no Godot type. What the manager refuses before
 *              a game host exists stands in test_godot_host_refusal.cpp, what the scene ports carry -
 *              templates, sky, ground, stem base - in test_godot_host_scene.cpp.
 *
 *              THE GAME HOST STARTS ONCE PER RUN. One manager boots the set once, with the log file, and
 *              every case runs against it in file order; the last of them tears it down.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Component System (ECS)
 * @created     2026-10-05
 * @modified    2026-12-05
 * @version     00.00.29.00035 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/fileio/text_reader.hpp>
#include <ase/math/math.hpp>
#include <ase/utils/fs.hpp>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::any_line_carries;
using test::environment;
using test::patch_at;
using test::take_log_lines;
using test::vivarium_config;
using test::without_colour;

TEST_CASE("L1: the game host starts once - the whole set from the bundle, four patches by place, the game clock") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    CHECK(resources.running());
    CHECK(std::string(resources.failure_step()).empty());
    CHECK(resources.failure_status() == ase::kernel::HostStatusOk);

    const VivariumBundleInfo& info = resources.get_bundle();
    CHECK(info.data_root == "data");
    CHECK(resources.unit_count() == info.units.size());
    bool flora = false;
    bool star = false;
    for (const VivariumBundleUnit& unit : info.units) {
        flora = flora || unit.unit == "ase-pl-flora";
        star = star || unit.unit == "ase-hub";
        CHECK(!unit.version.empty());
    }
    CHECK(flora);
    CHECK(star);
    CHECK(resources.system_count() > 0u);
    CHECK(resources.tick_count() == 0u);

    // The boot runs no tick: the ports carry what the modules published so far, and the views
    // fill with the first runs of the modules - as many frames as the record cap of the patch port takes to grow
    // from 0 to the four beds (B0932), bounded by test::kPatchBoundFrames.
    // The wait names on a red what it ran: the ticks and the runs of Dissemination, the schedule FloraHostSpcCalcSystem
    // folds the record cap in (Cyclic, once a second of stage time), so a red says whether the bound was too short in
    // folds or the cap stood still over enough of them (B0932: 0 of 4 beds after kPatchBoundFrames, red run 21:16).
    // Red run 21:57 (3 of 4 beds at 32 ticks): GisQryFlatCalcSystem answered tiles still being mapped as locked; it
    // answers them no more (B0932), and "[GisQryFlatSumSystem] locked tiles by cause" names any lock left.
    uint64_t folds_before = 0u;
    const bool folds_known =
        resources.schedule_runs("Dissemination", &folds_before) == ase::kernel::HostStatusOk;
    const uint64_t ticks_before = resources.tick_count();
    const bool beds_laid = test::await_laid_patches(resources, test::kPatchBoundFrames);
    uint64_t folds_after = 0u;
    (void)resources.schedule_runs("Dissemination", &folds_after);
    INFO("ticks run: " << (resources.tick_count() - ticks_before) << ", Dissemination runs: "
                       << (folds_known ? folds_after - folds_before : 0u) << " (known " << folds_known
                       << "), beds laid: " << test::laid_patch_count(resources));
    CHECK(beds_laid);
    // THE SOIL WATER COMES THROUGH THE CELL OF ase-gis (usecase:100364): ase-hydro files HYD_SOIL_WATER_REL,
    // GisHydSoilSynSystem lays it into GIS_CAT_HYDRO_SOIL, the enrichment files GIS_SOIL_WATER for the patch,
    // and only then FloraHubSoilSyncSystem lays the soil row the soil port carries - one Dissemination run
    // per link, once in four frames. The case waits for the soil record of every patch, bounded - and for
    // the capacity of its soil class: the lay capacity test::kPatchCapacityMm is a number too, and it stands
    // on the port until HydroSoilCapCalcSystem replaced it with the class value of the patch's own cell, some
    // Dissemination runs on (measured 2026-11-23 11:21 after this wait: the class of each place, 96 mm on place 0
    // against the 48 mm the case expected then, data/probes/runs/adp_three_tests_1123.txt).
    constexpr uint32_t kSoilBoundFrames = 32u;
    CHECK(test::await_soil_class(resources, kSoilBoundFrames));
    for (uint32_t place = 0u; place < 4u; ++place) {
        const VivariumPatchView& patch = patch_at(resources, place);
        CHECK(patch.place == place);
        CHECK(resources.get_patch(patch.object_id) == resources.get_patch_at(place));
        // THE CAPACITY IS THE ONE OF THE SOIL CLASS OF ITS OWN METRE, never the one of the lay request
        // (HydroSoilCapCalcSystem, PLAN_ASE_VIVARIUM_PHASE_10_HYDRO H.1): the root depth times the nFK of the
        // KA5 class ase-pedosphere draws for the cell under the patch, from rock and landform. WHICH class a
        // place gets is a draw of the owner and moves with every change of that draw, and the adapter sees no
        // module header (ARCH_ASE_KERNEL_EMBEDDED, Layers and Boundaries), so this case asserts no class number
        // of its own: the rule "root depth times the nFK of the class" is proven where it is computed,
        // test_hydro_soil_cap.cpp "Each class holds the root depth times its usable field capacity". Here the
        // port carries it: a finite, positive capacity that is no longer the 100 mm of the lay request.
        CHECK_FALSE(std::isnan(patch.capacity_mm));
        CHECK(patch.capacity_mm > 0.0);
        CHECK(patch.capacity_mm != doctest::Approx(test::kPatchCapacityMm));
        CHECK(patch.soil_mm <= 20.0);
        CHECK(patch.seed);  // the stage of a fresh patch equals stage_seed of flora.stage.v1 (usecase:101635)
        CHECK(patch.stage < GODOT_STAGE_COUNT);
        CHECK_FALSE(patch.sprout);
        CHECK_FALSE(patch.grow);
        CHECK_FALSE(patch.mature);
        CHECK(patch.cond_known);  // the condition of a seed equals a code of flora.cond.v1
        CHECK_FALSE(patch.wilted);
        CHECK_FALSE(patch.dead);
    }
    CHECK(resources.get_patch_at(4u) == nullptr);
    CHECK(resources.get_patch(GODOT_NO_OBJECT) == nullptr);
    CHECK(resources.get_clock().known);
    // The ground of each laid patch comes back through the patch port unchanged.
    CHECK(patch_at(resources, 0u).soil == GODOT_SOIL_MEADOW);
    CHECK(patch_at(resources, 3u).soil == GODOT_SOIL_FOREST);
}

TEST_CASE("the host's lines and the view's own line reach the log file") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    CHECK(any_line_carries(env.boot_lines, "[KernelEmbeddedHost] loaded"));
    CHECK(any_line_carries(env.boot_lines, "[KernelEmbeddedHost] started"));
    CHECK(resources.note("boot line probe") == ase::kernel::HostStatusOk);

    std::vector<std::string> lines;
    CHECK(take_log_lines(lines) > 0u);
    CHECK(any_line_carries(lines, "[AVT] boot line probe"));
    for (const std::vector<std::string>* group : {&env.boot_lines, &lines}) {
        for (const std::string& line : *group) {
            CHECK((line.empty() || line.back() != '\n'));
        }
    }
    // Taken means taken: a second read without a new line finds none.
    std::vector<std::string> again;
    CHECK(take_log_lines(again) == 0u);
    CHECK(ase::utils::fs::is_regular_file(ASE_ADP_GODOT_TEST_LOG));
}

TEST_CASE("L3: a pour arrives as more soil water of that patch - after the modules ran, never optimistically") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    advance_frames(resources, 8u);
    const VivariumPatchView before_poured = patch_at(resources, 0u);
    const VivariumPatchView before_other = patch_at(resources, 1u);

    const double amount_mm = vivarium_config(env.bundle).irrigate_amount_mm;  // the pour of the button Regar
    CHECK(resources.irrigate(before_poured.object_id, amount_mm) == ase::kernel::HostStatusOk);
    // Nothing optimistic: the view still shows what the port reported.
    CHECK(patch_at(resources, 0u).soil_mm == doctest::Approx(before_poured.soil_mm));

    // Four Dissemination runs: the plugin takes the pour, ase-hydro takes and balances it.
    advance_frames(resources, 16u);
    CHECK(patch_at(resources, 0u).soil_mm > before_poured.soil_mm + 20.0);  // 25 mm, less evaporation
    // The other one takes no pour: it starts dry at HYDRO_WATER_MIN_MM, cannot evaporate below it, and only the
    // groundwater moves it, by micrometres (CAUSA_ASE_HYDRO, the water balance per patch) - never by a pour.
    CHECK(patch_at(resources, 1u).soil_mm < before_other.soil_mm + 1.0);

    // An object the plugin does not know is taken by the port and poured nowhere.
    CHECK(resources.irrigate(GODOT_NO_OBJECT - 1u, amount_mm) == ase::kernel::HostStatusOk);
    advance_frames(resources, 8u);
    CHECK(test::laid_patch_count(resources) == 4u);
}

TEST_CASE("Nivelar: a level request without a led figure is taken by the level port and levels nothing (T.29)") {
    // PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29: Nivelar is a sequence of stabs of one figure, never a levelled disc, so
    // the request names the figure (bearer); a request that names none (GODOT_NO_OBJECT, no figure led) is refused
    // by FloraHostLvlSystem. The levelling by the stabs of the led figure is pinned in test_godot_host_figure.cpp
    // (register B1508).
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    advance_frames(resources, 8u);
    const VivariumPatchView before = patch_at(resources, 0u);
    // The patch stands on the ground as it lies: its height is the answer of ase-gis under its centre, a number.
    REQUIRE(std::isfinite(before.y));

    std::vector<std::string> lines;
    (void)take_log_lines(lines);
    lines.clear();
    CHECK(resources.level(before.object_id, GODOT_NO_OBJECT) == ase::kernel::HostStatusOk);
    advance_frames(resources, 16u);
    (void)take_log_lines(lines);
    CHECK(any_line_carries(lines, "nothing is levelled"));
    // Nothing levelled, nothing moved: the stem base stays on its ground.
    const VivariumPatchView after = patch_at(resources, 0u);
    CHECK(after.y == doctest::Approx(before.y).epsilon(1e-4));

    // An object the plugin does not know is taken by the port and levels nothing.
    CHECK(resources.level(GODOT_NO_OBJECT - 1u, GODOT_NO_OBJECT) == ase::kernel::HostStatusOk);
    advance_frames(resources, 8u);
    CHECK(test::laid_patch_count(resources) == 4u);
}

TEST_CASE("the view request is taken by the view port, and a place outside the world places no camera") {
    // 03.11 point 7: ase-pl-flora files the eye for ase-camera, whose camera the level of detail measures
    // from. No port carries the camera back; the request is taken and the host keeps running.
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumPatchView patch = patch_at(resources, 0u);
    CHECK(resources.view(patch.x, patch.y + 3.0, patch.z + 6.0, patch.x, patch.y, patch.z) ==
          ase::kernel::HostStatusOk);
    advance_frames(resources, 4u);
    // A non-finite eye never reaches the plugin: the host port refuses every record with a value that is
    // no number (kernel_host_port_registry.cpp, the record check of submit).
    CHECK(resources.view(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0, 0.0, 0.0, 0.0) ==
          ase::kernel::HostStatusInvalidArgument);
    // A non-finite look-at point is refused the same way.
    CHECK(resources.view(patch.x, patch.y + 3.0, patch.z + 6.0, std::numeric_limits<double>::quiet_NaN(), 0.0,
                         0.0) == ase::kernel::HostStatusInvalidArgument);
    // A finite place beyond the world is taken by the port and refused by the plugin, which keeps the
    // camera where it stood: twice FLORA_WORLD_SPAN_M (ase-pl-flora, 1000 km) on the first axis.
    constexpr double kBeyondWorldM = 2.0e6;
    CHECK(resources.view(kBeyondWorldM, 0.0, 0.0, 0.0, 0.0, 0.0) == ase::kernel::HostStatusOk);
    advance_frames(resources, 4u);
    CHECK(test::laid_patch_count(resources) == 4u);
}

TEST_CASE("the poured seed sprouts, and its shoot and root reach the organ ports within a few frames") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const uint32_t cared = patch_at(resources, 0u).object_id;
    const uint64_t generation = resources.organ_generation();

    // The pours of L3 and of this case let the seed on place 0 sprout; its first internode and its proximal roots are
    // published in the run it sprouted (ase-phytomer, ase-radix: an unshown organ publishes at once),
    // read into the plugin's inputs and laid on the ports in the frame after. The bound is a few
    // Dissemination runs.
    //
    // ONE RUN OF THE ORGAN SCHEDULE FIRST, whether the shoot sprouted during the frames of L3 or does so
    // here: the manager reads the organ ports anew after every run of that schedule, so one run lays a
    // new generation either way. Without it the case measured where L3 stopped - a shoot already on the
    // port left the walk below without a single frame and the generation unchanged (measured
    // 2026-10-21 on v00.00.26: the shoot stood on the port at the start of the case, 20 > 20).
    constexpr uint32_t kRunFrames = 4u;  // Dissemination runs once in four frames of a quarter second
    constexpr uint32_t kBoundFrames = 32u;
    advance_frames(resources, kRunFrames);
    for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty(); ++frame) {
        advance_frames(resources, 1u);
    }
    // THE SEED SPROUTS WHEN ITS SOIL HOLDS THE SHARE ITS SPECIES NEEDS, never at a number of pours: the
    // germination bound of the species (PlantStgeGrmnSystem) is a share of the capacity of the cell's soil class,
    // and a class of nFK 24 Vol.-% holds 96 mm, so one pour of Regar may not reach it. The case pours again as a
    // player would, Regar's amount each time, until the shoot stands; the pours that fill the capacity once are
    // the bound, read from the patch the port carries.
    // The bound stands only once the class reached the port; a case run on its own reads NaN before it.
    REQUIRE(test::await_soil_class(resources, kBoundFrames));
    const double amount_mm = vivarium_config(env.bundle).irrigate_amount_mm;
    const double capacity_mm = patch_at(resources, 0u).capacity_mm;
    for (double poured_mm = amount_mm;
         poured_mm < capacity_mm + amount_mm && resources.get_organs(GODOT_ORGAN_SEGMENT).empty();
         poured_mm += amount_mm) {
        REQUIRE(resources.irrigate(cared, amount_mm) == ase::kernel::HostStatusOk);
        for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_organs(GODOT_ORGAN_SEGMENT).empty(); ++frame) {
            advance_frames(resources, 1u);
        }
    }
    REQUIRE(!resources.get_organs(GODOT_ORGAN_SEGMENT).empty());
    CHECK(!resources.get_organs(GODOT_ORGAN_ROOT).empty());
    CHECK(resources.organ_generation() > generation);
    for (const VivariumOrganView& segment : resources.get_organs(GODOT_ORGAN_SEGMENT)) {
        CHECK(segment.body == cared);
        CHECK(segment.y >= 0.0);       // the shoot stands above the ground
        CHECK(segment.length > 0.0);
    }
    for (const VivariumOrganView& root : resources.get_organs(GODOT_ORGAN_ROOT)) {
        CHECK(root.body == cared);
        CHECK(root.y <= 0.0);          // the root lies below it
    }
    // Only the poured patch carries a plant; an unknown class answers nothing.
    CHECK(resources.get_organs(GODOT_ORGAN_COUNT).empty());

    // 03.11 step 2: the internodes reach the instance port too - one record per internode, named by an
    // organ record of the same object id, its 3x4 the one ase-render-data computed. ase-render-data
    // takes its axes from the organ rows the organ ports carry, so its records may follow them by a
    // frame; the checks below hold in either frame: a rotation scaled - never a reflection - with the
    // template's y along the organ and an even scale across it, the base above the ground.
    for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_instances(GODOT_ORGAN_SEGMENT).empty();
         ++frame) {
        advance_frames(resources, 1u);
    }
    REQUIRE(!resources.get_instances(GODOT_ORGAN_SEGMENT).empty());
    const std::vector<VivariumOrganView>& segments = resources.get_organs(GODOT_ORGAN_SEGMENT);
    for (const VivariumInstanceView& record : resources.get_instances(GODOT_ORGAN_SEGMENT)) {
        const VivariumOrganView* segment = nullptr;
        for (const VivariumOrganView& candidate : segments) {
            if (candidate.object_id == record.object_id) {
                segment = &candidate;
            }
        }
        REQUIRE(segment != nullptr);
        CHECK(segment->body == cared);
        const float* m = record.rows;
        const float across_x = ase::math::sqrt(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);
        const float along_y = ase::math::sqrt(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]);
        const float across_z = ase::math::sqrt(m[2] * m[2] + m[6] * m[6] + m[10] * m[10]);
        const double determinant = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) +
                                   m[2] * (m[4] * m[9] - m[5] * m[8]);
        CHECK(along_y > 0.0);
        CHECK(across_x > 0.0);
        CHECK(across_x == doctest::Approx(across_z));
        CHECK(determinant > 0.0);
        CHECK(m[7] >= 0.0f);           // the origin row up: the internode starts above the ground
    }
    // The root lies in the ground and has no instance port; an unknown class answers nothing.
    CHECK(resources.get_instances(GODOT_ORGAN_ROOT).empty());
    CHECK(resources.get_instances(GODOT_ORGAN_COUNT).empty());
}

TEST_CASE("03.6: the cycle line counts the organs on the ports and the time the units spent since the cursors") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumStartConfig config = vivarium_config(env.bundle);

    CycleMeasure measure;
    for (const VivariumBundleUnit& unit : resources.get_bundle().units) {
        measure.units.push_back(unit.unit);
    }
    for (uint32_t i = 0u; i < ase::kernel::KernelEmbeddedHost::schedule_count(); ++i) {
        measure.schedules.emplace_back(ase::kernel::KernelEmbeddedHost::schedule_name(i));
    }
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        measure.organ_words.emplace_back(GodotHostResourceManager::organ_word(c));
        measure.organ_ports.push_back(config.organ_ports[c]);
    }
    REQUIRE(cycle_measure_valid(measure));
    REQUIRE(resources.measure_begin(measure));

    // Four frames: Dissemination runs once, every other schedule of the set at least as often.
    advance_frames(resources, 4u);
    std::string line;
    REQUIRE(resources.measure_cycle(measure, line));
    CAPTURE(line);
    CHECK(line.rfind("cycle=1 organs segment=", 0) == 0);  // the line starts with its cycle and the classes
    // The seed of the sprout case grew a shoot: a segment record of order 0 stands on the port.
    CHECK(line.find(" segment=0 ") == std::string::npos);
    CHECK(line.find(" orders 0=") != std::string::npos);
    // That segment record is an internode: it carries the bark value, and the nodes of order 0 count it
    // (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.0); the nodes stand after the orders and before the time.
    const std::size_t nodes_at = line.find(" nodes 0=");
    CHECK(nodes_at != std::string::npos);
    CHECK(nodes_at > line.find(" orders "));
    CHECK(nodes_at < line.find(" time_us "));
    CHECK(line.find(" nodes 0=0 ") == std::string::npos);
    // Time was spent in the four frames, and the line sums it.
    CHECK(line.find(" time_us ") != std::string::npos);
    CHECK(line.find(" time_us_cycle=0 ") == std::string::npos);
    CHECK(line.find(" pss_kib=") != std::string::npos);
    // The entity space follows the time: both words stand, born before gone, both before the memory, and
    // a pair is named only with a change - never with =0.
    const std::size_t born_at = line.find(" ent_born");
    const std::size_t gone_at = line.find(" ent_gone");
    CHECK(born_at != std::string::npos);
    CHECK(gone_at != std::string::npos);
    CHECK(born_at > line.find(" time_us_cycle="));
    CHECK(born_at < gone_at);
    CHECK(gone_at < line.find(" pss_kib="));
    CHECK((line.substr(born_at, line.find(" pss_kib=") - born_at) + " ").find("=0 ") == std::string::npos);
    CHECK(measure.seen_born.size() == measure.units.size() * measure.schedules.size());
    CHECK(measure.cycle == 1u);
    // Every named pair carries the passes that spent its time: <us>/<runs>, and a pair that took time
    // ran at least once - a pair with time and no pass would be a cursor that moved one total only.
    const std::size_t times_at = line.find(" time_us ");
    REQUIRE(times_at != std::string::npos);
    const std::size_t first_pair = times_at + std::string(" time_us ").size();
    const std::string first = line.substr(first_pair, line.find(' ', first_pair) - first_pair);
    CAPTURE(first);
    const std::size_t slash = first.find('/');
    REQUIRE(slash != std::string::npos);
    CHECK(first.find('=') < slash);
    CHECK(first.substr(slash + 1u) != "0");
    CHECK(line.find("/0 ") == std::string::npos);

    // A measure without its names never runs, and a refused read names what it refused.
    CycleMeasure empty;
    CHECK(!cycle_measure_valid(empty));
    CycleMeasure wrong = measure;
    wrong.units.push_back("ase-not-in-the-bundle");
    wrong.seen_us.assign(wrong.units.size() * wrong.schedules.size(), 0u);
    wrong.seen_runs.assign(wrong.units.size() * wrong.schedules.size(), 0u);
    wrong.seen_born.assign(wrong.units.size() * wrong.schedules.size(), 0u);
    wrong.seen_gone.assign(wrong.units.size() * wrong.schedules.size(), 0u);
    CHECK(!resources.measure_cycle(wrong, line));
    CHECK(line.find("refused=time:ase-not-in-the-bundle@") != std::string::npos);
}

TEST_CASE("H.9 I-4: the salt port reaches the view, both halves and the sum, chunk for chunk") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    // The salt record of a chunk stands on hydrogeology.salt.v1 only once ase-gis answered the water half
    // (ase-hydro), the soil half (ase-pedosphere) and their sum; bounded wait, one quarter second per frame.
    constexpr uint32_t SALT_BOUND_FRAMES = 120u;  // 30 s of world time, the salt chain closes long before
    for (uint32_t frame = 0u; frame < SALT_BOUND_FRAMES && resources.get_salt().empty(); ++frame) {
        advance_frames(resources, 1u);
    }
    const std::vector<VivariumSaltView>& salt = resources.get_salt();
    REQUIRE(!salt.empty());
    CHECK(resources.salt_generation() > 0u);
    for (std::size_t i = 0u; i < salt.size(); ++i) {
        const VivariumSaltView& chunk = salt[i];
        CAPTURE(chunk.object_id);
        CHECK(chunk.hyd_kg >= 0.0);
        CHECK(chunk.soil_kg >= 0.0);
        // the sum is the one ase-gis added (GisQrySlntCalcSystem), the view adds nothing: it matches both halves
        CHECK(chunk.sum_kg == doctest::Approx(chunk.hyd_kg + chunk.soil_kg).epsilon(1e-5));
        for (std::size_t j = i + 1u; j < salt.size(); ++j) {
            CHECK(salt[j].object_id != chunk.object_id);  // one record per chunk
        }
    }
    // The measuring point of the I-4 balance: every changed read writes its line, so the LAST salt line of the log
    // carries the chunk count of the view held now. It is read from the log file, never from the queue: the first
    // salt read lands in the first frames, and the log case before this one drains the queue with it; a salt that
    // does not move after that writes no second line (usecase:100364, the log of the one game host). ase-log
    // colours words of the line by their shape (colorize_log_line), so the whole log is read without its colour
    // before the line is searched: the search and the count then see the text the host printed.
    const std::string log_text = without_colour(ase::fileio::read_text(ASE_ADP_GODOT_TEST_LOG));
    const std::string::size_type last = log_text.rfind("salt chunks ");
    REQUIRE(last != std::string::npos);
    const std::string salt_line = log_text.substr(last, log_text.find('\n', last) - last);
    const std::string expected = "salt chunks " + std::to_string(salt.size()) + " hyd_kg=";
    CAPTURE(salt_line);
    CHECK(salt_line.compare(0u, expected.size(), expected) == 0);
}

TEST_CASE("beside the game host the self-test refuses and leaves the game host untouched") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const std::string table = ase::fileio::read_text(ASE_ADP_GODOT_TEST_SELFTEST);
    REQUIRE(!table.empty());
    std::vector<std::string> report;
    const VivariumSelfTestResult result = resources.self_test(vivarium_config(env.bundle), table, report);
    CHECK(result.errors == 1u);
    CHECK(result.cases == 0u);
    CHECK(resources.running());
    CHECK(test::laid_patch_count(resources) == 4u);
}

TEST_CASE("clear_all ends the game host once, is idempotent and leaves no host behind") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const uint64_t templates = resources.template_generation();
    const uint64_t salt = resources.salt_generation();
    resources.clear_all();
    resources.clear_all();
    CHECK(!resources.has_host());
    CHECK(!resources.running());
    CHECK(resources.unit_count() == 0u);
    CHECK(resources.patch_count() == 0u);
    CHECK(!resources.get_clock().known);
    // the templates of the old host go with it (usecase:101011 tessellate the organ templates), and the view
    // sees a new generation
    CHECK(resources.get_template_corners().empty());
    CHECK(resources.get_template_triangles().empty());
    CHECK(resources.template_generation() > templates);
    // the salt of the old host goes with it, and the view sees a new generation (H.9, I-4)
    CHECK(resources.get_salt().empty());
    CHECK(resources.salt_generation() > salt);
    CHECK(resources.advance(0.25) == ase::kernel::HostStatusInvalidState);
    CHECK(resources.note("after the host") == ase::kernel::HostStatusInvalidState);
}

}  // namespace ase::adp::godot
