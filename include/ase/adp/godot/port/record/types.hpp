#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value keys of the organ, view, tile, sway and instance records of ase-pl-flora
 * @description The organ records with their frame, the view request, the bark share and its range, the bark tiling,
 *              the sway with its data texture, the bark vertex arrays and the instance records of ase-pl-flora
 *              (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.3 and 03.11 step 2), repeated here because the adapter reads the
 *              ports and never links the plugin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp reached more than a hundred own units of the avt build and took
 *              no new line (header ratchet, operator decision 2026-11-21, A1839); it is cut by purpose into
 *              sub-headers and stays a pure collector of them. These keys are read by the host's organ readers, the
 *              bark tube and the instance views; the four values the organ view itself reads are in
 *              port/view/types.hpp.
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
 * ABBREVIATIONS: tmpl = template, an organ template of ase-render-data.
 */

constexpr const char* GODOT_KEY_BODY = "body";                // organ record: object id of the patch the plant stands on
constexpr const char* GODOT_KEY_ORDER = "order";              // organ record: branching order of its axis (stem 0)
constexpr const char* GODOT_KEY_X = "x";                      // organ record: metres east of the stem base; patch record: the stem base, world metres east; corner record: place on the unit
constexpr const char* GODOT_KEY_Y = "y";                      // organ record: metres above the ground at the stem base; patch record: the stem base, world metres up (TRN_FLAT_HGT); corner record: place along the unit
constexpr const char* GODOT_KEY_Z = "z";                      // organ record: metres north of the stem base; patch record: the stem base, world metres north; corner record: place on the unit
constexpr const char* GODOT_KEY_AIM_X = "aim_x";              // view request: the point the camera looks at, world metres east (FLORA_HOST_KEY_AIM_X)
constexpr const char* GODOT_KEY_AIM_Y = "aim_y";              // view request: the point the camera looks at, world metres up (FLORA_HOST_KEY_AIM_Y)
constexpr const char* GODOT_KEY_AIM_Z = "aim_z";              // view request: the point the camera looks at, world metres north (FLORA_HOST_KEY_AIM_Z)
// An organ record carries the organ's frame in place of a direction: the unit quaternion ase-render-data
// builds from the direction and roll of ase-phytomer or ase-radix (hub_plnt_part_quat_comp.hpp). It turns
// the plant frame (y up) into the organ's: local y along the organ, local x along its roll axis.
constexpr const char* GODOT_KEY_QX = "qx";                    // organ record: frame, vector part, east share
constexpr const char* GODOT_KEY_QY = "qy";                    // organ record: frame, vector part, upward share
constexpr const char* GODOT_KEY_QZ = "qz";                    // organ record: frame, vector part, north share
constexpr const char* GODOT_KEY_QW = "qw";                    // organ record: frame, scalar part
constexpr const char* GODOT_KEY_LENGTH = "length";            // organ record: length, metres (leaf: edge of the equal square); comet record: angular length of the tail, radians
constexpr const char* GODOT_KEY_RADIUS = "radius";            // organ record: radius, metres (internode and root segment, else 0)
constexpr double GODOT_BARK_WHITE = 0.0;                      // share of the stem-base bark of the white bark, the lower end of its range
constexpr double GODOT_BARK_BASE = 1.0;                       // share of the stem-base bark of the base bark whole, the upper end of its range
// The bark tiling of an internode (03.11 step 2, the material data of a section; usecase:100395), one record per
// internode with lenticels on the tile port, its object id the internode; ase-render-data computed all three.
constexpr const char* GODOT_KEY_TILE_AROUND = "around";       // tile record: tiles of the white bark around the tube
constexpr const char* GODOT_KEY_TILE_ALONG = "along";         // tile record: tiles of the white bark along the tube
constexpr const char* GODOT_KEY_TILE_BASE = "base";           // tile record: tiles of the stem-base bark per tile of the white bark
// The sway of an organ on a branch (usecase:101335 animate the branch sway, DSGN_024 sway group 21/PMG/TP/WS), one
// record per organ on the sway port, its object id the organ; ase-phytomer computed all seven, the view none.
constexpr const char* GODOT_KEY_SWAY_FREQ = "freq";           // sway record: natural frequency of the branch, Hz
constexpr const char* GODOT_KEY_SWAY_MEAN_X = "mean_x";       // sway record: east mean displacement of the tip of the branch, metres
constexpr const char* GODOT_KEY_SWAY_MEAN_Z = "mean_z";       // sway record: north mean displacement of the tip of the branch, metres
constexpr const char* GODOT_KEY_SWAY_GUST_X = "gust_x";       // sway record: east gust amplitude at the tip of the branch, metres
constexpr const char* GODOT_KEY_SWAY_GUST_Z = "gust_z";       // sway record: north gust amplitude at the tip of the branch, metres
constexpr const char* GODOT_KEY_SWAY_SHAPE_BASE = "shape_base";  // sway record: share of the tip displacement at the base of the organ
constexpr const char* GODOT_KEY_SWAY_SHAPE_TOP = "shape_top";    // sway record: share of the tip displacement at the top of the organ
constexpr uint32_t GODOT_SWAY_TEXELS = 2u;                    // texels of one instance in the sway data texture
constexpr uint32_t GODOT_SWAY_TEXEL_VALUES = 4u;              // values of one texel of the sway data texture (RGBA)
constexpr uint32_t GODOT_SWAY_VALUES = GODOT_SWAY_TEXELS * GODOT_SWAY_TEXEL_VALUES;  // values of one instance: the seven of its record and one spare
constexpr uint32_t GODOT_SWAY_ROW_INSTANCES = 1024u;          // instances in one row of the sway data texture: the row count stays far below every texture limit
constexpr uint32_t GODOT_BARK_CUSTOM_VALUES = 4u;            // values of one custom array of a bark vertex (RGBA float): CUSTOM0 = bark share and the three tilings, CUSTOM1 = sway slot, sway share, ring radius and order
constexpr uint32_t GODOT_LINK_NONE = UINT32_MAX;              // bark record: a link that names no vertex (InvalidEntityId of the engine)
constexpr const char* GODOT_KEY_M00 = "m00";                  // instance record, row 0 (east): the template's x axis
constexpr const char* GODOT_KEY_M01 = "m01";                  // instance record, row 0 (east): the template's y axis
constexpr const char* GODOT_KEY_M02 = "m02";                  // instance record, row 0 (east): the template's z axis
constexpr const char* GODOT_KEY_M03 = "m03";                  // instance record, row 0 (east): the origin, metres
constexpr const char* GODOT_KEY_M10 = "m10";                  // instance record, row 1 (up): the template's x axis
constexpr const char* GODOT_KEY_M11 = "m11";                  // instance record, row 1 (up): the template's y axis
constexpr const char* GODOT_KEY_M12 = "m12";                  // instance record, row 1 (up): the template's z axis
constexpr const char* GODOT_KEY_M13 = "m13";                  // instance record, row 1 (up): the origin, metres
constexpr const char* GODOT_KEY_M20 = "m20";                  // instance record, row 2 (north): the template's x axis
constexpr const char* GODOT_KEY_M21 = "m21";                  // instance record, row 2 (north): the template's y axis
constexpr const char* GODOT_KEY_M22 = "m22";                  // instance record, row 2 (north): the template's z axis
constexpr const char* GODOT_KEY_M23 = "m23";                  // instance record, row 2 (north): the origin, metres

}  // namespace ase::adp::godot
