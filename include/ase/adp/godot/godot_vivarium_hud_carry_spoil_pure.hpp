#pragma once

/**
 * ASE GODOT ADAPTER - THE SPOIL OF THE CARRIED FOOD, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_carry_spoil_pure.hpp
 * @brief       Which carried thing of the led figure takes the spoil of which piece of food, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 19g (Jan 27.11. 18:09): condition bar 1 of a piece of food is
 *              its spoil, ENT_FOOD_ROT_LEVEL of ase-entropy on the gear port avatar.gear.v1. The port lays the pieces
 *              of every figure, each with its bearer, slot and kind; the HUD's carried thing knows its kind and its
 *              place, never the object id of its piece. So only the pieces of the led figure count, only a thing that
 *              figure carries (in a bag, a holster or the hand, never on the ground or the tool place) takes one, and
 *              only where exactly one piece and exactly one carried thing share a kind is the pair certain. Two
 *              pieces of one kind, or two carried things of one kind, have no identity on the port (N0644): none of
 *              them takes a spoil, and the kind counts as ambiguous so the bridge marks the gap.
 *
 *              THE PIECE PAIRS FIRST. A piece the host named when it asked for it (piece above 0, N0644) pairs with
 *              the carried thing that holds the same id, whatever else shares its kind; only pieces and things without
 *              an id fall back to the pair by kind. The same rule pairs the wear of a piece that is no food (N0643):
 *              the bridge calls spoil_match once with the food and its spoil, once with the rest and its wear.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-03
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One piece of food on the gear port: who carries it, what it is, how far it rotted. */
struct SpoilPiece {
    uint32_t bearer = 0;  // the figure, the object id of its body record
    uint32_t kind = 0;    // name_id of the item key
    double spoil = 0.0;   // 0 fresh to 1 spoiled through
    uint32_t piece = 0;   // the host's id of the piece (N0644), 0 while the host named none
};

/** One thing of the HUD's inventory: its kind, whether the figure carries it, and the spoil it took. */
struct SpoilThing {
    uint32_t kind = 0;     // name_id of the item key
    bool carried = false;  // in a bag, a holster or the hand, count above 0
    uint32_t piece = 0;    // the host's id of the piece this thing is (N0644), 0 while it knows none
    bool food = false;     // out: a piece named its spoil
    double spoil = 0.0;    // out: that spoil
};

/**
 * Gives the spoil of each piece of `bearer` to the one carried thing of its kind in `things`, where exactly one piece
 * and one carried thing share that kind; every other thing keeps food false. Returns how many things took a spoil;
 * `ambiguous` counts the kinds of `bearer`'s food that matched more than one piece or more than one carried thing.
 */
uint32_t spoil_match(const std::vector<SpoilPiece>& pieces, uint32_t bearer, std::vector<SpoilThing>& things,
                     uint32_t& ambiguous);

}  // namespace ase::adp::godot
