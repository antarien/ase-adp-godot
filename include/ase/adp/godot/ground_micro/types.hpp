#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the micro parts of the finest level of the ground skin raster
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR P.6 point 7: at the finest level a chunk whose 16 micro tiles all
 *              landed comes as 16 parts of 65 x 65 nodes on a port of its own (ase-pl-ptg PTG_HOST_PORT_RASTER_MIC),
 *              keyed on the grid of the micro tiles: chunk times 4 plus the column or the row of the part.
 *              GodotGrndMicReader lays the parts of one chunk into one tile of the finest level.
 *
 *              WHY A TYPES HEADER OF ITS OWN: a constant goes into the narrowest header its readers include (header
 *              ratchet, operator decision 2026-11-21); ground_raster/types.hpp is read by more than a hundred units,
 *              these names by GodotGrndMicReader and its test only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-11-30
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
 * ABBREVIATIONS: part = one micro tile of a chunk, a quarter of its edge each way; micro key = the coordinate of a
 * part on the grid of the micro tiles, chunk times GODOT_GRND_MIC_PARTS plus the column or the row of the part.
 */
constexpr uint32_t GODOT_GRND_MIC_PARTS = 4u;  // parts per chunk edge, 16 per chunk (ase-render-data keys a part at chunk times 4 plus its column or row)
constexpr uint32_t GODOT_GRND_MIC_LEVEL = 0u;  // the drawing level the parts lay, the finest

}  // namespace ase::adp::godot
