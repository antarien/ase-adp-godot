#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth collector of the sub-headers that hold the organ classes, the words of their ports and the read cadence of the organ rows
 * @description Declares no constant itself. The organ classes and the classes the view draws
 *              (port/organ/class/types.hpp), the words that name the organ and instance ports
 *              (port/organ/word/types.hpp) and the schedule the organ rows change in with the reads after a run
 *              (port/organ/read/types.hpp), repeated in the adapter because it reads the ports and never links the
 *              plugin (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3 and 03.11 step 2).
 *
 *              WHY A COLLECTOR: this header carried three purposes and reached more than a hundred own units of the
 *              avt build through godot_host_resource_manager_class.hpp and godot_host_start_config.hpp (header
 *              ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into sub-headers and stays a pure
 *              collector of them. A unit includes the sub-header of the purpose it reads, never this collector; a new
 *              value goes to the sub-header of its purpose.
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

#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/adp/godot/port/organ/read/types.hpp>
#include <ase/adp/godot/port/organ/word/types.hpp>
