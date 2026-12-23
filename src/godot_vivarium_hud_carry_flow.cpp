/**
 * ASE GODOT ADAPTER - VIVARIUM HUD CARRY BRIDGE FLOW
 *
 * @file        godot_vivarium_hud_carry_flow.cpp
 * @brief       VivariumCarryBridge::flow - the start places of the things in the pack and the pouch as a row flow
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE place correction K9. The square bag windows of the landscape keep the
 *              things at their drawn size (ContainerDef::drawn_box); the start place of each thing in the pack and
 *              in the pouch is a row flow in their order from the top left of the content, hud_bag_flow_gap between
 *              two of them and between two rows, a new row where the next one would pass the content width, and
 *              never beyond the content's foot. The token places hud_bridge_carry_<n>_x and _y of the portrait
 *              mockup are no template for it. A finger moves each thing afterwards (place_in clamps it into the
 *              content). Called by load() of godot_vivarium_hud_carry_frame.cpp once the carried things stand.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_carry.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <ase/math/math.hpp>

#include <string>

namespace ase::adp::godot {

bool VivariumCarryBridge::flow(const UiTheme& theme, std::string& failed) {
    double gap = 0.0;
    if (!theme.measure("hud_bag_flow_gap", gap)) {
        failed = "hud_bag_flow_gap";
        return false;
    }
    const char* rooms[] = {GODOT_HUD_CONTAINER_PACK, GODOT_HUD_CONTAINER_POUCH};
    for (const char* place : rooms) {
        const ContainerDef& room = same_place(place, GODOT_HUD_CONTAINER_POUCH) ? pouch_room_ : pack_room_;
        double x = 0.0;    // the left edge of the next thing in its row
        double y = 0.0;    // the top of the row
        double row = 0.0;  // the tallest drawn box of the row so far
        for (Carried& thing : carried_) {
            if (!same_place(thing.place, place)) {
                continue;
            }
            const Facts& facts = facts_[thing.facts];
            // k = ik(o, c): the drawn box over the drawing's longer side, the scale place_in clamps with.
            const double k = room.drawn_box(facts.length_cm) / ase::math::max(facts.view_w, facts.view_h);
            const double w = facts.view_w * k;
            const double h = facts.view_h * k;
            if (x > 0.0 && x + w > room.content_width()) {
                x = 0.0;
                y += row + gap;
                row = 0.0;
            }
            const double top = ase::math::max(0.0, ase::math::min(room.content_height() - h, y));
            thing.at = ::godot::Vector2(static_cast<float>(x), static_cast<float>(top));
            x += w + gap;
            row = ase::math::max(row, h);
        }
    }
    return true;
}

}  // namespace ase::adp::godot
