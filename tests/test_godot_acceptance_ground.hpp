#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIO OF THE LAID GROUND
 *
 * @file        test_godot_acceptance_ground.hpp
 * @brief       ground_laid_whole: the ground counts as laid with the last tile of every window, judged on the store
 * @description AC-AVT-ADP-GODOT-0024. The scenario lays the windows of two drawing levels into the tile store of the
 *              ground skin and hands it their tiles one after another, the finest level first, with the tiles of
 *              test_godot_grnd_rst_tiles.hpp. wrong is 1 wherever the share of laid ground names the ground whole
 *              before the last tile, or not whole after it.
 *
 *              Every number comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace, and the measure fails on it instead of running on a default. test_godot_acceptance.cpp
 *              includes this header and names the scenario in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_world.hpp"
#include "test_godot_grnd_rst_tiles.hpp"

#include <ase/adp/godot/ground/godot_grnd_rst_laid.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/**
 * One sample before the first tile and one after each: 0 while the share of laid ground is 1 exactly when no tile
 * lacks. `first_tile` 1 (the counter probe) reads the ground as laid from the first tile of the finest level on.
 */
inline world_acc::Trace ground_laid_whole(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    for (const std::string name : {"reach", "first_tile"}) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float asked = world_acc::param_of(params, "reach");
    const bool first_tile = world_acc::param_of(params, "first_tile") >= 0.5f;
    if (asked < 0.0f) {
        return trace;
    }
    trace.dt = 1.0f;  // one sample per tile
    const auto reach = static_cast<int32_t>(asked);
    GodotGrndRstResourceManager skin;
    (void)skin.set_centre(0, 0);
    uint32_t lacking = 0u;
    for (int32_t level = 0; level < 2; ++level) {
        const int32_t side = 2 * (reach + level) + 1;
        if (!skin.lay_level(static_cast<uint32_t>(level), static_cast<uint32_t>(reach + level))) {
            return world_acc::Trace{};
        }
        lacking += static_cast<uint32_t>(side * side);
    }
    const auto judge = [&trace, &skin, &lacking, first_tile]() {
        const bool laid = first_tile ? skin.holds_tiles(0u) : ground_laid_share(skin) >= 1.0;
        world_acc::record(trace, "wrong", laid == (lacking == 0u) ? 0.0f : 1.0f);
    };
    judge();
    for (int32_t level = 0; level < 2; ++level) {
        const int32_t edge = reach + level;
        for (int32_t x = -edge; x <= edge; ++x) {
            for (int32_t z = -edge; z <= edge; ++z) {
                (void)test_tiles::store(
                    skin, test_tiles::make_tile(static_cast<uint32_t>(level), x, z, test_tiles::kSmallSide, 0.0f));
                --lacking;
                judge();
            }
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
