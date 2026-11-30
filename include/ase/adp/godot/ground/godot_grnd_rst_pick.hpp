#pragma once

/**
 * ASE GODOT ADAPTER - WHERE A RAY OF THE CAMERA MEETS THE GROUND SKIN
 *
 * @file        godot_grnd_rst_pick.hpp
 * @brief       pick_raster - the first place a ray meets the ground, on the heights of the window store
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5. Picking reads the height of the ground from the bytes the
 *              window store holds for the skin texture (GodotGrndRstResourceManager::get_height), never from a mesh
 *              and never from a cloud of samples: the place a tap meets is the place the shader draws. The ray walks
 *              from its origin with a step of the finest knot spacing near the eye, growing with the distance by
 *              GODOT_GRND_PICK_STEP_SHARE, and the step in which it passes from above the ground to below it is
 *              halved GODOT_GRND_PICK_REFINE times. A place no level holds, or whose cell is open (a mouth of a
 *              tunnel), carries no ground and breaks the walk until ground stands again. The unit carries no Godot
 *              type, so the tests hold it without an engine.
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

#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

namespace ase::adp::godot {

/** A ray in world metres: its origin, its direction (any length above zero) and how far it reaches. */
struct GodotGrndRstRay {
    double origin_x = 0.0;
    double origin_y = 0.0;
    double origin_z = 0.0;
    double toward_x = 0.0;
    double toward_y = 0.0;
    double toward_z = 0.0;
    double reach_m = 0.0;  // metres along the ray beyond which no ground is sought (the far plane of the camera)
};

/** The place a ray met the ground and how far along the ray it lies. */
struct GodotGrndRstHit {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double along_m = 0.0;
};

/**
 * The first place `ray` passes from above the ground skin to below it, within its reach. False while the store holds
 * no chunk edge or no level with a cell, when the ray has no direction or reach, and when it meets no ground.
 */
bool pick_raster(const GodotGrndRstResourceManager& store, const GodotGrndRstRay& ray, GodotGrndRstHit& hit);

}  // namespace ase::adp::godot
