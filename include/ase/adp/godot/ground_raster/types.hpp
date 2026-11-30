#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the window store of the ground skin raster in the adapter
 * @description The adapter side of the height raster (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 and 5):
 *              GodotGrndRstResourceManager keeps one window of chunks per drawing level around the chunk of the
 *              figure, addressed by wrapping, and lays down the tiles the raster port of the host brings. These
 *              names size and mark that store; the contract of the port itself stands in kernel_host_raster.hpp.
 *
 *              WHY A TYPES HEADER OF ITS OWN: a constant goes into the narrowest header its readers include (header
 *              ratchet, operator decision 2026-11-21); these names are read by the raster store and its test only.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-11-29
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
 * ABBREVIATIONS: window = the square of chunks one drawing level holds around the chunk of the figure; layer = the
 * place of one chunk in that window, one layer of the texture array of the level; reach = the chunks the window
 * extends from its centre on each side.
 */
constexpr uint32_t GODOT_GRND_RST_LAYER_NONE = 0xFFFFFFFFu;  // layer a lookup answers when the window holds no such chunk
constexpr uint32_t GODOT_GRND_RST_REACH_MAX = 8u;            // chunks a window reaches from its centre at most, the view rings of the wrapped tables of ase-render-data
constexpr uint32_t GODOT_GRND_RST_REACH_NONE = 0xFFFFFFFFu;  // reach of a level no record of the ground skin port named in a batch
constexpr uint32_t GODOT_GRND_RST_KEY_MASK = 0xFFFFu;        // the 16 bits of a chunk coordinate HUB_GRND_RST_CHUNK_HI and _LO carry
constexpr uint32_t GODOT_GRND_RST_KEY_SIGN = 0x8000u;        // the sign bit of a 16-bit chunk coordinate
constexpr int32_t GODOT_GRND_RST_KEY_SPAN = 0x10000;         // the values of 16 bits, taken off a coordinate whose sign bit is set
constexpr uint8_t GODOT_GRND_RST_HOLE_OPEN = 1u;             // hole byte of a node whose cell to the north-east is open
constexpr uint32_t GODOT_GRND_RST_CELL_NODES_MIN = 2u;       // nodes per tile side at least, so a tile holds one cell
constexpr uint32_t GODOT_GRND_RST_WINDOW_SIDES = 2u;         // sides of the centre chunk a window reaches out to, east and west or north and south
constexpr uint32_t GODOT_GRND_CLIP_HOLE_NONE = 0xFFFFFFFFu;  // reach of the finer level a ring leaves open: none, the finest level is a full grid
constexpr uint32_t GODOT_GRND_CLIP_NODE_NONE = 0xFFFFFFFFu;  // vertex number of a lattice node no cell of the ring uses
constexpr uint32_t GODOT_GRND_CLIP_CUSTOM_FLOATS = 4u;       // floats of CUSTOM0 per vertex: node east, node north, level, 0
constexpr uint32_t GODOT_GRND_CLIP_POSITION_FLOATS = 3u;     // floats of VERTEX per vertex: node east, 0, node north (the shader lays the world place)
constexpr uint32_t GODOT_GRND_CLIP_CELL_INDICES = 6u;        // indices per cell: the triangles sw, se, ne and sw, ne, nw
constexpr double GODOT_GRND_PICK_STEP_SHARE = 0.01;          // metres a picking ray steps per metre it has walked, beyond the finest knot spacing (T.7b point 5)
constexpr uint32_t GODOT_GRND_PICK_REFINE = 24u;             // halvings of the step in which a picking ray crosses the ground
constexpr uint32_t GODOT_GRND_MARK_DISCS_MAX = 16u;          // levelled discs the skin shader marks at most, the length of its array mark_disc (ground_clip.gdshader)
constexpr uint32_t GODOT_GRND_MARK_BEDS_MAX = 16u;           // brook beds the skin shader marks at most, the length of its arrays mark_bed and mark_bed_half
constexpr uint32_t GODOT_GRND_MARK_DISC_FLOATS = 3u;         // floats per marked disc: centre east, centre north, radius
constexpr uint32_t GODOT_GRND_MARK_BED_FLOATS = 4u;          // floats per marked bed: one end east and north, the other end east and north

}  // namespace ase::adp::godot
