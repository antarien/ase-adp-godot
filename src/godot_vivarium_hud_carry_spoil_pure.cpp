/**
 * ASE GODOT ADAPTER - THE SPOIL OF THE CARRIED FOOD, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_carry_spoil_pure.cpp
 * @brief       Which carried thing of the led figure takes the spoil of which piece of food
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 19g, see godot_vivarium_hud_carry_spoil_pure.hpp.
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

#include <ase/adp/godot/godot_vivarium_hud_carry_spoil_pure.hpp>

#include <cstddef>
#include <vector>

namespace ase::adp::godot {

uint32_t spoil_match(const std::vector<SpoilPiece>& pieces, uint32_t bearer, std::vector<SpoilThing>& things,
                     uint32_t& ambiguous) {
    ambiguous = 0u;
    for (SpoilThing& thing : things) {
        thing.food = false;
        thing.spoil = 0.0;
    }
    uint32_t named = 0u;
    // THE PIECE PAIRS FIRST (N0644): a carried thing that knows the host's id of its piece takes that piece's share,
    // and the piece is taken out of the pair by kind
    std::vector<bool> used(pieces.size(), false);
    for (SpoilThing& thing : things) {
        if (!thing.carried || thing.piece == 0u) {
            continue;
        }
        for (std::size_t at = 0; at < pieces.size(); ++at) {
            if (!used[at] && pieces[at].bearer == bearer && pieces[at].piece == thing.piece) {
                used[at] = true;
                thing.food = true;
                thing.spoil = pieces[at].spoil;
                ++named;
                break;
            }
        }
    }
    // the rest by kind: only things without an id and pieces no id took
    for (std::size_t index = 0; index < things.size(); ++index) {
        if (!things[index].carried || things[index].piece != 0u) {
            continue;
        }
        const uint32_t kind = things[index].kind;
        // each kind once: the first carried thing of it decides for all of them
        bool seen = false;
        for (std::size_t before = 0; before < index; ++before) {
            seen = seen || (things[before].carried && things[before].piece == 0u && things[before].kind == kind);
        }
        if (seen) {
            continue;
        }
        uint32_t carried = 0u;
        for (const SpoilThing& other : things) {
            carried += other.carried && other.piece == 0u && other.kind == kind ? 1u : 0u;
        }
        uint32_t found = 0u;
        double spoil = 0.0;
        for (std::size_t at = 0; at < pieces.size(); ++at) {
            if (!used[at] && pieces[at].bearer == bearer && pieces[at].kind == kind) {
                ++found;
                spoil = pieces[at].spoil;
            }
        }
        if (found == 0u) {
            continue;
        }
        if (found != 1u || carried != 1u) {
            ++ambiguous;  // no identity on the port pairs them (N0644): no bar rather than another piece's spoil
            continue;
        }
        things[index].food = true;
        things[index].spoil = spoil;
        ++named;
    }
    return named;
}

}  // namespace ase::adp::godot
