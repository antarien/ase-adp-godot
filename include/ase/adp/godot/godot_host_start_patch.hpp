#pragma once

/**
 * ASE GODOT ADAPTER - HOST START PATCH
 *
 * @file        godot_host_start_patch.hpp
 * @brief       One patch of the start configuration the game host lays through ase-pl-flora
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              place, species, seed, soil and square of one patch, read by the start configuration and by the units
 *              that draw or sow a patch.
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
#include <string>

namespace ase::adp::godot {

/**
 * One patch of the start configuration (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS, section on patch and species): the
 * game host asks ase-pl-flora for it with one lay request on the scene port after its start.
 */
struct VivariumPatchSpec {
    uint32_t    place = 0;     // where the view draws it; every place stands once
    std::string species;       // catalog id of the species sown on it (modules/ase-plant/data/plant_species.json)
    uint32_t    seed = 0;      // seed of the plant: the same seed grows the same plant
    uint8_t     soil = 0;      // GODOT_SOIL_* ground the view draws
    double      x = 0.0;       // centre of the patch, world metres east; ase-terrain levels the ground there
    double      z = 0.0;       // centre of the patch, world metres north
    double      half_m = 0.0;  // half edge of the patch square, metres; the levelled disc has this radius
    double      capacity_mm = 0.0;  // field capacity of its soil, mm; ase-pl-flora files it at ase-hydro
    double      gravity_rel = 0.0;  // gravity of the patch relative to g; ase-pl-flora files it at ase-physics
    double      age_days = 0.0;     // Startstand: game days since germination at the world start, 0 for a seed; ase-plant derives the stage from it (usecase:100390)
};

}  // namespace ase::adp::godot
