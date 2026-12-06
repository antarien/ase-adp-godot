#pragma once

/**
 * ASE GODOT ADAPTER - HOST START GROUND
 *
 * @file        godot_host_start_ground.hpp
 * @brief       The measured square of terrain the view draws as the ground of the scene
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              centre, edge, sample step and relief heights of the ground square, read by the start configuration and
 *              by the units of the HUD that show the ground.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-05
 * @modified    2026-12-05
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/**
 * The measured square of terrain the view draws as the ground of the scene (PLAN_ASE_VIVARIUM_PHASE_03_
 * ASSETS 03.8): one lay request on the ground port of ase-pl-ptg (PtgHostGrndSystem), which orders the
 * samples at ase-terrain.
 */
struct VivariumGroundSpec {
    double x = 0.0;       // centre of the square, world metres east
    double z = 0.0;       // centre of the square, world metres north
    double half_m = 0.0;  // half edge of the square, metres
    double step_m = 0.0;  // distance of two samples, metres
    double height_scale_m = 0.0;  // height amplitude of the relief, metres: one shape request on the elevation port (TER_GEN_HGT_SCL)
    double base_height_m = 0.0;   // ground level of the relief above NN0, metres: the same request (TER_GEN_BAS_HGT)
    double sand_max_m = 0.0;      // highest height still sand above NN0, metres: the same request (TER_GEN_SND_MAX, B1052)
    double grass_max_m = 0.0;     // highest height still grass above NN0, metres: the same request (TER_GEN_GRS_MAX)
    double dirt_max_m = 0.0;      // highest height still dirt above NN0, rock above it, metres: the same request (TER_GEN_DRT_MAX)
};

}  // namespace ase::adp::godot
