#pragma once

/**
 * ASE GODOT ADAPTER - THE PORTS THE WATER WAS LAID FROM
 *
 * @file        godot_vivarium_water_marks.hpp
 * @brief       The generations of the three ports the water of the scene was last laid from
 * @description The water of the care view is laid by fill_plant_water (godot_plant_brook.hpp) out of three ports:
 *              the brooks ase-hydro measures (water.stream.v1), the pits it fills (hydrogeology.pit.v1, D2506) and
 *              the current cells with what their water carries (water.current.v1 joined with water.quality.v1, the
 *              hue ase-signature files per cell). Each port moves its generation in the resource manager only when
 *              a record changed; the view lays the water anew when one of the three moved or the ground under it
 *              did, never once per frame (godot_vivarium_scene.cpp), and the start screen counts the brooks as built
 *              once the stream generation is the one laid (godot_vivarium_clock.cpp).
 *
 *              It stands apart from the view because it is one responsibility with its own life: written in the one
 *              pass that lays the water, read by that pass and by the count of the built scene parts. The view
 *              holds one of it.
 *
 *              THE STANDING WATERS READ NO GROUND, THE ICE DOES (register F1528). Lakes lie at the top face of their
 *              box and the sea at NN0; only the ice cap is laid over the ground of its chunk. The view laid all three
 *              anew on every move of the ground raster, and every dig moves it, so 34 lines of the window run of
 *              2026-12-02 11:55 named the same 3 lakes without ice. water_kinds_due lays them on their own ports and on
 *              a moved ground only while ice stands; ground_moves counts the moves since the start, so the line names
 *              them and the moves between two lines are their difference.
 *
 *              THE SKIN UNDER THE WATER MOVES ONLY UNDER ITS BOXES (register F1665). The revision of the raster store
 *              moves with every listed tile of every level (GodotGrndRstResourceManager::list_layer), and the view
 *              laid the brook ground, the brook water and the line "scene water cells" anew on each of them: 29 lines
 *              of the same window run, most with the same cells, brook and table. water_ground_due takes the new lay
 *              only when a port that places a box moved or the skin under the boxes differs from the held one; a store
 *              change that left it as it was is counted in ground_still, which the line names.
 *
 *              NO GODOT TYPE: plain values only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-23
 * @register    F1528, F1665
 * @modified    2026-12-03
 * @version     00.00.31.00033 [core]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_geometry.hpp>

#include <cstdint>
#include <utility>

namespace ase::adp::godot {

/**
 * The generation of each water port the scene's water was last laid from; 0 before the first lay. The last three
 * belong to the standing and frozen waters of H.13 (fill_plant_water_kinds, godot_plant_water_kinds.hpp), laid in a
 * pass of their own beside the brook water.
 */
struct VivariumWaterMarks {
    uint64_t streams = 0;   // stream generation the brook water was last laid from (usecase:100399 carry brook water)
    uint64_t pits = 0;      // pit generation the water of the pits was last laid from (D2506, hydrogeology.pit.v1)
    uint64_t currents = 0;  // current generation the hue of the brook water was last laid from (water.quality.v1, curr_hue_deg)
    uint64_t lakes = 0;     // lake generation the lake and pond surfaces were last laid from (H.13, water.lake.v1)
    uint64_t seas = 0;      // sea generation the sea plane was last laid from (H.13, water.sea.v1)
    uint64_t glaciers = 0;  // glacier generation the ice caps were last laid from (H.13, water.glacier.v1)
    uint64_t ground_moves = 0;  // moves of the ground under the water since the start, named in the line of the standing waters
    uint64_t ground_still = 0;  // raster store changes that left the skin under the water as held, named in the line of the brook water (F1665)
};

/**
 * Whether the skin under the water is taken from the lay just made (F1665): a port that places a box moved, or the
 * lay differs from the held skin in a vertex, a normal, a uv, an index or a colour. Then the lay becomes the held
 * skin and true is returned; otherwise the held skin stays, the change of the store is counted in
 * `marks.ground_still` and false is returned.
 */
inline bool water_ground_due(VivariumWaterMarks& marks, bool ports_moved, PlantMeshArrays& laid, PlantMeshArrays& held) {
    const bool same = laid.positions == held.positions && laid.normals == held.normals && laid.uvs == held.uvs &&
                      laid.indices == held.indices && laid.colors == held.colors;
    if (!ports_moved && same) {
        marks.ground_still += 1u;
        return false;
    }
    held = std::move(laid);
    return true;
}

/**
 * Whether the standing and frozen waters are laid anew: one of their three ports moved, or the ground under the water
 * moved while ice stands on it. Every move of the ground is counted in `marks.ground_moves`, laid or not (F1528).
 */
inline bool water_kinds_due(VivariumWaterMarks& marks, bool ground_moved, bool ice_stands, uint64_t lakes,
                            uint64_t seas, uint64_t glaciers) {
    marks.ground_moves += ground_moved ? 1u : 0u;
    return (ground_moved && ice_stands) || lakes != marks.lakes || seas != marks.seas || glaciers != marks.glaciers;
}

}  // namespace ase::adp::godot
