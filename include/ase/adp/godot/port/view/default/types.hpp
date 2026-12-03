#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the tile and sway values of an organ without a tile or sway record
 * @description The values the organ view lays an organ out with when its port names no record for it: the tiling of
 *              an internode without a tile record and the sway of an organ without a sway record
 *              (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11), repeated here because the adapter reads the ports and never
 *              links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/view/types.hpp carried four purposes and reached more than a hundred own
 *              units of the avt build through godot_host_organ_view_instance.hpp (header ratchet, operator decision
 *              2026-11-21, A1839). These two values are read by the organ view and the mesh and tube builders only,
 *              never by a unit that only holds an instance.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-03
 * @modified    2026-12-03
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

constexpr double GODOT_TILE_NONE = 1.0;                       // tiling of an internode without a tile record: the scale of the material itself
constexpr double GODOT_SWAY_NONE = 0.0;                       // every sway value of an organ without a sway record: it stands still

}  // namespace ase::adp::godot
