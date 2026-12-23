#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the marks the skin shader paints: levelled blocks and brook beds
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b and T.29 point 1: mark_raster judges the levelled blocks of whole
 *              levelling tiles and the brook beds on the window store and packs them as the uniform arrays of
 *              ground_clip.gdshader take them; mark_level hands them to the material. A levelled area is a square
 *              block of whole tiles with a half side, never a disc with a radius.
 *
 *              WHY A TYPES HEADER OF ITS OWN: a constant goes into the narrowest header its readers include (header
 *              ratchet, operator decision 2026-11-21); ground_raster/types.hpp is read by more than a hundred units,
 *              these names by mark_raster, mark_level and their test only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-09
 * @modified    2026-12-09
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
 * ABBREVIATIONS: block = a square of whole levelling tiles, centre and half side (PlantGroundBlock); bed = the bed of
 * one brook, its two ends and half its width.
 */
constexpr uint32_t GODOT_GRND_MARK_BLOCKS_MAX = 16u;    // levelled blocks the skin shader marks at most, the length of its uniform array mark_disc (ground_clip.gdshader)
constexpr uint32_t GODOT_GRND_MARK_BEDS_MAX = 16u;      // brook beds the skin shader marks at most, the length of its arrays mark_bed and mark_bed_half
constexpr uint32_t GODOT_GRND_MARK_BLOCK_FLOATS = 3u;   // floats per marked block: centre east, centre north, half side
constexpr uint32_t GODOT_GRND_MARK_BED_FLOATS = 4u;     // floats per marked bed: one end east and north, the other end east and north

}  // namespace ase::adp::godot
