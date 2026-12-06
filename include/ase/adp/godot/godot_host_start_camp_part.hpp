#pragma once

/**
 * ASE GODOT ADAPTER - HOST START CAMP PART
 *
 * @file        godot_host_start_camp_part.hpp
 * @brief       One part of the camp fire of the start configuration, one rigid body of ase-physics
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              role, variant, place, turn and fall speed of one stone, log, stick or tinder of the camp.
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
 * One part of the camp fire (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.3, usecase:5436 - kindle fire): a stone of the
 * ring, a log, a stick or the tinder, each one rigid body of ase-physics. role names the export in
 * vivarium_assets.json and variant its node; mass, make and hull come from that node's extras, never from here.
 */
struct VivariumCampPartSpec {
    std::string role;           // role of the asset list whose export holds the part (camp.stone, camp.log, ...)
    uint32_t    variant = 0;    // node of the export, the suffix of its make (camp_stone.<variant>)
    double      east = 0.0;     // metres east of the stem foot of the patch of camp.place
    double      north = 0.0;    // metres north of that stem foot
    double      drop = 0.0;     // height of the centre of mass the part is laid at, metres above that stem foot
    double      tx = 0.0;       // turn the part is laid in, rotation vector in radians, east component
    double      ty = 0.0;       // turn the part is laid in, up component
    double      tz = 0.0;       // turn the part is laid in, north component
    double      fall = 0.0;     // fall speed of the part in still air, m/s
    bool        fuel = false;   // the part burns: ase-pl-ingle gives it a fire cell of ase-fire
};

}  // namespace ase::adp::godot
