#pragma once

/**
 * ASE ADAPTER TESTS - THE POUR BEFORE THE FIRST BIRCH JUMP
 *
 * @file        test_godot_acceptance_birch_pour.hpp
 * @design      DSGN_066
 * @brief       birch_pour: waits for the soil record of the first patch, pours on it and waits for the rise
 * @description AC-AVT-ADP-GODOT-0015. birch_stage_windows (test_godot_acceptance_birch.hpp) waters the birch seed
 *              once before its first jump; this header carries that stage. The soil water of a patch comes on a port
 *              of its own (FLORA_HOST_PORT_SOIL), later than the patch record, so the base of the pour waits until
 *              the patch reads a measured soil water and field capacity. Then it pours and runs frames until the soil
 *              rose by half of the water that fits. It returns what it measured, so the start line of the scenario
 *              names the wait for the soil record, the base, the capacity and the room of the pour.
 *              It holds no number of its own: every value it returns is measured on the host or handed in.
 *
 *              ONE TARGET, ONE SOURCE (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp includes the
 *              scenario header, and the scenario header includes this one.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101635 - show the plant stage
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-17
 * @modified    2026-12-24
 * @version     00.00.01.00002 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

namespace ase::adp::godot::test {

/**
 * The breath after every host call of a wait, in microseconds. The host ticks on its own thread, so a call that finds
 * no newer state only takes a core: the draft run of 2026-12-24 made 70866982 calls in the 4.30 s of the pour wait.
 * One breath is 1/333 of the physics step of 1/30 s a call hands on, so the host never runs short of time to tick.
 */
constexpr int64_t BIRCH_BREATH_US = 100;

/** One host call of a wait: hands on one physics step, counts it, then leaves the core for one breath. */
inline bool birch_frame(GodotHostResourceManager& host, double frame_s, uint64_t& frames) {
    const bool taken = host.advance(frame_s) == ase::kernel::HostStatusOk;
    ++frames;
    std::this_thread::sleep_for(std::chrono::microseconds(BIRCH_BREATH_US));
    return taken;
}

/** What the pour stage measured; refused names why it stopped, and stays empty when the pour stood. */
struct BirchPour {
    const char* refused = nullptr;
    std::string stood;  // what stood at place 0 when the soil wait stopped; empty on every other way
    double soil_s = 0.0;
    double soil_before_mm = 0.0;
    double capacity_mm = 0.0;
    double fits_mm = 0.0;
    double pour_s = 0.0;
    // Many steps or slow ones: the game seconds of ase-time the wait for the rise covered. The calls beside it are the
    // frames filed to the host's thread, no steps: a call files its frame, returns and breathes (birch_frame), so their
    // count over the seconds of the wait says whether the wait left the core to the host.
    uint64_t pour_calls = 0u;
    double pour_game_s = 0.0;
};

/**
 * The pour reached ase-hydro once the soil water of this patch rose by at least half of the water that fits above
 * what it held before (as the host tests wait it: 25 mm poured, more than 20 mm risen). Any rise would do for rain
 * and groundwater, and the run of 2026-12-11 22:07 took such a rise for the pour: the seed lay dry (pour 0 mm) and
 * never germinated. A patch already at its capacity counts once it stands there with the pour filed.
 */
inline bool birch_poured(GodotHostResourceManager& host, uint32_t patch_id, const BirchPour& pour) {
    const VivariumPatchView* stand = host.get_patch_at(0u);
    if (stand == nullptr || stand->object_id != patch_id || !std::isfinite(stand->soil_mm)) {
        return false;
    }
    if (!(pour.fits_mm > 0.0)) {
        return stand->soil_rel >= 1.0;
    }
    return stand->soil_mm > pour.soil_before_mm + 0.5 * pour.fits_mm;
}

/**
 * THE SOIL OF THE POURED PATCH BEFORE THE POUR: irrigate only queues the pour for the host's thread. Until the soil
 * record of the patch stands, soil_mm and capacity_mm read unmeasured, and a base taken then has no room (run of
 * 2026-12-17 02:14: the patch stood at patch_s 0.00, the base read no capacity, the room fell to 0, the wait asked
 * for a full soil while ase-hydro held 50.08 of 76 mm, and pour_s reached wall_s). The soil holds no more than its
 * field capacity: a patch that stood near it rises only by the room it had (run of 2026-12-15 19:42: 39.79 of 52 mm
 * held, the 50 mm pour raised it 12.2 mm, the wait for 25 mm spent all of wall_s).
 */
inline BirchPour birch_pour(GodotHostResourceManager& host, uint32_t patch_id, double water_mm,
                            const std::function<bool()>& settle, const std::function<bool()>& in_time,
                            const std::function<double()>& since_load_s,
                            const std::function<uint64_t()>& frames_run) {
    BirchPour pour;
    auto soil_measured = [&]() {
        const VivariumPatchView* stand = host.get_patch_at(0u);
        return stand != nullptr && stand->object_id == patch_id && std::isfinite(stand->soil_mm) &&
               std::isfinite(stand->capacity_mm);
    };
    while (!soil_measured() && in_time()) {
        if (!settle()) {
            pour.refused = "a frame failed while the soil record of the first patch was awaited";
            return pour;
        }
    }
    if (!soil_measured()) {
        /* THE STOP NAMES WHAT STOOD AT PLACE 0 (register B3845, 0015): the run of 2026-12-17 03:21 filed soil
         * records from 03:21:53 on and still stopped here without a word on which of the three conditions failed:
         * another patch at place 0 than the one the wait took, a soil record not read for it, or a record without
         * its field capacity. */
        const VivariumPatchView* stand = host.get_patch_at(0u);
        pour.refused = "no soil record of the first patch stood within wall_s";
        pour.stood = "awaited patch " + std::to_string(patch_id) + ", place 0 holds " +
                     (stand == nullptr ? std::string("no patch")
                                       : "patch " + std::to_string(stand->object_id) + " soil_mm " +
                                             std::to_string(stand->soil_mm) + " capacity_mm " +
                                             std::to_string(stand->capacity_mm)) +
                     " at " + std::to_string(since_load_s()) + " s after the load";
        return pour;
    }
    pour.soil_s = since_load_s();
    pour.soil_before_mm = host.get_patch_at(0u)->soil_mm;
    pour.capacity_mm = host.get_patch_at(0u)->capacity_mm;
    if (host.irrigate(patch_id, water_mm) != ase::kernel::HostStatusOk) {
        pour.refused = "the host refused the pour";
        return pour;
    }
    const double room_mm = pour.capacity_mm - pour.soil_before_mm;
    pour.fits_mm = room_mm < water_mm ? room_mm : water_mm;
    const uint64_t frames_before = frames_run();
    const double game_before_s = host.get_clock().elapsed_s;
    // The pour goes in before the clock may jump: frames run until the soil of the poured patch rose
    while (!birch_poured(host, patch_id, pour) && in_time()) {
        if (!settle()) {
            pour.refused = "a frame failed while the pour was awaited";
            return pour;
        }
    }
    pour.pour_s = since_load_s();
    pour.pour_calls = frames_run() - frames_before;
    pour.pour_game_s = host.get_clock().elapsed_s - game_before_s;
    return pour;
}

}  // namespace ase::adp::godot::test
