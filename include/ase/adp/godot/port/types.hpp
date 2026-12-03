#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth collector of the sub-headers that hold the value keys and codes of the host ports of ase-pl-flora
 * @description Declares no constant itself. The patch records and lay requests (port/plant/types.hpp), the clock, date,
 *              day, phase and season records with the SURA date line (port/clock/types.hpp), the organ classes with
 *              the words and read cadence of their ports (port/organ/types.hpp), the organ, view, tile, sway and
 *              instance records (port/record/types.hpp), the values the organ view lays an organ out with
 *              (port/view/types.hpp) and the ground, brook,
 *              stream and terrain records (port/ground/types.hpp): the documented contract of the ports
 *              (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3 point 1), repeated in the adapter because it reads the ports
 *              and never links the plugin.
 *
 *              WHY A COLLECTOR: this header reached more than a hundred own units of the avt build and took no new
 *              line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into sub-headers and
 *              stays a pure collector of them. A unit includes the sub-header of the purpose it reads, never this
 *              collector; a new value goes to the sub-header of its purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-22
 * @modified    2026-12-03
 * @version     00.00.22.00023 [refine]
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

#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/ground/types.hpp>
#include <ase/adp/godot/port/organ/types.hpp>
#include <ase/adp/godot/port/plant/types.hpp>
#include <ase/adp/godot/port/record/types.hpp>
#include <ase/adp/godot/port/view/types.hpp>
