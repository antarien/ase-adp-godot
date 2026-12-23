/**
 * ASE GODOT ADAPTER - HOW FAR THE GROUND SKIN IS LAID
 *
 * @file        godot_grnd_rst_laid.cpp
 * @brief       ground_laid_share - the share of the ground around the figure whose tiles the window store holds
 * @description The windows follow the chunk of the figure, so the share names the ground drawn around it, see
 *              godot_grnd_rst_laid.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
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

#include <ase/adp/godot/ground/godot_grnd_rst_laid.hpp>

#include <ase/kernel/kernel_host_raster_tile.hpp>

#include <cstdint>

namespace ase::adp::godot {

double ground_laid_share(const GodotGrndRstResourceManager& store) {
    uint32_t asked = 0u;
    uint32_t laid = 0u;
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        const uint32_t layers = store.get_window(level) * store.get_window(level);
        asked += layers;
        for (uint32_t layer = 0u; layer < layers; ++layer) {
            laid += store.get_heights(level, layer) != nullptr ? 1u : 0u;
        }
    }
    return asked == 0u ? 0.0 : static_cast<double>(laid) / static_cast<double>(asked);
}

}  // namespace ase::adp::godot
