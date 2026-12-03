#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the organ classes of ase-pl-flora and the classes the view draws
 * @description The organ ports of ase-pl-flora (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3): one port per organ class, one
 *              record per organ, its object id the organ. The class is the index of every per-class store of the
 *              adapter. The instance ports (03.11 step 2, build form of the instance matrix) exist for every DRAWN
 *              class, every class before the root, which lies in the ground and is not drawn (03.1 point 4).
 *              Repeated here because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/organ/types.hpp carried the classes, the words of their ports and the
 *              read cadence of the organ rows and reached more than a hundred own units of the avt build (header
 *              ratchet, operator decision 2026-11-21, A1839). The class count sizes the per-class stores of
 *              GodotHostResourceManager and of the start configuration, so it reaches every unit that holds them;
 *              the words and the cadence reach only the units that name a port or count a run.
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

constexpr uint32_t GODOT_ORGAN_SEGMENT = 0u;                  // internodes of every shoot
constexpr uint32_t GODOT_ORGAN_LEAF = 1u;                     // leaves
constexpr uint32_t GODOT_ORGAN_MALE = 2u;                     // male catkins
constexpr uint32_t GODOT_ORGAN_FEMALE = 3u;                   // female catkins
constexpr uint32_t GODOT_ORGAN_FRUIT = 4u;                    // fruit stands
constexpr uint32_t GODOT_ORGAN_ROOT = 5u;                     // root segments of every root
constexpr uint32_t GODOT_ORGAN_COUNT = 6u;                    // organ classes
constexpr uint32_t GODOT_DRAWN_COUNT = 5u;                    // organ classes the view draws: GODOT_ORGAN_SEGMENT up to GODOT_ORGAN_FRUIT

}  // namespace ase::adp::godot
