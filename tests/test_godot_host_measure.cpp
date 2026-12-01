/**
 * ASE ADAPTER TESTS - GODOT HOST MEASURE OF THE ENTITY POOLS
 *
 * @file        test_godot_host_measure.cpp
 * @design      DSGN_016
 * @brief       Pins the pools line of the measured run against the real bundle: its begin and its end count every storage
 *              of the registry alike
 * @description Register B1227: the line `measure pools` of a run with --avt-measure named storages_begin=2048 against
 *              storages_end=6294 (run 1130zn) and read the difference as growth, while the begin was the census capped
 *              at HostStorageCensusMax and the end the full total. pool_census (godot_cycle_measure.cpp) now keeps one
 *              row per storage also past the facade. This case takes the census of the begin (measure_begin) and the
 *              census of the line (measure_pools_note) with no tick between them: both read the same registry, so both
 *              counts are one number and no storage grew.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle. The case reads only the
 *              census of the registry and never a patch, an organ or a state a case before it left.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @register    B1227
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_cycle_measure.hpp>
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::environment;
using test::vivarium_config;

namespace {

// The value of one `key=value` field of a measure line, empty when the line does not carry the key.
std::string line_field(const std::string& line, const std::string& key) {
    const std::size_t at = line.find(" " + key + "=");
    if (at == std::string::npos) {
        return std::string();
    }
    const std::size_t from = at + key.size() + 2u;
    return line.substr(from, line.find(' ', from) - from);
}

}  // namespace

TEST_CASE("B1227: the pools line counts every storage alike at its begin and its end") {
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
    REQUIRE(measure.pools_read);

    // No tick between the census of the begin and the census of the line: both read the same registry.
    std::string line;
    REQUIRE(resources.measure_pools_note(measure, "measure ", line));
    CAPTURE(line);
    const std::string storages_begin = line_field(line, "storages_begin");
    const std::string storages_end = line_field(line, "storages_end");
    REQUIRE(!storages_begin.empty());
    REQUIRE(!storages_end.empty());
    // RED-WHEN: the begin counts only the rows the census facade names (capped at HostStorageCensusMax) while the end
    // counts the full total, so the line reports growth no tick made (run 1130zn: 2048 against 6294).
    CHECK(storages_begin == storages_end);
    // RED-WHEN: a storage the facade left unnamed at the begin is read as a storage that grew from nothing.
    CHECK(line_field(line, "grown") == "0");
}

}  // namespace ase::adp::godot
