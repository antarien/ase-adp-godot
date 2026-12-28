#pragma once

/**
 * ASE GODOT ADAPTER - HUD SURVIVAL VIEW
 *
 * @file        godot_hud_survival_view.hpp
 * @brief       SurvivalView: the eight survival marks of the HUD, bound, set and drawn as one part of the composition
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, rows U01 to U08 (mockup VIVARIUM_PHASE_08_SURVIVAL_HUD_V1,
 *              s.html 187 to 239). The survival marks are one part of the HUD: they read the body, the fire, the rest,
 *              the air and the food the bridges wrote into the frame, and they draw on two layers of hud.modes:
 *
 *                rail     SurvivalRailStates: the states of the body under the signs on the rail SINAIS (U02,
 *                         s.html 187), on the same wall clock as the rail's fade
 *                body     in the order render() lays them (s.html 239): SurvivalBodyRail, the rail CORPO at the right
 *                         edge (U01); SurvivalWarmthScale, the scale CONFORTO over its heat row (U03); SurvivalFireCard,
 *                         the card of the camp fire (U04); SurvivalRestCard, the card of the resting figure (U05);
 *                         SurvivalAirMark, the mark AR TÓXICO (U06); SurvivalSpoilRing, the ring ESTRAGO of the bag's
 *                         food (U07); SurvivalWaterMark, the drop at the bag (U08), last
 *
 *              VivariumHud holds one SurvivalView, binds it with the other blocks and hands it the frame's survival
 *              records on these two layers; every value is the owner's, written by the bridges, never made here.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-09
 * @version     00.00.04.00008 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_air_mark.hpp>
#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
#include <ase/adp/godot/godot_hud_survival_fire_card.hpp>
#include <ase/adp/godot/godot_hud_survival_rail_states.hpp>
#include <ase/adp/godot/godot_hud_survival_rest_card.hpp>
#include <ase/adp/godot/godot_hud_survival_spoil_ring.hpp>
#include <ase/adp/godot/godot_hud_survival_warmth_scale.hpp>
#include <ase/adp/godot/godot_hud_survival_water_mark.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The survival records of one frame, as the bridges wrote them into VivariumHudFrame. */
struct SurvivalViewFrame {
    const SurvivalBodyFrame* body = nullptr;   // REQUIRED: the figure's body (U01, U02, U03, U08)
    const SurvivalFireFrame* fire = nullptr;   // REQUIRED on the layer body: the camp fire (U04)
    const SurvivalRestFrame* rest = nullptr;   // REQUIRED on the layer body: the figure's rest (U05)
    const SurvivalAirFrame* air = nullptr;     // REQUIRED on the layer body: the rating of the air (U06)
    const SurvivalSpoilFrame* food = nullptr;  // REQUIRED on the layer body: the spoil of the bag's food (U07)
    const SurvivalWaterFrame* water = nullptr; // REQUIRED on the layer body: the water marks' places (U08, EXT_2 13f)
    double elapsed = 0.0;                      // the wall seconds since the view appeared: the fades play on them
    bool still = false;                        // every motion held
    bool all = false;                          // the mode "show everything" (EXT_2 U.0): contextual marks stand too
    bool bag_open = false;                     // the bag window is the one open flag (EXT_2 row 142): the ring names ESTRAGO
    uint32_t level = 0;                        // the perception stage the HUD resolved from flora.skill.v1: the water marks' fill (Z8)
    HandLane thumbs;                           // the resting thumbs (HandSlot::thumbs): the ring's word yields to their discs
};

/** The eight survival marks of the HUD. */
class SurvivalView {
public:
    /** Binds all eight marks from `theme`; false with the missing name. */
    bool bind(const UiTheme& theme, std::string& failed);

    /**
     * The layer rail before its line: the states of `now` set and placed under the signs of `rail` by its pearl
     * chain, each appended to `pearls` (EXT_2 rows 10, 10c); false with the reason.
     */
    /** The body rail CORPO lays its rows on the heights of the left rail's pearls (its signs and the states of `now`,
     *  laid as the rail layer lays them) and its pulse on the left rail's system glyph (Vigilus 16:27); false with
     *  the reason. */
    bool align_body(const SurvivalViewFrame& now, const UiEdgeRail& rail, std::string& failed);

    bool place_states(const SurvivalViewFrame& now, const UiEdgeRail& rail, std::vector<UiEdgeRailPearl>& pearls,
                      std::string& failed);

    /** The layer rail: the states of the body under the signs (U02) at their placed centres; false with the reason. */
    bool draw_states(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now,
                     std::string& failed);

    /**
     * The layer body, first part: every mark of `now` set, then the rail CORPO drawn, the static part at the right
     * edge; false with the reason. draw_context() draws the rest of the layer after it.
     */
    bool draw_body(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now,
                   std::string& failed);

