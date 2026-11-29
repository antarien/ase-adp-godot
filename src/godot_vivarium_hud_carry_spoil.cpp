/**
 * ASE GODOT ADAPTER - VIVARIUM HUD CARRY BRIDGE, THE SPOIL OF EACH PIECE OF FOOD
 *
 * @file        godot_vivarium_hud_carry_spoil.cpp
 * @brief       VivariumCarryBridge::engine_spoil - the spoil ase-entropy lays on each carried piece of food
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 19g (Jan 27.11. 18:09): a tapped thing in the bag window
 *              carries condition bar 1 with its number, the spoil of a piece of food, the wear of every other.
 *
 *              THE CHAIN. ase-equipment lays every piece of food into the bag of its bearer (HUB_EQP_ITEM with
 *              HUB_EQP_ITEM_FOOD_KG), ase-entropy rots it by the temperature it lies at (EntropyFoodDcySystem,
 *              Coordination) and writes ENT_FOOD_ROT_LEVEL under the piece (EntropyFoodHubWrtSystem,
 *              Dissemination), ase-pl-avatar lays it as spoil on the gear record (AvatarHostGearExptSystem,
 *              Production), figure_gear_of reads it into VivariumFigureGearView::spoil, and this unit hands it each
 *              snapshot to the carried thing of the led figure; the bag window draws it (BagContents::draw).
 *
 *              THE PAIR. The port lays the pieces of every figure; only those whose bearer is the led figure count,
 *              and only a thing that figure carries takes one (spoil_match, godot_vivarium_hud_carry_spoil_pure.cpp).
 *              The carried thing knows no object id of its piece, so where two pieces or two carried things share a
 *              kind no pair is certain: none of them draws a bar and the view marks the gap (GAP_PIECE, N0644).
 *
 *              THE WEAR. No owner keeps the wear of a piece that is no food (register N0643, ase-equipment): such a
 *              thing carries no condition and draws no bar, and the view marks the gap on the edge of the bridge
 *              (VivariumView::open_gap with GAP_WEAR).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0643 (wear per carried piece, ase-equipment), N0644 (no piece identity on the gear port)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_carry.hpp>
#include <ase/adp/godot/godot_host_figure_view.hpp>
#include <ase/adp/godot/godot_vivarium_hud_carry_spoil_pure.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

uint32_t VivariumCarryBridge::engine_spoil(const std::vector<VivariumFigureGearView>& gear, uint32_t bearer,
                                           uint32_t& ambiguous) {
    // every snapshot names the spoil anew: a thing whose piece left the gear port carries none again
    std::vector<SpoilPiece> pieces;
    for (const VivariumFigureGearView& piece : gear) {
        if (piece.food) {
            pieces.push_back(SpoilPiece{piece.bearer, piece.kind, piece.spoil});
        }
    }
    std::vector<SpoilThing> things;
    things.reserve(carried_.size());
    for (const Carried& thing : carried_) {
        SpoilThing view;
        view.kind = ase::kernel::KernelEmbeddedHost::name_id(facts_[thing.facts].id.c_str());
        // carried: on the body (a bag, a holster, the hand), never on the ground or at the tool place
        view.carried = thing.count > 0 && !thing.rack && !same_place(thing.place, GODOT_HUD_PLACE_GROUND);
        things.push_back(view);
    }
    const uint32_t named = spoil_match(pieces, bearer, things, ambiguous);
    for (std::size_t index = 0; index < carried_.size(); ++index) {
        carried_[index].food = things[index].food;
        carried_[index].spoil = things[index].spoil;
    }
    return named;
}

}  // namespace ase::adp::godot
