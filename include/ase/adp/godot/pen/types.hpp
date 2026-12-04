#pragma once
/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the measures of the HUD pen in screen pixels
 * @description All compile-time constants of the pen sub-type; NO runtime values - those belong in the pen.
 *              The longest chord of a circle the pen divides, the rim along an opaque polygon, Godot's antialiasing
 *              feather, the test of a uniform scale, the kept discs and rings and the kept rims. Read by the pen
 *              (godot_hud_ui_pen.cpp), its cover (godot_hud_ui_pen_cover.cpp), the joined stroke
 *              (godot_hud_ui_stroke.cpp), the kept discs (godot_hud_ui_pen_disc_pure.cpp, godot_hud_ui_pen_discs.cpp)
 *              and the kept rims (godot_hud_ui_pen_rims.cpp).
 *
 *              WHY A TYPES HEADER OF ITS OWN: godot_hud_ui_pen.hpp is included by more than a hundred own units of
 *              the avt build and takes no new line (header ratchet, operator decision 2026-11-21); it is dedicated
 *              by purpose into sub-headers and stays a pure collector of them. These measures have few readers,
 *              so a change to one compiles those units again, never every unit that draws.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-23
 * @modified    2026-12-04
 * @version     00.00.21.00024 [init]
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
 * ABBREVIATIONS: PX = a screen pixel, the unit the pen renders every shape in; EPS = the tolerance of a comparison.
 */

/**
 * Measures of UiPen - in screen pixels, after screen() times the transform the caller set.
 */
constexpr double GODOT_PEN_SEGMENT_PX = 2.0;     // longest chord, in screen pixels, of a circle or an arc the pen divides
constexpr float GODOT_PEN_RIM_PX = 1.0f;         // core width, in screen pixels, of the antialiased rim along an opaque polygon's drawn-in outline
constexpr float GODOT_PEN_FEATHER_PX = 1.25f;    // Godot's antialiasing feather outside a line's, a polyline's and a circle's nominal edge (renderer_canvas_cull.cpp FEATHER_SIZE), screen pixels
constexpr float GODOT_PEN_UNIFORM_EPS = 1.0e-4f; // largest difference of the axes' lengths and of their dot product that still counts as one scale

/**
 * Measures of the kept discs and rings (UiPenDiscs, godot_hud_ui_pen_disc_pure.hpp, B1754).
 */
constexpr int32_t GODOT_PEN_DISC_SEGMENTS = 64;       // sides of a kept disc or ring, as Godot divides every circle (renderer_canvas_cull.cpp circle_segments)
constexpr float GODOT_PEN_DISC_STEPS_PX = 64.0f;      // steps per screen pixel of the radius and the width that name one kept mesh: sizes closer than one step share it
constexpr uint64_t GODOT_PEN_DISC_IDLE_FRAMES = 600u; // frames a kept mesh no draw asked for stands before it is freed (about 10 s at 60 frames per second)

/**
 * Measures of the kept rims (UiPenRims, godot_hud_ui_pen_rims.hpp, B1754).
 */
constexpr uint64_t GODOT_PEN_RIM_IDLE_FRAMES = 2u;                     // HUD draws since its last ask at which a kept rim goes (UiPenRims::sweep): an outline that moves keeps at most this many after a draw
constexpr float GODOT_PEN_RIM_STEPS_PX = 64.0f;                        // steps per screen pixel a corner and the inset are counted in for the key; the corners themselves decide a hit
constexpr uint64_t GODOT_PEN_RIM_HASH_BASIS = 14695981039346656037ull; // FNV-1a 64 offset basis, the start of the key over an outline's corners
constexpr uint64_t GODOT_PEN_RIM_HASH_PRIME = 1099511628211ull;        // FNV-1a 64 prime, multiplied in after each counted coordinate of the corners and the inset

}  // namespace ase::adp::godot
