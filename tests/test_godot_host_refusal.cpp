/**
 * ASE ADAPTER TESTS - GODOT HOST REFUSALS AND SELF-TEST
 *
 * @file        test_godot_host_refusal.cpp
 * @design      DSGN_021
 * @brief       Pins what GodotHostResourceManager refuses before a game host exists, and the self-test on its own test host
 * @description PLAN_ASE_VIVARIUM_PHASE_01_INTEG L8 and PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3, against the
 *              real bundle (test_godot_host_support.hpp) and without a game host: the bundle index and
 *              its refusals, a missing bundle and every incomplete configuration named by its step, a
 *              port the set does not offer, the words of the start configuration, a stage without a unit,
 *              a self-test that cannot run and the self-test of the client's table. No Godot in this
 *              process, and no game host - the one game host of a run is test_godot_host.cpp's.
 *
 *              THE SELF-TEST (PLAN 02.3) runs the client's table config/vivarium_selftest.toml here on
 *              Linux - the same table, the same runner and the same set the device runs - ONCE, on the one
 *              test host the plan gives it before a game host exists. A wrong expected value and a run no
 *              action checks ride along in that one run as its positive control: the runner must count
 *              exactly these two.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-10-18
 * @modified    2026-12-05
 * @version     00.00.22.00028 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>
#include <ase/adp/godot/godot_salt_records.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/adp/godot/port/organ/word/types.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>
#include <ase/fileio/text_writer.hpp>
#include <ase/kernel/kernel_host_port.hpp>
#include <ase/utils/strops.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace ase::adp::godot {

using test::add_figure_ports;
using test::any_line_carries;
using test::take_log_lines;
using test::vivarium_config;

namespace {

// A stage beside the real bundle that carries the index `index` and every staged manifest - the
// libraries and the data stay in the real bundle, which library_dir and files_dir name.
std::string stage_with_index(const std::string& bundle, const std::string& suffix, const std::string& index) {
    const std::string stage = bundle + suffix;
    REQUIRE(ase::fileio::create_directories(stage));
    REQUIRE(ase::fileio::write_text(ase::fileio::path_join(stage, GODOT_BUNDLE_INDEX), index));
    VivariumBundleInfo info;
    REQUIRE(GodotHostResourceManager::parse_index(
        ase::fileio::read_text(ase::fileio::path_join(bundle, GODOT_BUNDLE_INDEX)), info));
    for (const VivariumBundleUnit& unit : info.units) {
        REQUIRE(ase::fileio::write_text(ase::fileio::path_join(stage, unit.manifest),
                                        ase::fileio::read_text(ase::fileio::path_join(bundle, unit.manifest))));
    }
    return stage;
}

// The real index without the line of `unit`.
std::string index_without(const std::string& bundle, const std::string& unit) {
    const std::string index = ase::fileio::read_text(ase::fileio::path_join(bundle, GODOT_BUNDLE_INDEX));
    const std::string prefix = std::string(GODOT_BUNDLE_KEY_UNIT) + GODOT_BUNDLE_SEPARATOR + unit + " ";
    std::string out;
    std::string::size_type start = 0u;
    while (start < index.size()) {
        const std::string::size_type end = index.find('\n', start);
        const std::string line = index.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (line.compare(0u, prefix.size(), prefix) != 0) {
            out += line + "\n";
        }
        start = end == std::string::npos ? index.size() : end + 1u;
    }
    return out;
}

// Scenario headers of a table: `[[case]]` at the start of a line - the FORM comment of the table
// names the same word inside a comment.
uint32_t scenarios_of(const std::string& table) {
    uint32_t scenarios = 0u;
    for (std::string::size_type at = table.find("[[case]]"); at != std::string::npos;
         at = table.find("[[case]]", at + 1u)) {
        if (at == 0u || table[at - 1u] == '\n') {
            scenarios += 1u;
        }
    }
    return scenarios;
}

}  // anonymous namespace

TEST_CASE("the bundle index parses into units, data root and data, and refuses what it does not understand") {
    VivariumBundleInfo info;
    REQUIRE(GodotHostResourceManager::parse_index("# head\ndata_root = data\n"
                                                  "unit = ase-hub libase_hub.so ase-hub.module.toml 00.02.10.00010 4 ab\n"
                                                  "data = modules/ase-hub/data/hub_agg.json\n",
                                                  info));
    CHECK(info.data_root == "data");
    REQUIRE(info.units.size() == 1u);
    CHECK(info.units[0].unit == "ase-hub");
    CHECK(info.units[0].library == "libase_hub.so");
    CHECK(info.units[0].manifest == "ase-hub.module.toml");
    CHECK(info.units[0].version == "00.02.10.00010");
    CHECK(info.units[0].api_version == "4");
    REQUIRE(info.data.size() == 1u);
    CHECK(info.data[0] == "modules/ase-hub/data/hub_agg.json");

    // Never half read: each refusal leaves nothing behind.
    CHECK(!GodotHostResourceManager::parse_index("data_root = data\nunit = ase-hub libase_hub.so\n", info));
    CHECK(info.units.empty());
    CHECK(!GodotHostResourceManager::parse_index("data_root = data\nlibrary = libase_pl_vegetation.so\n", info));
    CHECK(!GodotHostResourceManager::parse_index("unit = a b c d e f\n", info));
    CHECK(!GodotHostResourceManager::parse_index("data_root = data\n", info));
}

TEST_CASE("a missing bundle and an incomplete configuration are named by their step, and nothing starts") {
    std::string bundle(ASE_ADP_GODOT_TEST_BUNDLE);
    std::string nowhere_dir("/nonexistent/avt-bundle");
    GodotHostResourceManager resources;
    VivariumStartConfig nowhere = vivarium_config(bundle);
    nowhere.read_stage_user = &nowhere_dir;
    CHECK(resources.boot(nowhere) == ase::kernel::HostStatusNotFound);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_BUNDLE);
    CHECK(!resources.running());

    // Refused before a host exists: no real port, no stage reader, a relative files directory.
    VivariumStartConfig no_real = vivarium_config(bundle);
    no_real.real_port.clear();
    CHECK(resources.boot(no_real) == ase::kernel::HostStatusInvalidArgument);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);
    CHECK(!resources.has_host());

    VivariumStartConfig no_reader = vivarium_config(bundle);
    no_reader.read_stage = nullptr;
    CHECK(resources.boot(no_reader) == ase::kernel::HostStatusInvalidArgument);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);
    CHECK(!resources.has_host());

    VivariumStartConfig relative = vivarium_config(bundle);
    relative.files_dir = "bundle";
    CHECK(resources.boot(relative) == ase::kernel::HostStatusInvalidArgument);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);

    // Patches the game host could not lay are refused before a host exists: none at all, a place
    // named twice, a ground the view has no word for, a patch without a species.
    VivariumStartConfig no_patch = vivarium_config(bundle);
    no_patch.patches.clear();
    CHECK(resources.boot(no_patch) == ase::kernel::HostStatusInvalidArgument);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);
    CHECK(!resources.has_host());
    VivariumStartConfig twice = vivarium_config(bundle);
    twice.patches[1].place = twice.patches[0].place;
    CHECK(resources.boot(twice) == ase::kernel::HostStatusInvalidArgument);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);
    VivariumStartConfig no_ground = vivarium_config(bundle);
    no_ground.patches[0].soil = GODOT_SOIL_COUNT;
    CHECK(resources.boot(no_ground) == ase::kernel::HostStatusInvalidArgument);
    VivariumStartConfig no_species = vivarium_config(bundle);
    no_species.patches[0].species.clear();
    CHECK(resources.boot(no_species) == ase::kernel::HostStatusInvalidArgument);

    // An unnamed port is refused before a host exists, never at the port step of a host that loaded
    // the whole set for nothing: an organ port, the ground, the sky, the seeds, the tiling, the sway, the templates,
    // the level port and its operation, the stab port (the flatten port, T.29), the elevation port and its
    // operation, the date port, the stars port, the forecast port, the knot port, the stem port, the condition port,
    // the stage port (usecase:101635, D2455), the bend port, the tint port, the atlas port (TREEGEN T.6), the
    // soil port (usecase:101340), the template tangent port (TREEGEN T.6) and the operation of the stab at a corner
    // (usecase:5939, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29).
    // Every record of the set points at the same operation names (VivariumStartConfig::ops); the three that clear an
    // operation get names of their own first, so the cleared name stays missing in that record alone.
    std::vector<VivariumStartConfig> unnamed(28u, vivarium_config(bundle));
    for (const uint32_t own : {9u, 14u, 27u}) {
        unnamed[own].ops = std::make_shared<VivariumStartOps>(*unnamed[own].ops);
    }
    unnamed[0].organ_ports[GODOT_ORGAN_ROOT].clear();
    unnamed[1].terrain_port.clear();
    unnamed[2].ground_cell_port.clear();
    unnamed[3].sky_port.clear();
    unnamed[4].seed_port.clear();
    unnamed[5].tile_port.clear();
    unnamed[6].template_corner_port.clear();
    unnamed[7].template_triangle_port.clear();
    unnamed[8].level_port.clear();
    unnamed[9].ops->op_level.clear();
    unnamed[10].flatten_port.clear();
    unnamed[11].sway_port.clear();
    unnamed[12].stream_port.clear();
    unnamed[13].elevation_port.clear();
    unnamed[14].ops->op_shape.clear();
    unnamed[15].date_port.clear();
    unnamed[16].stars_port.clear();
    unnamed[17].forecast_port.clear();
    unnamed[18].knot_port.clear();
    unnamed[19].stem_port.clear();
    unnamed[20].cond_port.clear();
    unnamed[21].stage_port.clear();
    unnamed[22].bend_port.clear();
    unnamed[23].tint_port.clear();
    unnamed[24].atlas_port.clear();
    unnamed[25].soil_port.clear();
    unnamed[26].template_tangent_port.clear();
    unnamed[27].ops->op_vertex.clear();
    for (const VivariumStartConfig& config : unnamed) {
        CHECK(resources.boot(config) == ase::kernel::HostStatusInvalidArgument);
        CHECK(std::string(resources.failure_step()) == GODOT_STEP_CONFIG);
        CHECK(!resources.has_host());
    }

    // A port the set does not offer is found after the load and before the start.
    std::vector<VivariumStartConfig> unoffered(24u, vivarium_config(bundle));
    unoffered[0].clock_port = "flora.clock.v9";
    unoffered[1].organ_ports[GODOT_ORGAN_LEAF] = "flora.organ.leaf.v9";
    unoffered[2].sky_port = "sky.scene.v9";
    unoffered[3].seed_port = "flora.seed.v9";
    unoffered[4].tile_port = "flora.tile.v9";
    unoffered[5].template_corner_port = "flora.template.corner.v9";
    unoffered[6].template_triangle_port = "flora.template.triangle.v9";
    unoffered[7].level_port = "flora.level.v9";
    unoffered[8].flatten_port = "ptg.flatten.v9";
    unoffered[9].sway_port = "flora.sway.v9";
    unoffered[10].stream_port = "flora.stream.v9";
    unoffered[11].elevation_port = "ptg.elevation.v9";
    unoffered[12].date_port = "flora.date.v9";
    unoffered[13].stars_port = "sky.stars.v9";
    unoffered[14].forecast_port = "flora.forecast.v9";
    unoffered[15].knot_port = "flora.mesh.knot.v9";
    unoffered[16].stem_port = "flora.stem.v9";
    unoffered[17].cond_port = "flora.cond.v9";
    unoffered[18].stage_port = "flora.stage.v9";
    unoffered[19].bend_port = "flora.bend.v9";
    unoffered[20].tint_port = "flora.tint.v9";
    unoffered[21].atlas_port = "flora.atlas.v9";
    unoffered[22].soil_port = "flora.soil.v9";
    unoffered[23].template_tangent_port = "flora.template.tangent.v9";
    for (const VivariumStartConfig& config : unoffered) {
        CHECK(resources.boot(config) == ase::kernel::HostStatusNotFound);
        CHECK(std::string(resources.failure_step()) == GODOT_STEP_PORT);
        CHECK(!resources.running());
    }
}

TEST_CASE("the words of the start configuration map onto one code each, and an unknown word onto none") {
    CHECK(GodotHostResourceManager::soil_code(GODOT_SOIL_WORD_MEADOW) == GODOT_SOIL_MEADOW);
    CHECK(GodotHostResourceManager::soil_code(GODOT_SOIL_WORD_FOREST) == GODOT_SOIL_FOREST);
    CHECK(GodotHostResourceManager::soil_code("sand") == GODOT_CODE_UNKNOWN);
    CHECK(std::string(GodotHostResourceManager::organ_word(GODOT_ORGAN_SEGMENT)) == GODOT_ORGAN_WORD_SEGMENT);
    CHECK(std::string(GodotHostResourceManager::organ_word(GODOT_ORGAN_ROOT)) == GODOT_ORGAN_WORD_ROOT);
    CHECK(std::string(GodotHostResourceManager::organ_word(GODOT_ORGAN_COUNT)).empty());
    // The species travels as the catalog id the units key it with; the facade computes it, the
    // adapter never: measured against entt::hashed_string, FNV-1a over the id text.
    CHECK(ase::kernel::KernelEmbeddedHost::name_id(nullptr) == 0u);
    CHECK(ase::kernel::KernelEmbeddedHost::name_id("") == 2166136261u);
    CHECK(ase::kernel::KernelEmbeddedHost::name_id("a") == 3826002220u);
}

TEST_CASE("L8: a bundle without one unit fails at load_units, loudly and without a simulation") {
    std::string bundle(ASE_ADP_GODOT_TEST_BUNDLE);
    // ase-plant left out of the index: ase-pl-flora requires it, the strict load refuses the set.
    std::string stage = stage_with_index(bundle, "-without-plant", index_without(bundle, "ase-plant"));
    VivariumStartConfig config = vivarium_config(bundle);
    config.read_stage_user = &stage;
    // THE FIRST HOST OF THIS PROCESS OPENS THE LOG FILE OF THE TARGET: KernelEmbeddedHost sets the process
    // logger up only when no logger stands (owns_logger in kernel_embedded_host.cpp, ARCH_ASE_LOG 18.5 L1), so
    // a later host's log_file never reaches it. Run 1129b1039b wrote no ase-adp-godot-refusal-test.log at all,
    // because this host booted without one and the self-test host below named it too late. The file is
    // removed here, before it opens, never while the logger holds it.
    (void)ase::utils::fs::remove(ASE_ADP_GODOT_TEST_LOG);
    config.log_file = ASE_ADP_GODOT_TEST_LOG;

    GodotHostResourceManager resources;
    CHECK(resources.boot(config) == ase::kernel::HostStatusNotFound);
    CHECK(std::string(resources.failure_step()) == GODOT_STEP_LOAD);
    CHECK(resources.failure_status() == ase::kernel::HostStatusNotFound);

    // No stand-in simulation: no patch, no unit, no tick, no water.
    CHECK(!resources.running());
    CHECK(resources.patch_count() == 0u);
    CHECK(resources.unit_count() == 0u);
    CHECK(resources.advance(0.25) == ase::kernel::HostStatusInvalidState);
    CHECK(resources.irrigate(0u, 0.0) == ase::kernel::HostStatusInvalidState);

    // The stopped host is kept, so its log carries the cause.
    CHECK(resources.has_host());
    std::vector<std::string> lines;
    CHECK(take_log_lines(lines) > 0u);
    CHECK(any_line_carries(lines, std::string("failed at ") + GODOT_STEP_LOAD));
}

TEST_CASE("a self-test that cannot run is never a self-test without errors, and starts nothing") {
    std::string bundle(ASE_ADP_GODOT_TEST_BUNDLE);
    GodotHostResourceManager resources;
    std::vector<std::string> report;

    // A table that is no TOML: one error, no scenario.
    VivariumSelfTestResult result = resources.self_test(vivarium_config(bundle), "case = [[[", report);
    CHECK(result.errors == 1u);
    CHECK(result.cases == 0u);

    // A table without cases: one error, no scenario.
    result = resources.self_test(vivarium_config(bundle), "tolerance = 0.0001\nframe_seconds = 0.25\nruns = []\n",
                                 report);
    CHECK(result.errors == 1u);
    CHECK(result.cases == 0u);

    // A stage without ase-plant: the one test host fails at load_units, no scenario counts as run.
    const std::string table = ase::fileio::read_text(ASE_ADP_GODOT_TEST_SELFTEST);
    REQUIRE(!table.empty());
    std::string stage = stage_with_index(bundle, "-selftest-without-plant", index_without(bundle, "ase-plant"));
    VivariumStartConfig config = vivarium_config(bundle);
    config.read_stage_user = &stage;
    report.clear();
    result = resources.self_test(config, table, report);
    CHECK(result.cases == 0u);
    CHECK(result.errors > 0u);
    for (const std::string& line : report) {
        CHECK_MESSAGE((line.find(std::string("step=") + GODOT_STEP_LOAD) != std::string::npos ||
                       line.find("selftest run=") == 0u || line.find("selftest end") == 0u),
                      line);
    }
    CHECK(!resources.has_host());
}

TEST_CASE("the self-test runs the table on its one test host and counts exactly its positive control") {
    std::string bundle(ASE_ADP_GODOT_TEST_BUNDLE);
    const std::string real = ase::fileio::read_text(ASE_ADP_GODOT_TEST_SELFTEST);
    REQUIRE(!real.empty());
    // THE POSITIVE CONTROL RIDES IN THE SAME RUN: a run the table claims but no action checks,
    // and one more scenario whose expected value is wrong - the start capacity is 100 mm.
    std::string table = real;
    const std::string runs = "\nruns = [";
    const std::string::size_type at = table.find(runs);
    REQUIRE(at != std::string::npos);
    table.insert(at + runs.size(), "\"nowhere\", ");
    table += "\n[[case]]\n\n[[case.do]]\ncheck = \"start\"\n"
             "expect = { place = 0, key = \"capacity_mm\", op = \"eq\", value = 99.0 }\n";

    // The one test host of the self-test writes its lines to the log file of this target, as every host of
    // test_godot_host_support.hpp does: a failed check is read against what the modules logged in that run.
    // The file was opened by the first host of the process (case L8); removing it here would cut the open log.
    VivariumStartConfig config = vivarium_config(bundle);
    config.log_file = ASE_ADP_GODOT_TEST_LOG;
    // The table spawns the figure of the seat (action figure), as the start configuration of the app names its
    // ports: ase-terrain streams the ground only around it, and without ground no patch gets its soil record.
    add_figure_ports(config);

    GodotHostResourceManager resources;
    std::vector<std::string> report;
    const VivariumSelfTestResult result = resources.self_test(config, table, report);
    // Every scenario ran to its end - a failed comparison ends none - and exactly the two planted
    // errors were counted: one wrong value hides no other check.
    CHECK(result.cases == scenarios_of(real) + 1u);
    CHECK(result.checks > 0u);
    CHECK(result.errors == 2u);
    uint32_t wrong_value = 0u;
    uint32_t unchecked_run = 0u;
    for (const std::string& line : report) {
        if (line.find("result=FAILED") == std::string::npos) {
            continue;
        }
        const bool value = line.find("check=start ") != std::string::npos &&
                           line.find("key=capacity_mm") != std::string::npos &&
                           line.find("expected=eq 99") != std::string::npos;
        const bool run = line.find("selftest run=nowhere ") == 0u;
        wrong_value += value ? 1u : 0u;
        unchecked_run += run ? 1u : 0u;
        CHECK_MESSAGE((value || run), line);
    }
    CHECK(wrong_value == 1u);
    CHECK(unchecked_run == 1u);
    REQUIRE(!report.empty());
    CHECK(report.back().find("selftest end") == 0u);
    CHECK(report.back().find("ase-pl-flora@") != std::string::npos);

    // The test host is gone: the manager leaves as it came, ready for the game host.
    CHECK(!resources.has_host());
    CHECK(resources.get_bundle().units.empty());
}

TEST_CASE("the PSS of this process is read from smaps_rollup, or reported as not read") {
    GodotHostResourceManager resources;
    uint64_t pss = 0u;
    if (resources.read_pss_kib(pss)) {
        CHECK(pss > 0u);  // a running test process occupies memory
    } else {
        CHECK(pss == 0u);  // no rollup on this kernel: no value, and no invented one
    }
}

TEST_CASE("H.9 I-4: a salt record without its chunk, off the grid or with a value no finite number is refused") {
    // one chunk as HydrogeologyHostSlntExptSystem files it on hydrogeology.salt.v1, the keys of HYG_HOST_KEY_*
    constexpr uint64_t SALT_CHUNK_ID = 7u;
    ase::kernel::KernelHostRecord record;
    record.object_id = SALT_CHUNK_ID;
    const auto put = [&record](const char* key, double value) {
        ase::kernel::KernelHostValue& slot = record.values[record.value_count++];
        ase::utils::str_copy(slot.key, ase::kernel::HostKeyBytes, key);
        slot.value = value;
    };
    put("chunk_x", 3.0);
    put("chunk_y", 0.0);
    put("chunk_z", -2.0);
    put("salt_hyd_kg", 3.5);
    put("salt_soil_kg", 1.25);
    put("salt_kg", 4.75);
    VivariumSaltView view;
    REQUIRE(salt_view_of(record, view));  // positive control: the whole record reads
    CHECK(view.object_id == SALT_CHUNK_ID);
    CHECK(view.chunk_x == doctest::Approx(3.0));
    CHECK(view.chunk_z == doctest::Approx(-2.0));
    CHECK(view.hyd_kg == doctest::Approx(3.5));
    CHECK(view.soil_kg == doctest::Approx(1.25));
    CHECK(view.sum_kg == doctest::Approx(4.75));

    // without chunk_x the record names no chunk: read_salt refuses it as "salt without its chunk"
    ase::kernel::KernelHostRecord headless = record;
    headless.values[0u].key[0u] = '\0';
    CHECK_FALSE(salt_view_of(headless, view));

    // a chunk between two grid places is no chunk the world has
    ase::kernel::KernelHostRecord off_grid = record;
    off_grid.values[2u].value = -2.5;
    CHECK_FALSE(salt_view_of(off_grid, view));

    // each of the three salt values, once not finite, breaks the record
    for (uint32_t slot = 3u; slot < record.value_count; ++slot) {
        ase::kernel::KernelHostRecord broken = record;
        broken.values[slot].value = std::numeric_limits<double>::quiet_NaN();
        CAPTURE(slot);
        CHECK_FALSE(salt_view_of(broken, view));
        broken.values[slot].value = std::numeric_limits<double>::infinity();
        CHECK_FALSE(salt_view_of(broken, view));
    }

    // a record without the sum is short of one half the port promised
    ase::kernel::KernelHostRecord short_record = record;
    short_record.value_count -= 1u;
    CHECK_FALSE(salt_view_of(short_record, view));
}

}  // namespace ase::adp::godot
