#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth collector of the sub-headers that hold the values the organ view lays an organ out with
 * @description Declares no constant itself. The width of one instance record (port/view/instance/types.hpp), the tile
 *              and sway values of an organ without a tile or sway record (port/view/default/types.hpp) and the key of
 *              the bark share on a segment record (port/view/bark/types.hpp), repeated in the adapter because it reads
 *              the ports and never links the plugin.
 *
 *              WHY A COLLECTOR: this header carried four purposes and reached more than a hundred own units of the avt
 *              build through godot_host_organ_view_instance.hpp (header ratchet, operator decision 2026-11-21, A1839);
 *              it is cut by purpose into sub-headers and stays a pure collector of them. A unit includes the
 *              sub-header of the purpose it reads, never this collector; a new value goes to the sub-header of its
 *              purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.02.00002 [refine]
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

#include <ase/adp/godot/port/view/bark/types.hpp>
#include <ase/adp/godot/port/view/default/types.hpp>
#include <ase/adp/godot/port/view/instance/types.hpp>
