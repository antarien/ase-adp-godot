#pragma once

/**
 * ASE GODOT ADAPTER - HOST START STOCK
 *
 * @file        godot_host_start_stock.hpp
 * @brief       One piece of the start stock of the figure's bag
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              item key and fresh mass of one food piece the figure of the seat carries from its first stand.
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

#include <string>

namespace ase::adp::godot {

/**
 * One piece of the start stock of the figure's bag (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8, usecase:5378 - regulate
 * basic needs): once the figure of the seat stands, one stock request on survival.stock.v1, which ase-pl-survival files
 * as HUB_EQP_FOOD_REQ; ase-equipment lays the piece into the pouch and ase-entropy spoils it.
 */
struct VivariumStockSpec {
    std::string item;   // item_art.json key of the food; the request carries its hash as the kind
    double      kg = 0.0;  // fresh mass of the piece, kg
};

}  // namespace ase::adp::godot
