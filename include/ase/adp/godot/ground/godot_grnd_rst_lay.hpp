#pragma once

/**
 * ASE GODOT ADAPTER - THE GROUND OF THE SKIN UNDER THE WATER, FROM THE WINDOW STORE
 *
 * @file        godot_grnd_rst_lay.hpp
 * @brief       lay_raster_ground - the nodes of the skin tiles inside a set of boxes as a ground mesh without a Godot type
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 4 and T.7a point 3. The water of the brooks and pits
 *              (build_water_table), the ice of the glaciers (water_kinds_glacier_cap) and the line of the brook sign
 *              (build_water_line) lie on the ground the skin draws. They read it here, from the bytes the window
 *              store holds for the skin texture, as the arrays build_ground laid: one vertex per node, per cell the
 *              triangles (sw, se, ne) and (sw, ne, nw). So the skin samples can leave the sample port (R015) and the
 *              mesh of the samples is no longer the ground of the water.
 *
 *              ONLY WHERE A READER NEEDS IT: a box per bed, wet pit and glacier chunk; the store answers per chunk
 *              from the finest level that holds its tile, the level the skin draws there. A node is one height of
 *              that tile, never sampled anew; its normal is the two signed bytes of the tile, read as the shader
 *              reads them; its texture coordinates are its world metres east and north. A cell whose south-west node
 *              marks it open (a mouth, T.19 point 5) lays no triangles. The sight line of ground/types.hpp
 *              (GroundTops, usecase:101650 - show the river water) is another purpose and keeps its own header.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-11-30
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_glacier_view.hpp>
#include <ase/adp/godot/godot_host_pit_view.hpp>
#include <ase/adp/godot/godot_host_stream_view.hpp>
#include <ase/adp/godot/godot_plant_geometry.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** A rectangle of world metres whose ground a reader needs; west at or below east, south at or below north. */
struct GodotGrndRstBox {
    double west = 0.0;
    double south = 0.0;
    double east = 0.0;
    double north = 0.0;
};

/**
 * Appends to `out` the ground of every box of `boxes`: per chunk the box touches, the nodes of the finest level that
 * holds its tile from the cell holding the box's west and south edge to the cell holding its east and north edge (a
 * box of no extent takes the one cell that holds its point, a box that ends on a chunk edge nothing of the chunk
 * beyond it), and the two triangles of every closed cell among them.
 * A chunk no level holds lays nothing; two boxes over the same cells lay them twice. Nothing is laid before the store
 * carries a chunk edge.
 *
 * @return the cells laid
 */
uint32_t lay_raster_ground(const GodotGrndRstResourceManager& store, const std::vector<GodotGrndRstBox>& boxes,
                           PlantMeshArrays& out);

/**
 * The boxes of the ground under the water: per stream its bed, half its width plus GODOT_WATER_SWING_SHARE of it
 * beside the line between its ends (the reach of build_water_table); per pit that holds water (a finite depth above
 * zero) the point of its centre, so its cell; per glacier with a place its chunk. A stream, pit or glacier without a
 * place lays no box.
 */
std::vector<GodotGrndRstBox> water_ground_boxes(const std::vector<VivariumStreamView>& streams,
                                                const std::vector<VivariumPitView>& pits,
                                                const std::vector<VivariumGlacierView>& glaciers);

}  // namespace ase::adp::godot
