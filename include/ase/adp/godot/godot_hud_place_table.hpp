#pragma once

/**
 * ASE GODOT ADAPTER - HUD PLACE TABLE
 *
 * @file        godot_hud_place_table.hpp
 * @brief       Places every HUD token on the drawn surface: its formula of the surface, plus the touch shift
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE decision 8, step 4: every place of the HUD is a formula of the
 *              surface, never a number of one screen. Only the short side of the window is fixed at
 *              hud_frame_width units; the long side holds as many units as the aspect of the window gives
 *              (Pixel 8 held across and the Linux window 2400 x 1080: S 800 x 360, the full screen
 *              3840 x 2160: S 640 x 360, a phone held upright: S 360 x 800). The hand band keeps its foot on the
 *              bottom edge: cover.hand = S.size.y - hud_frame_height.
 *
 *              THE TABLE IS DATA. hud.place of the start configuration names vivarium_hud_place.json, written
 *              by data/probes/landscape_token_rows_1209.py from the formula column of the token table, never by
 *              hand. Per token it carries c0 to c5:
 *              q = p + c0 + c1 (S.size.x - hud_frame_width) + c2 (S.size.y - hud_frame_height)
 *                    + c3 cover.hand + c4 min(0, cover.hand) + c5 on a touch surface.
 *              p is the portrait value of design_tokens.json. c5 is the shift conflict 6 gives the token on a
 *              touch surface: the thumb zones keep their lower corners (decision 9, touch only), the elements
 *              beside them move up their vertical or, the five closed elements, to a free place nearby. A row
 *              holds GODOT_HUD_PLACE_COEFFICIENTS numbers, one per term of the formula.
 *
 *              place_hud_tokens writes the placed value into the token's entry of the token section, so every
 *              block that reads a measure through UiTheme::measure reads its place on this surface. A token
 *              outside the table keeps its portrait value: a size, a gap inside one element, a time.
 *
 *              WHY A HEADER OF ITS OWN AND NO CONSTANT: godot_hud_ui_theme.hpp is included by most units of the
 *              HUD and types.hpp by nearly every unit of the adapter, so a line there compiles all of them again
 *              (skill ase-tier-wipe, the way without a wipe). This rule has two includers, the theme and its own
 *              unit; the formula and the number of its terms (GODOT_HUD_PLACE_TERMS) stand in godot_hud_place_formula.hpp
 *              without a Godot type, so the acceptance program computes the places of other screens with the same lines.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-09
 * @modified    2026-12-10
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_place_formula.hpp>

#include <godot_cpp/variant/dictionary.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

constexpr int64_t GODOT_HUD_PLACE_COEFFICIENTS = GODOT_HUD_PLACE_TERMS;  // c0 to c5: offset, S.x, S.y, hand, min(0, hand), touch

/**
 * Places the tokens of places (the section tokens of the table hud.place names, read by UiTheme::load) on the
 * surface of the window this process draws: reads the window size and the touch answer of the DisplayServer,
 * computes S from the short side and writes every placed value into tokens (design_tokens.json: tokens). false
 * with the key in failed for a missing window, a row that is no list of GODOT_HUD_PLACE_COEFFICIENTS numbers, or a
 * token the token section does not hold.
 */
bool place_hud_tokens(const ::godot::Dictionary& places, ::godot::Dictionary& tokens, std::string& failed);

}  // namespace ase::adp::godot
