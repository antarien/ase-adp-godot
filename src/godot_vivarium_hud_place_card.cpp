/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE MEASURED CARDS AND CHAINS
 *
 * @file        godot_vivarium_hud_place_card.cpp
 * @brief       card_place_lines: the place lines of the pearl chains, Conforto, the skill rings, the plant card, CORPO
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2, see godot_vivarium_hud_place_card.hpp; cut from
 *              VivariumView::note_hud_places (godot_vivarium_hud_place.cpp), which calls it after the sky's parts.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_card.hpp>
#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_line.hpp>

#include <cstddef>
#include <cstdint>
#include <utility>

namespace ase::adp::godot {

void card_place_lines(const VivariumHud& hud, const ::godot::Transform2D& frame, std::vector<std::string>& lines) {
    const std::string none;
    // T03 THE PEARL CHAINS (EXT_2 rows 10, 11, 12): every line piece `chainline key=<chain>_<n>` and every pearl it
    // breaks for `chainbead key=<chain>_<n>`, so the acceptance judges the gap of half a diameter on the drawn chain
    std::vector<std::pair<std::string, ::godot::Rect2>> chain_lines;
    std::vector<std::pair<std::string, ::godot::Rect2>> chain_beads;
    VivariumHudPlaces::chain_places(hud, chain_lines, chain_beads);
    for (const std::pair<std::string, ::godot::Rect2>& piece : chain_lines) {
        lines.push_back(place_line("chainline", UINT32_MAX, piece.first, frame, piece.second));
    }
    for (const std::pair<std::string, ::godot::Rect2>& pearl : chain_beads) {
        lines.push_back(place_line("chainbead", UINT32_MAX, pearl.first, frame, pearl.second));
    }
    // T08 THE CARD CONFORTO (EXT_2 row 9): its box while it shows, keyed by the scale's own verdict on the comfort band
    ::godot::Rect2 warmth;
    bool warmth_outside = false;
    if (VivariumHudPlaces::warmth_place(hud, warmth, warmth_outside)) {
        lines.push_back(place_line("warmth", UINT32_MAX, warmth_outside ? "outside" : "inside", frame, warmth));
    }
    // T13 THE SKILL RINGS (EXT_2 row 204): each ring's square with its word (`skillring index=<n>`, DCD first), so the
    // acceptance reads their heights in the arc's frame units against hud_skill_ring_dcd_y and _acd_y
    std::vector<::godot::Rect2> skill_rings;
    VivariumHudPlaces::skill_ring_places(hud, skill_rings);
    for (size_t index = 0; index < skill_rings.size(); ++index) {
        lines.push_back(place_line("skillring", static_cast<uint32_t>(index), none, frame, skill_rings[index]));
    }
    // T09 THE PLANT CARD (EXT_2 rows 12, 13d): every box of the card (`focuscard index=<n>`), the leader's knee
    // (`focusknee`) and the text middles of both ring numbers (`ringnum key=water|growth`), each point as a box of
    // no size, so the acceptance judges CORPO's distance, the dot off the knee and the one orbit on the drawn card
    std::vector<::godot::Rect2> card;
    ::godot::Vector2 knee;
    ::godot::Vector2 water_number;
    ::godot::Vector2 growth_number;
    bool numbers = false;
    if (VivariumHudPlaces::focus_detail(hud, card, knee, water_number, growth_number, numbers)) {
        for (size_t index = 0; index < card.size(); ++index) {
            lines.push_back(place_line("focuscard", static_cast<uint32_t>(index), none, frame, card[index]));
        }
        lines.push_back(place_line("focusknee", UINT32_MAX, none, frame, ::godot::Rect2(knee, ::godot::Vector2())));
        if (numbers) {
            lines.push_back(place_line("ringnum", UINT32_MAX, "water", frame,
                                       ::godot::Rect2(water_number, ::godot::Vector2())));
            lines.push_back(place_line("ringnum", UINT32_MAX, "growth", frame,
                                       ::godot::Rect2(growth_number, ::godot::Vector2())));
        }
    }
    // Every shown row of CORPO (EXT_2 Anhang A R1): a tap on `bodyrow index=<n>` opens that row's flag alone.
    std::vector<::godot::Rect2> body_rows;
    VivariumHudPlaces::body_row_places(hud, body_rows);
    for (size_t row = 0; row < body_rows.size(); ++row) {
        lines.push_back(place_line("bodyrow", static_cast<uint32_t>(row), none, frame, body_rows[row]));
    }
}

}  // namespace ase::adp::godot
