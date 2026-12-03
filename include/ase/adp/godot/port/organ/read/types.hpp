#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for when the organ rows of ase-pl-flora change and how often the adapter reads them
 * @description ase-phytomer and ase-radix change the organ rows in one schedule; after a new run of it the adapter reads
 *              the organ ports in that frame and the next, in which the plugin's sync system (Reception) and export
 *              (Production) carry the rows of the run to the ports (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3). Repeated
 *              here because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/organ/types.hpp carried the classes, the words of their ports and this
 *              read cadence and reached more than a hundred own units of the avt build (header ratchet, operator
 *              decision 2026-11-21, A1839). The cadence is read only by the units that count a run.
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

constexpr const char* GODOT_ORGAN_SCHEDULE = "Dissemination"; // schedule in which ase-phytomer and ase-radix change the organ rows
constexpr uint32_t GODOT_ORGAN_READS_PER_RUN = 2u;            // organ reads after a new run: that frame, and the next, in which the plugin's sync system (Reception) and export (Production) carry the run's rows to the ports

}  // namespace ase::adp::godot
