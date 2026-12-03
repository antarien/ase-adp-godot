#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys of the ground, brook, stream, terrain and ground cell records
 * @description The ground of the scene (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8): the lay and shape requests of the
 *              ground and the brook, the stream, terrain and ground cell records and the schedule the terrain heights
 *              change in, repeated here because the adapter reads the ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. These keys are read by the host's ground and stream
 *              readers, the ground views and the start configuration of the land.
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
 * The ground of the scene (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8): where a patch lies, the measured
 * square of terrain and the brook are data of the start configuration; ase-pl-flora takes them on its
 * scene, ground and brook ports and shows the measured heights on its terrain port, one record per
 * sample, its object id the sample. World positions are metres, x east, z north - the same keys as
 * the organ records, here in the world instead of plant-local. The adapter computes none of it.
 */
constexpr const char* GODOT_KEY_HALF = "half_m";              // lay requests: half edge of a patch or ground square, half width of a bed; patch record: half edge
constexpr const char* GODOT_KEY_STEP = "step_m";              // ground lay request: distance of two terrain samples, metres
constexpr const char* GODOT_KEY_HEIGHT_SCALE = "height_scale_m";  // shape request: height amplitude of the relief, metres (TER_GEN_HGT_SCL)
constexpr const char* GODOT_KEY_BASE_HEIGHT = "base_height_m";    // shape request: ground level of the relief above NN0, metres (TER_GEN_BAS_HGT)
constexpr const char* GODOT_KEY_END_X = "end_x";              // brook lay request: east end of the bed, world metres
constexpr const char* GODOT_KEY_END_Z = "end_z";              // brook lay request: north end of the bed, world metres
constexpr const char* GODOT_KEY_DEPTH = "depth_m";            // brook lay request: depth of the bed below the ground; spade stroke: depth dug or height heaped, metres
constexpr const char* GODOT_KEY_BASE = "base_m3_s";           // brook lay request: base flow of the brook without rain, m3/s (ase-hydro)
constexpr const char* GODOT_KEY_CATCHMENT = "catchment_m2";   // brook lay request: area whose rain runs into the brook, m2 (ase-hydro)
constexpr const char* GODOT_KEY_WATER_DEPTH = "water_depth_m";  // stream record: water depth in the bed, metres (HYD_STREAM_DEPTH)
constexpr const char* GODOT_KEY_VELOCITY = "velocity_m_s";      // stream record: mean flow velocity, metres per second (HYD_STREAM_VELOCITY)
constexpr const char* GODOT_KEY_DISCHARGE = "discharge_m3_s";   // stream record: discharge, cubic metres per second (HYD_STREAM_DISCHARGE)
constexpr const char* GODOT_KEY_HEIGHT = "height";            // terrain record: ground height at the sample, metres
constexpr const char* GODOT_KEY_NX = "nx";                    // terrain record: unit normal of the ground, east share (ase-render-data); corner record: its normal, x share
constexpr const char* GODOT_KEY_NY = "ny";                    // terrain record: unit normal of the ground, upward share; corner record: its normal, y share
constexpr const char* GODOT_KEY_NZ = "nz";                    // terrain record: unit normal of the ground, north share; corner record: its normal, z share
constexpr const char* GODOT_KEY_U = "u";                      // terrain record: texture coordinate, world metres east; corner record: around or across, 0..1
constexpr const char* GODOT_KEY_V = "v";                      // terrain record: texture coordinate, world metres north; corner record: along, 0..1
constexpr const char* GODOT_KEY_SW = "sw";                    // ground cell record: object id of the south-west corner sample
constexpr const char* GODOT_KEY_SE = "se";                    // ground cell record: object id of the south-east corner sample
constexpr const char* GODOT_KEY_NE = "ne";                    // ground cell record: object id of the north-east corner sample
constexpr const char* GODOT_KEY_NW = "nw";                    // ground cell record: object id of the north-west corner sample
constexpr const char* GODOT_TERRAIN_SCHEDULE = "Dissemination"; // schedule in which ase-terrain publishes changed sample heights
constexpr uint32_t GODOT_TERRAIN_READS_PER_RUN = 2u;          // terrain reads after a new run: that frame and the next, as for the organs

}  // namespace ase::adp::godot
