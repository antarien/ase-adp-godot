#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the material band keys of the shape request on the elevation port
 * @description A shape request on the elevation port (GodotHostResourceManager::shape) carries the relief of the
 *              whole ground and, with it, the three material bands of the place (B1052): the heights where sand
 *              gives way to grass, grass to dirt and dirt to rock. ase-pl-ptg reads the same keys
 *              (PTG_HOST_KEY_SAND_MAX, _GRASS_MAX, _DIRT_MAX) and writes them as TER_GEN_SND_MAX, _GRS_MAX and
 *              _DRT_MAX; ase-terrain classifies every height by them and ase-render-data mixes the ground colour
 *              from them.
 *
 *              WHY A TYPES HEADER OF ITS OWN: a constant goes into the narrowest header its readers include (header
 *              ratchet, operator decision 2026-11-21); port/types.hpp is read by more than a hundred units of the
 *              client and takes no line. These three names are read by the shape request alone.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * ECS TYPES COMPLIANCE
 *
 * [ ] All constants defined (no magic numbers in code)
 * [ ] Every constant has inline comment (English, explains purpose)
 * [ ] NO enum class (only constexpr uint8_t for enumeration values)
 * [ ] Type aliases defined
 * [ ] InvalidEntityId = UINT32_MAX defined (if needed)
 * [ ] Abbreviations documented
 * [ ] NO structs (structs belong in Components)
 */

namespace ase::adp::godot {

/**
 * ABBREVIATIONS: band = the span of heights one material covers; its ceiling is the highest height still that
 * material, metres above NN0.
 */
constexpr const char* GODOT_KEY_SAND_MAX = "sand_max_m";    // shape request: highest height still sand above NN0, metres (TER_GEN_SND_MAX)
constexpr const char* GODOT_KEY_GRASS_MAX = "grass_max_m";  // shape request: highest height still grass above NN0, metres (TER_GEN_GRS_MAX)
constexpr const char* GODOT_KEY_DIRT_MAX = "dirt_max_m";    // shape request: highest height still dirt above NN0, rock above it, metres (TER_GEN_DRT_MAX)

}  // namespace ase::adp::godot
