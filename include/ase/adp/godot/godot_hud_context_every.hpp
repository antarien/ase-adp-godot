#pragma once

/**
 * ASE GODOT ADAPTER - HUD CONTEXT EVERY
 *
 * @file        godot_hud_context_every.hpp
 * @brief       The game state of the debug view "show everything": every sign, every mark, every item, a patch chosen
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0 (Vorab: Debug-Ansicht "alles zeigen", test case T02): the
 *              debug tab TUDO puts the view into the mode the start configuration names for it (hud.modes.all, the
 *              layers of every play mode beside the full-screen panels arrive, sky, system and rack). In that mode
 *              VivariumHud::resolve hands the ContextResolver a state filled from the rules themselves, so the
 *              resolver lays every sign of hud.signs with its offer, every tool of hud.focus.fan and every layer at
 *              once, and the drawn parts (`debug place part=...`) can be paired for overlap.
 *
 *              THE RULES FILL IT, NEVER A LIST OF THIS FILE: the reported signs are the names of hud.signs, the marks
 *              are every mark a tool requires, a sign alerts by or an offer waits for, the items are every item a tool
 *              needs. A sign, a tool or a mark the configuration gains shows in this view without a line here.
 *
 *              NO GODOT TYPE, so the host test drives it with the start rules (test_godot_hud_context_resolver.cpp).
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

#include <ase/adp/godot/godot_hud_context_resolver.hpp>

namespace ase::adp::godot {

/**
 * Fills `state` for the debug view "show everything" from `spec`: every sign reported, a patch chosen, every mark a
 * tool, an alert or an offer of the rules names held, every item a tool needs in possession. The marks and items the
 * state held stay; none is added twice.
 */
void context_every(const HudContextSpec& spec, HudGameState& state);

}  // namespace ase::adp::godot
