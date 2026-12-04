/**
 * ASE ADAPTER TESTS - GODOT HOST PATCHES LAID AS THE SCENE PORT DRAINS
 *
 * @file        test_godot_host_patchqueue.cpp
 * @design      DSGN_016
 * @brief       Pins that a start configuration with more patches than the scene port queues boots and lays every patch
 * @description B1298: the measure run sows the V9 stand (10000 stems, godot_vivarium_node.cpp sow_stand) into the start
 *              patches, and the scene port of ase-pl-flora queues HostRequestsMax requests until its Reception run
 *              takes them (kernel_host_port_registry.cpp submit). GodotHostResourceManager::lay_patches files what
 *              the queue takes at the boot and the rest after each tick, as the port drains. The case adds twice the
 *              queue and four more patches beside the four beds of the bundle: the boot answers Ok, and within the
 *              bound every added patch stands on its place, none refused, none dropped.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-30
 * @modified    2026-11-30
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/kernel/kernel_types_port.hpp>

#include <cstdint>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::environment;

namespace {

constexpr uint32_t kStandFirstPlace = 100000u;  // far above the beds and the drawn plants ase-pl-flora sows around them
constexpr uint32_t kStandFirstSeed = 7000u;     // one seed per stem, as sow_stand counts them
constexpr uint32_t kStandCount = 2u * ase::kernel::HostRequestsMax + 4u;  // more than the scene port queues at once
constexpr double kStandSpacingM = 4.0;          // one stem per 4 m along the row, so no two patches overlap
constexpr double kStandOriginX = 400.0;         // the row lies clear of the four beds of the bundle
constexpr double kStandOriginZ = 400.0;
constexpr uint32_t kBoundFrames = 256u;         // frames the case waits for the last stem at most

// The stand: stems of the species, soil and water of the first bed, each on a place, a seed and a spot of its own.
void sow_row(VivariumStartConfig& config) {
    const VivariumPatchSpec first = config.patches.front();
    for (uint32_t stem = 0u; stem < kStandCount; ++stem) {
        VivariumPatchSpec patch = first;
        patch.place = kStandFirstPlace + stem;
        patch.seed = kStandFirstSeed + stem;
        patch.x = kStandOriginX + kStandSpacingM * static_cast<double>(stem);
        patch.z = kStandOriginZ;
        config.patches.push_back(patch);
    }
}

uint32_t stand_laid(const GodotHostResourceManager& resources) {
    uint32_t laid = 0u;
    for (uint32_t stem = 0u; stem < kStandCount; ++stem) {
        const VivariumPatchView* patch = resources.get_patch_at(kStandFirstPlace + stem);
        if (patch != nullptr && patch->place == kStandFirstPlace + stem) {
            ++laid;
        }
    }
    return laid;
}

// The pin of B1298: the boot with the stand, then the ticks until every stem stands on its place.
void lay_stand_as_port_drains() {
    // RED-WHEN lay_patches submits every patch at the boot: the 33rd request meets a full queue, the boot answers
    // HostStatusCapacity at GODOT_STEP_LAY and the REQUIRE below fails.
    AdapterEnvironment& env = environment(sow_row);
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // RED-WHEN the pending stems are never filed after a tick: the count stops at the queue and never reaches the stand.
    for (uint32_t frame = 0u; frame < kBoundFrames && stand_laid(resources) < kStandCount; ++frame) {
        advance_frames(resources, 1u);
    }
    CHECK(stand_laid(resources) == kStandCount);
}

}  // namespace

TEST_CASE("B1298: a stand larger than the scene queue boots and every stem is laid as the port drains") {
    lay_stand_as_port_drains();
}

}  // namespace ase::adp::godot
