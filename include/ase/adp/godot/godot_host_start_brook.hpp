#pragma once

/**
 * ASE GODOT ADAPTER - HOST START BROOK
 *
 * @file        godot_host_start_brook.hpp
 * @brief       One brook of the start configuration the game host lays through the brook port
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              bed, depth, base flow and catchment of one brook of the start file.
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
 * One brook of the start configuration: one lay request on the brook port of ase-pl-flora, which has
 * ase-terrain carve its bed and registers its water with ase-hydro.
 */
struct VivariumBrookSpec {
    double x = 0.0;             // start of the bed, world metres east
    double z = 0.0;             // start of the bed, world metres north
    double end_x = 0.0;         // end of the bed, world metres east
    double end_z = 0.0;         // end of the bed, world metres north
    double half_m = 0.0;        // half width of the bed, metres
    double depth_m = 0.0;       // depth of the bed below the ground, metres
    double base_m3_s = 0.0;     // base flow without rain, m3/s; ase-hydro holds its bounds
    double catchment_m2 = 0.0;  // area whose rain runs into the brook, m2
};

}  // namespace ase::adp::godot
