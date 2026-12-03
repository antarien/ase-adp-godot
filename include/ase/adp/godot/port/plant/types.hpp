#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys of the patch records and the patch lay requests of ase-pl-flora
 * @description The patch port of ase-pl-flora carries one record per patch, its object id the patch; the lay, irrigate
 *              and condition and stage records name their values with these keys (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3
 *              point 1), repeated here because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. These keys are read by the host's patch reader and the
 *              start configuration of the land.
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

/**
 * Host ports of ase-pl-flora - value keys of the patch (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3 point 1). The
 * patch port carries one record per patch, its object id is the patch.
 */
constexpr const char* GODOT_KEY_PLACE = "place";              // patch record: where the view draws the patch
constexpr const char* GODOT_KEY_COVERAGE = "coverage";        // patch record: covered share of the patch, 0..1
constexpr const char* GODOT_KEY_STAGE = "stage";              // patch record: growth stage code (PLT_STAGE)
constexpr const char* GODOT_KEY_CONDITION = "condition";      // patch record: condition code (PLT_CONDITION)
// The condition codes of ase-plant, one record on flora.cond.v1 (usecase:101340 - show the bed condition, D2454):
// read_snapshot compares every patch condition against them and keeps no number of ase-plant itself.
constexpr const char* GODOT_KEY_COND_HEALTHY = "cond_healthy";  // condition record: the healthy code (PLT_CONST_COND_HEALTHY)
constexpr const char* GODOT_KEY_COND_WILTED = "cond_wilted";    // condition record: the wilted code (PLT_CONST_COND_WLTG)
constexpr const char* GODOT_KEY_COND_DEAD = "cond_dead";        // condition record: the dead code (PLT_CONST_COND_DEAD)
// The stage codes of ase-plant, one record on flora.stage.v1 (usecase:101635 - show the plant stage, D2455):
// read_snapshot turns every patch stage into its position among them and keeps no number of ase-plant itself.
constexpr const char* GODOT_KEY_STGE_SEED = "stage_seed";       // stage record: the seed code (PLT_CONST_STAGE_SEED)
constexpr const char* GODOT_KEY_STGE_SPRT = "stage_sprout";     // stage record: the sprout code (PLT_CONST_STAGE_SPRT)
constexpr const char* GODOT_KEY_STGE_GROW = "stage_grow";       // stage record: the grow code (PLT_CONST_STAGE_GROW)
constexpr const char* GODOT_KEY_STGE_MTUR = "stage_mature";     // stage record: the mature code (PLT_CONST_STAGE_MTUR)
constexpr const char* GODOT_KEY_SOIL_MM = "soil_mm";          // patch record: soil water, mm (HYD_SOIL_WATER)
constexpr const char* GODOT_KEY_SOIL_REL = "soil_rel";        // patch record: soil water over field capacity, 0..1
constexpr const char* GODOT_KEY_CAPACITY_MM = "capacity_mm";  // patch record and patch lay request: field capacity of the soil, mm
constexpr const char* GODOT_KEY_ROOT_M = "root_m";            // patch record: reach of the root of the patch's body, metres (RDX_SPREAD), the root zone
constexpr const char* GODOT_KEY_GRAVITY_REL = "gravity_rel";  // patch lay request: gravity of the patch relative to g; ase-pl-flora judges the bounds
constexpr const char* GODOT_KEY_GROW_AT_H = "grow_at_h";      // patch record: game hour ase-plant forecasts CRESCENDO at (PLT_GROW_AT_H)
constexpr const char* GODOT_KEY_MTUR_AT_H = "mtur_at_h";      // patch record: game hour ase-plant forecasts MADURA at (PLT_MTUR_AT_H)
constexpr const char* GODOT_KEY_BASE_Y = "base_y";            // stem record: the stem foot ase-physics holds, metres above the level of its patch
constexpr const char* GODOT_KEY_CELL_M = "cell_m";            // loose record: the edge of the cell, metres, the same for every cell of the raster (N0456)
constexpr const char* GODOT_KEY_AUTUMN = "autumn";             // autumn record: the autumn colour of the individual of the patch (PHY_LEAF_AUTUMN, usecase:101646 colour the leaves in autumn), share 0 green at the start of autumn to 1 at its own leaf fall
constexpr const char* GODOT_KEY_AMOUNT_MM = "amount_mm";      // irrigate request: water poured on the patch, mm
constexpr const char* GODOT_KEY_SOIL = "soil";                // patch record and lay request: ground code (GODOT_SOIL_*)
constexpr const char* GODOT_KEY_SPECIES = "species";          // lay request: catalog id of the species (KernelEmbeddedHost::name_id)
constexpr const char* GODOT_KEY_SEED = "seed";                // lay request: seed of the plant

}  // namespace ase::adp::godot
