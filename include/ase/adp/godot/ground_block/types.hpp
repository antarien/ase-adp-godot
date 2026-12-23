#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the blocks the gallery ground mesh is cut into (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28)
 * @description All compile-time constants of the ground block sub-type; NO runtime values. A ground block is the
 *              smallest part of the gallery ground mesh the adapter builds anew: Godot writes vertex and attribute
 *              regions of a surface in place but never a part of its indices, so a change of shape (a new cell of a
 *              mouth, a gallery or a wall) rebuilds only the blocks its reach touches, never the whole ground.
 *
 *              WHY A TYPES HEADER OF ITS OWN: the adapter types.hpp is included by more than a hundred own units of
 *              the avt build and takes no new line (header ratchet, operator decision 2026-11-21); the block values
 *              are read by the block keying of the ground mesh and its host test only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_018
 * @usecase     usecase:101266 - mesh the ground cells
 * @actor       Terrain Mesh Tessellator (TERRMESTES)
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.00.00002 [seed]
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
 * ABBREVIATIONS: none.
 */

/**
 * The block of the gallery ground mesh (T.28 point 3): an edge of 8 m, so a chunk of 32 m holds 4 by 4 blocks. The
 * key packs the block column east and the block row north, each as a signed 32-bit count of blocks from the origin,
 * into one 64-bit word: east in the high half, north in the low half.
 */
constexpr double GODOT_GROUND_BLOCK_M = 8.0;            // edge of one ground block, world metres (T.28 point 3)
constexpr uint32_t GODOT_GROUND_BLOCK_KEY_SHIFT = 32u;  // bits the east count of a block key stands above the north count
constexpr uint64_t GODOT_GROUND_BLOCK_KEY_LOW = 0xFFFFFFFFull;  // mask of the north count in a block key
constexpr const char* GODOT_GROUND_BLOCK_NODE = "GroundBlock";      // name stem of a block's child under the ground node, its key follows
constexpr const char* GODOT_GROUND_BLOCK_META = "ground_block_key";  // meta of that child: the block key it draws

}  // namespace ase::adp::godot
