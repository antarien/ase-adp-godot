#pragma once

/**
 * ASE GODOT ADAPTER - PLANT ORIGIN MOVE
 *
 * @file        godot_plant_origin_move.hpp
 * @brief       origin_moves - what one new placement of the stem bases changed, counted, with the last one whole
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG and register F1461: VivariumView::follow_scene wrote one line per stem
 *              base on every placement that moved one (`scene stem base body=... ground_y=...`); in the run of
 *              2026-12-01 21:38 the two stem feet fell from 38.590 to 41.561 while their ground was not loaded and
 *              wrote 90 lines. The cause is mended in ase-physics (PhysicsGrndHoldWaitTag); the line is folded here:
 *              one line per placement with the count of moved stem bases, the population and the last one whole,
 *              its height now and before. Its own header, because godot_plant_geometry.hpp is read by more than a
 *              hundred units and takes no new line; only the scene and the host tests read this one.
 *
 *              NO GODOT TYPE: plain numbers in and out, so the host tests check it without a Godot process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @register    F1461
 * @created     2026-12-02
 * @modified    2026-12-02
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_geometry.hpp>

#include <cstdint>
#include <unordered_map>

namespace ase::adp::godot {

/** What one new placement of the stem bases changed against the last one: how many moved, the last one whole. */
struct PlantOriginMove {
    uint32_t moved = 0u;    // stem bases placed for the first time or at another place than before
    uint32_t body = 0u;     // object id of the last moved one
    float    y = 0.0f;      // its height now, metres
    float    was_y = 0.0f;  // its height before, metres; NaN for one placed for the first time
};

/**
 * The stem bases of `now` that stand elsewhere than in `before` or not in it at all, counted, with the last of them
 * whole. Exact equality, as the scene judges a placement (same_origins). The scene writes one line per placement
 * from it, never one per stem base (register F1461).
 *
 * @param now    the stem bases of this placement, keyed by patch object id (plant_origins)
 * @param before the stem bases the scene stood last
 * @return the count of moved stem bases and the last of them; moved == 0 when none moved
 */
PlantOriginMove origin_moves(const std::unordered_map<uint32_t, PlantOrigin>& now,
                             const std::unordered_map<uint32_t, PlantOrigin>& before);

}  // namespace ase::adp::godot
