#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the width of one instance record of the instance ports
 * @description The values of one instance record of the instance ports of ase-pl-flora: three rows of basis and
 *              origin, the plant-local 3x4 in the row order of MultiMesh::set_buffer (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS
 *              03.11 step 2), repeated here because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/view/types.hpp carried four purposes and reached more than a hundred own
 *              units of the avt build through godot_host_organ_view_instance.hpp (header ratchet, operator decision
 *              2026-11-21, A1839). The width sizes VivariumInstanceView, so it reaches every unit that holds an
 *              instance; the tile and sway defaults of an organ reach only the readers of an organ view.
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

constexpr uint32_t GODOT_INSTANCE_VALUES = 12u;               // values of one instance record: three rows of basis and origin

}  // namespace ase::adp::godot
