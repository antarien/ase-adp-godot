/**
 * ASE GODOT ADAPTER - THE FIXED RING GRID OF THE GROUND SKIN
 *
 * @file        godot_grnd_clip_grid.cpp
 * @brief       GodotGrndClipGrid - one fixed grid per drawing level, a full square at level 0 and a ring around it above
 * @description A vertex is laid for every lattice node a drawn cell uses, row by row from the south-west; a node
 *              strictly inside the hole is laid for no cell and gets no vertex. The node numbers are whole numbers far
 *              below 2^24, so a float carries them exactly and the shader computes the same world place for a node of
 *              this grid as for the same node anywhere else (T.7b point 4c). See godot_grnd_clip_grid.hpp
 *              (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 2).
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

#include <ase/adp/godot/ground/godot_grnd_clip_grid.hpp>

// The marks and widths of the grid
#include <ase/adp/godot/ground_raster/types.hpp>

#include <cstdint>
#include <limits>

namespace ase::adp::godot {

bool GodotGrndClipGrid::build(uint32_t level, uint32_t cells_per_chunk, uint32_t reach, uint32_t hole_reach) {
    positions_.clear();
    custom_.clear();
    indices_.clear();
    cells_side_ = 0u;
    cells_ = 0u;
    const uint64_t side = (static_cast<uint64_t>(reach) * GODOT_GRND_RST_WINDOW_SIDES + 1u) * cells_per_chunk;
    const uint64_t lattice = (side + 1u) * (side + 1u);
    if (side == 0u || lattice > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) {
        return false;
    }
    uint64_t hole_first = 0u;
    uint64_t hole_end = 0u;
    if (hole_reach != GODOT_GRND_CLIP_HOLE_NONE) {
        if (hole_reach >= reach) {
            return false;
        }
        hole_first = static_cast<uint64_t>(reach - hole_reach) * cells_per_chunk;
        hole_end = hole_first + (static_cast<uint64_t>(hole_reach) * GODOT_GRND_RST_WINDOW_SIDES + 1u) * cells_per_chunk;
    }
    const auto cells = static_cast<uint32_t>(side);
    const auto nodes = cells + 1u;
    std::vector<uint32_t> vertex_of(static_cast<size_t>(lattice), GODOT_GRND_CLIP_NODE_NONE);
    const auto vertex = [&](uint32_t east, uint32_t north) {
        uint32_t& slot = vertex_of[static_cast<size_t>(north) * nodes + east];
        if (slot == GODOT_GRND_CLIP_NODE_NONE) {
            slot = static_cast<uint32_t>(positions_.size() / GODOT_GRND_CLIP_POSITION_FLOATS);
            positions_.push_back(static_cast<float>(east));
            positions_.push_back(0.0f);
            positions_.push_back(static_cast<float>(north));
            custom_.push_back(static_cast<float>(east));
            custom_.push_back(static_cast<float>(north));
            custom_.push_back(static_cast<float>(level));
            custom_.push_back(0.0f);
        }
        return static_cast<int32_t>(slot);
    };
    for (uint32_t row = 0u; row < cells; ++row) {
        for (uint32_t column = 0u; column < cells; ++column) {
            const bool open = column >= hole_first && column < hole_end && row >= hole_first && row < hole_end;
            if (open) {
                continue;
            }
            const int32_t sw = vertex(column, row);
            const int32_t se = vertex(column + 1u, row);
            const int32_t ne = vertex(column + 1u, row + 1u);
            const int32_t nw = vertex(column, row + 1u);
            indices_.insert(indices_.end(), {sw, se, ne, sw, ne, nw});
            ++cells_;
        }
    }
    cells_side_ = cells;
    return true;
}

const std::vector<float>& GodotGrndClipGrid::get_positions() const {
    return positions_;
}

const std::vector<float>& GodotGrndClipGrid::get_custom() const {
    return custom_;
}

const std::vector<int32_t>& GodotGrndClipGrid::get_indices() const {
    return indices_;
}

uint32_t GodotGrndClipGrid::get_cells_side() const {
    return cells_side_;
}

uint32_t GodotGrndClipGrid::get_cells() const {
    return cells_;
}

double GodotGrndClipGrid::get_origin(int32_t centre_chunk, uint32_t reach, double chunk_m) {
    return static_cast<double>(static_cast<int64_t>(centre_chunk) - static_cast<int64_t>(reach)) * chunk_m;
}

}  // namespace ase::adp::godot
