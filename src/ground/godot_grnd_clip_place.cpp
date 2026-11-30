/**
 * ASE GODOT ADAPTER - THE PLACE OF EVERY DRAWING LEVEL OF THE GROUND SKIN IN THE FRAME
 *
 * @file        godot_grnd_clip_place.cpp
 * @brief       clip_place_of - the window, origin, cells and coarser neighbour of one level, read off the window store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. The window of a level is 2 x reach + 1 chunks around
 *              the centre the view set, so its south-west chunk is the centre less the reach; the cells per chunk are
 *              the side of its tiles less one. A level blends into the next coarser one only when that level holds
 *              tiles and its cells divide the cells of this one; otherwise it reads its own heights as the coarse
 *              ones and the shader leaves the blend off.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_clip_place.hpp>

#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

#include <cstdint>

namespace ase::adp::godot {

bool clip_place_of(const GodotGrndRstResourceManager& store, uint32_t level, int32_t centre_x, int32_t centre_z,
                   GodotGrndClipPlace& out) {
    out = GodotGrndClipPlace{};
    const uint32_t window = store.get_window(level);
    const uint32_t side = store.get_side(level);
    if (window == 0u || side < GODOT_GRND_RST_CELL_NODES_MIN) {
        return false;
    }
    // the window is 2 x reach + 1 chunks around the centre (lay_level), so its south-west chunk is centre - reach
    const uint32_t reach = (window - 1u) / GODOT_GRND_RST_WINDOW_SIDES;
    out.cells = static_cast<int32_t>(side - 1u);
    out.window = static_cast<int32_t>(window);
    out.first_x = centre_x - static_cast<int32_t>(reach);
    out.first_z = centre_z - static_cast<int32_t>(reach);
    out.reach = reach;
    // until a coarser level holds tiles the ring reads its own heights as the coarse ones and does not blend
    out.coarse = level;
    out.coarse_cells = out.cells;
    out.coarse_window = out.window;
    out.coarse_first_x = out.first_x;
    out.coarse_first_z = out.first_z;
    const uint32_t coarser = level + 1u;
    if (coarser >= ase::kernel::HostRasterLevelsMax) {
        return true;
    }
    const uint32_t coarse_window = store.get_window(coarser);
    const uint32_t coarse_side = store.get_side(coarser);
    if (coarse_window == 0u || coarse_side < GODOT_GRND_RST_CELL_NODES_MIN) {
        return true;
    }
    const uint32_t coarse_cells = coarse_side - 1u;
    const uint32_t cells = side - 1u;
    if (coarse_cells > cells || cells % coarse_cells != 0u) {
        return true;  // a coarser node would fall between two nodes of this level: the edges could not meet
    }
    const uint32_t coarse_reach = (coarse_window - 1u) / GODOT_GRND_RST_WINDOW_SIDES;
    out.coarse = coarser;
    out.coarse_cells = static_cast<int32_t>(coarse_cells);
    out.coarse_window = static_cast<int32_t>(coarse_window);
    out.coarse_first_x = centre_x - static_cast<int32_t>(coarse_reach);
    out.coarse_first_z = centre_z - static_cast<int32_t>(coarse_reach);
    out.ratio = static_cast<int32_t>(cells / coarse_cells);
    out.morph = 1;
    return true;
}

}  // namespace ase::adp::godot