    /**
     * The layer body, second part, in the order of render(): the scale CONFORTO on the heat row's flag, the fire
     * card, the rest card, the air mark, the spoil ring and the water marks at the brook's projected places, the
     * contextual parts. The view tallies them apart from CORPO (EXT_2 T02, R6 rows 292 to 299).
     */
    void draw_context(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now);

    /** True when `point` meets the rest pictogram the layer body drew last (EXT_2 rest card: a tap opens its flag). */
    bool hit_rest(const ::godot::Vector2& point) const;

    /** The square a tap opens the rest flag through (mockup units), the place line `rest`; false while the card is
     *  not drawn (SurvivalRestCard::tap_place). */
    bool rest_place(::godot::Rect2& out) const;

    /** True with the row's place among the shown rows in `row` when `point` meets a shown row of the rail CORPO the
     *  layer body drew last (EXT_2 Anhang A R1: a tap on a row's pictogram opens that row's flag alone, its bar, word
     *  and number). */
    bool hit_body(const ::godot::Vector2& point, uint32_t& row) const;

    /** True when `point` meets the air glyph the layer body drew last (EXT_2 Anhang A R1: a tap opens its flag). */
    bool hit_air(const ::godot::Vector2& point) const;

    /** True when `point` meets a water drop the layer body drew last (EXT_2 Anhang A R1: a tap opens their flag). */
    bool hit_water(const ::godot::Vector2& point) const;

    /** Appends the targets of the body rail's shown rows (CORPO), static parts a world sign never covers (EXT_2). */
    void body_places(std::vector<::godot::Rect2>& out) const;

    /** The target of the body rail's shown row at place `index` as last drawn (SurvivalBodyRail::row_place), the
     *  rect hit_body() asks; false past the last shown row. */
    bool body_row_place(size_t index, ::godot::Rect2& out) const;

    /** Appends the body rail's pearl chain as last drawn (SurvivalBodyRail::chain, T03): its line pieces and the
     *  boxes of the symbols the line breaks for. */
    void body_chain(std::vector<::godot::Rect2>& lines, std::vector<::godot::Rect2>& beads) const;

    /** Appends the squares of the states placed on the rail SINAIS this frame, static parts a world sign never covers. */
    void state_places(std::vector<::godot::Rect2>& out) const;

    /** Appends the box of the body card CONFORTO while it shows, a part a world sign never covers. */
    void warmth_places(std::vector<::godot::Rect2>& out) const;

    /** The box of the body card CONFORTO as last drawn and the scale's verdict whether the felt temperature lies
     *  outside the comfort band (T08); false while the card is hidden. */
    bool warmth_place(::godot::Rect2& card, bool& outside) const;

    /** Appends the boxes of the camp fire's card as last drawn at the projected fire, a context part a world sign never
     *  covers. */
    void fire_places(std::vector<::godot::Rect2>& out) const;

    /** Appends the boxes of the rest card at the projected figure, the air mark, the spoil ring and the water marks at
     *  the brook as last drawn, context parts a world sign never covers. */
    void mark_places(std::vector<::godot::Rect2>& out) const;

    /** Appends the boxes of the water marks alone as last drawn, at the vessels and every hud_survival_water_spacing_m
     *  along the brook (EXT_2 rows 13f and 133, T10). */
    void water_places(std::vector<::godot::Rect2>& out) const;

private:
    SurvivalBodyRail body_;     // the body rail CORPO at the right edge (U01, mockup VIVARIUM_PHASE_08 S1)
    SurvivalWarmthScale warmth_;// the scale CONFORTO over the rail's heat row (U03, mockup VIVARIUM_PHASE_08 S3)
    SurvivalRailStates states_; // the states of the body under the signs on the rail SINAIS (U02, mockup VIVARIUM_PHASE_08 S2)
    SurvivalFireCard fire_;     // the card of the camp fire on its leader from the hearth (U04, mockup VIVARIUM_PHASE_08 S4)
    SurvivalRestCard rest_;     // the card of the resting figure on its leader from the figure (U05, mockup VIVARIUM_PHASE_08 S5)
    SurvivalAirMark air_;       // the mark AR TÓXICO in the sky band under the wind (U06, mockup VIVARIUM_PHASE_08 S6)
    SurvivalSpoilRing food_;    // the ring ESTRAGO around the food of the bag (U07, mockup VIVARIUM_PHASE_08 S7)
    SurvivalWaterMark water_;   // the drops at the brook, ÁGUA TURVA while poisoned (U08, mockup VIVARIUM_PHASE_08 S8, EXT_2 13f)
};

}  // namespace ase::adp::godot
