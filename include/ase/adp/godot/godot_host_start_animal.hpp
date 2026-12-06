#pragma once

/**
 * ASE GODOT ADAPTER - HOST START ANIMAL
 *
 * @file        godot_host_start_animal.hpp
 * @brief       One wild animal of the start configuration the game host lays through ase-pl-fauna
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              species, seed and place of one animal of the start file.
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

#include <cstdint>

namespace ase::adp::godot {

/**
 * One wild animal of the start configuration (usecase:100932 - spawn a wild creature, PLAN_ASE_VIVARIUM_PHASE_11_TERR
 * P.3, A-12): the game host lays it through the spawn port of ase-pl-fauna, which files the spawn row for
 * ase-creature; the species, the seed and the place are data of the start file, the plugin checks them.
 */
struct VivariumAnimalSpec {
    uint32_t species = 0;  // taxon id of the species node ase-creature rolls the individual from (HUB_SPEC_ENTR_ID)
    uint32_t seed = 0;     // seed of the rolls of the individual: the same species and seed give the same animal
    double   x = 0.0;      // world place, metres east
    double   z = 0.0;      // world place, metres north
};

}  // namespace ase::adp::godot
