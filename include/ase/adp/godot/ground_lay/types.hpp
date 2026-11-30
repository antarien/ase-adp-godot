#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the ground the water readers take from the window store of the skin
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 4 and T.7a point 3: the water of the brooks and pits, the
 *              ice of the glaciers and the line of the brook sign lie on the ground the skin draws, read from the
 *              window store of the raster (lay_raster_ground), never from the mesh of the terrain samples.
 *
 *              WHY A TYPES HEADER OF ITS OWN: a constant goes into the narrowest header its readers include (header
 *              ratchet, operator decision 2026-11-21); ground_raster/types.hpp is read by more than a hundred units,
 *              these names by lay_raster_ground and its test only.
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
 * ABBREVIATIONS: box = a rectangle of world metres east and north whose ground a reader needs; node = one height of a
 * tile of the store, laid as one vertex.
 */
constexpr float GODOT_GRND_LAY_NORMAL_UNIT = 127.0f;  // signed byte of a node normal that stands for one whole unit, as signed_byte of ground_clip.gdshader reads it
constexpr uint32_t GODOT_GRND_LAY_CELL_INDICES = 6u;  // indices per cell: the triangles sw, se, ne and sw, ne, nw, the order build_ground lays
constexpr uint32_t GODOT_GRND_LAY_VERTEX_FLOATS = 3u; // floats of a position or a normal per vertex

}  // namespace ase::adp::godot
