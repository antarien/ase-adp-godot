/**
 * ASE GODOT ADAPTER - HUD CONTEXT EVERY
 *
 * @file        godot_hud_context_every.cpp
 * @brief       Fills the game state of the debug view "show everything" from the rules of the start configuration
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0, see godot_hud_context_every.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-28
 * @modified    2026-11-28
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_context_every.hpp>

namespace ase::adp::godot {

namespace {

// adds `name` to `names` unless it is empty or already there
void add_once(std::vector<std::string>& names, const std::string& name) {
    if (name.empty()) {
        return;
    }
    for (const std::string& held : names) {
        if (held == name) {
            return;
        }
    }
    names.push_back(name);
}

}  // namespace

void context_every(const HudContextSpec& spec, HudGameState& state) {
    state.place_selected = true;
    for (const HudSignSpec& sign : spec.signs) {
        add_once(state.signs, sign.name);
        add_once(state.marks, sign.alert_when);
        for (const std::string& mark : sign.offer_when) {
            add_once(state.marks, mark);
        }
    }
    for (const HudToolSpec& tool : spec.tools) {
        for (const std::string& mark : tool.marks_required) {
            add_once(state.marks, mark);
        }
        add_once(state.possessed, tool.has);
    }
}

}  // namespace ase::adp::godot
