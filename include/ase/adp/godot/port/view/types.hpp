#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the bark key, the defaults of an organ without tile or sway record and the instance width
 * @description The four values the organ view lays every organ out with: the key of the bark share on a segment
 *              record, the tiling of an internode without a tile record, the sway of an organ without a sway record
 *              and the values of one instance record (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11 step 2), repeated here
 *              because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. godot_host_organ_view.hpp reaches more than a hundred
 *              units itself and reads only these four; they stand apart so the organ record keys reach only their
 *              readers. This header takes no new line: a new value of the organ view goes to port/record/types.hpp.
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

#include <cstdint>

namespace ase::adp::godot {

constexpr const char* GODOT_KEY_BARK = "bark";                // segment record only: share of the stem-base bark at the middle of the internode, 0 white to 1 base bark (usecase:100395)
constexpr double GODOT_TILE_NONE = 1.0;                       // tiling of an internode without a tile record: the scale of the material itself
constexpr double GODOT_SWAY_NONE = 0.0;                       // every sway value of an organ without a sway record: it stands still
constexpr uint32_t GODOT_INSTANCE_VALUES = 12u;               // values of one instance record: three rows of basis and origin

}  // namespace ase::adp::godot
