#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the organ classes, their words and the organ and instance ports of ase-pl-flora
 * @description The organ ports and the instance ports of ase-pl-flora (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3 and 03.11
 *              step 2): the class index of every per-class store of the adapter, the word that names its port in the
 *              start configuration, the schedule the organ rows change in and the reads after a run, repeated here
 *              because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. The organ class is read by every per-class store and
 *              by the start configuration; the keys of an organ record are in port/record/types.hpp.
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

/**
 * The organ ports of ase-pl-flora (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3): one port per organ class,
 * one record per organ, its object id the organ. The class is the index of every per-class store of
 * the adapter; its word names the port in the start configuration ("ports") and the record in the
 * self-test table - the same word in both places.
 */
constexpr uint32_t GODOT_ORGAN_SEGMENT = 0u;                  // internodes of every shoot
constexpr uint32_t GODOT_ORGAN_LEAF = 1u;                     // leaves
constexpr uint32_t GODOT_ORGAN_MALE = 2u;                     // male catkins
constexpr uint32_t GODOT_ORGAN_FEMALE = 3u;                   // female catkins
constexpr uint32_t GODOT_ORGAN_FRUIT = 4u;                    // fruit stands
constexpr uint32_t GODOT_ORGAN_ROOT = 5u;                     // root segments of every root
constexpr uint32_t GODOT_ORGAN_COUNT = 6u;                    // organ classes
constexpr const char* GODOT_ORGAN_WORD_SEGMENT = "segment";   // word of GODOT_ORGAN_SEGMENT
constexpr const char* GODOT_ORGAN_WORD_LEAF = "leaf";         // word of GODOT_ORGAN_LEAF
constexpr const char* GODOT_ORGAN_WORD_MALE = "male";         // word of GODOT_ORGAN_MALE
constexpr const char* GODOT_ORGAN_WORD_FEMALE = "female";     // word of GODOT_ORGAN_FEMALE
constexpr const char* GODOT_ORGAN_WORD_FRUIT = "fruit";       // word of GODOT_ORGAN_FRUIT
constexpr const char* GODOT_ORGAN_WORD_ROOT = "root";         // word of GODOT_ORGAN_ROOT
constexpr const char* GODOT_ORGAN_SCHEDULE = "Dissemination"; // schedule in which ase-phytomer and ase-radix change the organ rows
constexpr uint32_t GODOT_ORGAN_READS_PER_RUN = 2u;            // organ reads after a new run: that frame, and the next, in which the plugin's sync system (Reception) and export (Production) carry the run's rows to the ports

/**
 * The instance ports of ase-pl-flora (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11 step 2, build form of the
 * instance matrix): one port per DRAWN organ class - every class before the root, which lies in the
 * ground and is not drawn (03.1 point 4) - one record per organ, its object id the organ, the twelve
 * values of its plant-local 3x4 in the row order of MultiMesh::set_buffer. ase-render-data computes them;
 * the view copies them. The start configuration names the port under "<word>_instance".
 */
constexpr uint32_t GODOT_DRAWN_COUNT = 5u;                    // organ classes the view draws: GODOT_ORGAN_SEGMENT up to GODOT_ORGAN_FRUIT
constexpr const char* GODOT_INSTANCE_SUFFIX = "_instance";    // start configuration: ports.<word>_instance names the instance port of a class

}  // namespace ase::adp::godot
