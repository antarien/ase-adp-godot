#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE LINE FORMAT
 *
 * @file        godot_vivarium_hud_place_line.hpp
 * @brief       The format of the place lines and drawn lines the view logs for the window acceptance
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5 and 06.11, EXT_2 U.0: VivariumView::note_hud_places
 *              (godot_vivarium_hud_place.cpp) decides WHICH places stand; how one of them is written stands here,
 *              one format for every caller: `debug place part=<part> [index=N] [key=K] x= y= w= h=` in logical
 *              pixels through the HUD's frame, and `debug drawn layer=<layer> [index=N] x= y= w= h=` already in the
 *              canvas's units, a mark with the four corners of its frame as drawn (B1114). The acceptance
 *              (vivarium_acceptance.py debug_places, debug_drawn) reads exactly these fields. place_part names the
 *              part a chip of the debug drawer answers as.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-30
 * @modified    2026-12-01
 * @version     00.00.02.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_debug_layer.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/** The part a chip answers as: the word of its act and its index, UINT32_MAX where the act carries none. */
const char* place_part(const DebugLayerHit& act, uint32_t& index);

/** One place line: the part, its index where it has one, the key of a verb or a thing where it has one, the rect
 *  in logical pixels through `frame`. */
std::string place_line(const char* part, uint32_t index, const std::string& key, const ::godot::Transform2D& frame,
                       const ::godot::Rect2& rect);

/** One drawn line: the layer, the index of a text or icon where it is one, the rect already in logical pixels; a mark
 *  adds the four corners of its frame as drawn (B1114), `ax= ay= bx= by= cx= cy= dx= dy=` around the unit square, and
 *  a text its font size in logical pixels to a tenth, whether it carries a digit and the drawn height of that digit,
 *  `size=<n.n> numeral=<0|1> digit=<n.n>` (EXT_2 T04, `digit` 0 for none); `size` 0 marks a shape or an icon and
 *  writes none of them. A mark whose ink is a polygon (a hexagonal chip) adds its points, `outline=x,y;x,y;...`
 *  (EXT_2 T02); nullptr or fewer than three points writes none. */
std::string drawn_line(const std::string& layer, uint32_t index, const ::godot::Rect2& rect,
                       const ::godot::Transform2D* frame, float size, float digit,
                       const ::godot::PackedVector2Array* outline);

/** The line of the frames per second 1c beside the drawn set: its font size and the drawn height of its digits in
 *  logical pixels to a tenth, `debug rate size=<n.n> digit=<n.n>`, the floor of every number (EXT_2 T04, plan line
 *  405). The label passes the pen by, so it stands outside the drawn set and its count. */
std::string rate_line(float size, float digit);

/** The kind of a weather key `<kind>_<wind>` (SkyBand::weather_place): the place set names the weather group by its
 *  kind only, so a step of the wind moves no place and rewrites no set (PLAN_ASE_VIVARIUM_PHASE_13_LOG, B1372). */
std::string weather_kind(const std::string& key);

/** The weather line, written at change: `shown` whether the sky band's group stands, `key` its `<kind>_<wind>`;
 *  `seen` the key last written and `frames` the frames it held, both kept in VivariumHudState. A frame with the same
 *  key counts and returns ""; a new key returns `debug weather key=<now> was=<before> held=<frames>`, the key
 *  `out` while the group is gone, and starts the count anew (B1372). */
std::string weather_line(bool shown, const std::string& key, std::string& seen, uint32_t& frames);

}  // namespace ase::adp::godot
