#pragma once

/**
 * ASE GODOT ADAPTER - THE FIXED RING GRID OF THE GROUND SKIN
 *
 * @file        godot_grnd_clip_grid.hpp
 * @brief       GodotGrndClipGrid - one fixed grid per drawing level, a full square at level 0 and a ring around it above
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 2. Every drawing level of the ground skin is drawn on one
 *              grid laid once at the start: the cells of its window of (2 x reach + 1) chunks per side, each chunk
 *              cells_per_chunk cells wide. Level 0 is the full square; every coarser level is a ring that leaves open
 *              the window of the next finer level, so the levels meet edge on edge. A vertex carries no height and no
 *              world place: VERTEX and CUSTOM0 carry the whole node number east and north inside the window and the
 *              level, and the shader lays the world place (node x spacing + origin of the window) and reads the height
 *              from the texture of the level. A figure that changes its chunk moves only the origin, by whole chunks,
 *              so by whole nodes of every level; the grid is never built again. Every cell is split along its
 *              south-west to north-east diagonal, the triangles sw, se, ne and sw, ne, nw, as the cells of ase-render-data
 *              and GodotGrndRstResourceManager::get_height. The grid carries no Godot type.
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

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The vertices and triangles of one drawing level, laid once. */
class GodotGrndClipGrid {
public:
    /**
     * Lay the grid of `level`: (2 x reach + 1) x cells_per_chunk cells per side, without the cells of the window of
     * `hole_reach` chunks around the centre (GODOT_GRND_CLIP_HOLE_NONE: no hole). False, and the grid empty, for a
     * level without cells, a hole as wide as the window or wider, or a vertex count beyond 32-bit indices.
     */
    bool build(uint32_t level, uint32_t cells_per_chunk, uint32_t reach, uint32_t hole_reach);

    /** VERTEX per vertex: node east, 0, node north; GODOT_GRND_CLIP_POSITION_FLOATS floats each. */
    [[nodiscard]] const std::vector<float>& get_positions() const;

    /** CUSTOM0 per vertex: node east, node north, level, 0; GODOT_GRND_CLIP_CUSTOM_FLOATS floats each. */
    [[nodiscard]] const std::vector<float>& get_custom() const;

    /** The triangles, GODOT_GRND_CLIP_CELL_INDICES indices per cell. */
    [[nodiscard]] const std::vector<int32_t>& get_indices() const;

    /** The cells per side of the window, 0 before a build. */
    [[nodiscard]] uint32_t get_cells_side() const;

    /** The cells the grid draws. */
    [[nodiscard]] uint32_t get_cells() const;

    /**
     * The west (or south) edge of the window in metres for the chunk coordinate of the centre: the origin the
     * shader adds to node x spacing. `chunk_m` is the edge of one chunk.
     */
    [[nodiscard]] static double get_origin(int32_t centre_chunk, uint32_t reach, double chunk_m);

private:
    std::vector<float> positions_;   // VERTEX of every vertex
    std::vector<float> custom_;      // CUSTOM0 of every vertex
    std::vector<int32_t> indices_;   // the triangles of every cell
    uint32_t cells_side_ = 0u;       // cells per side of the window
    uint32_t cells_ = 0u;            // cells drawn
};

}  // namespace ase::adp::godot
