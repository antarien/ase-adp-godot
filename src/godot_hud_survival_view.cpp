/**
 * ASE GODOT ADAPTER - HUD SURVIVAL VIEW
 *
 * @file        godot_hud_survival_view.cpp
 * @brief       Binds, sets and draws the eight survival marks of the HUD on the layers rail and body
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, rows U01 to U08, see godot_hud_survival_view.hpp.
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

#include <ase/adp/godot/godot_hud_survival_view.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

namespace ase::adp::godot {

bool SurvivalView::bind(const UiTheme& theme, std::string& failed) {
    return body_.bind(theme, failed) && warmth_.bind(theme, failed) && states_.bind(theme, failed) &&
           fire_.bind(theme, failed) && rest_.bind(theme, failed) && air_.bind(theme, failed) &&
           food_.bind(theme, failed) && water_.bind(theme, failed);
}

bool SurvivalView::place_states(const SurvivalViewFrame& now, const UiEdgeRail& rail,
                                std::vector<UiEdgeRailPearl>& pearls, std::string& failed) {
    if (now.body == nullptr) {
        failed = "SurvivalViewFrame.body";
        return false;
    }
    // The states of the body stand under the signs on the same rail (s.html 187), placed by its pearl chain
    // (EXT_2 rows 10, 10c) before the rail draws its line around them.
    if (!states_.set(*now.body, failed)) {
        return false;
    }
    states_.place(rail, pearls);
    return true;
}

bool SurvivalView::align_body(const SurvivalViewFrame& now, const UiEdgeRail& rail, std::string& failed) {
    // CORPO takes its two bounds from the left rail (Jan 16:55, Vigilus 16:58): first pearl above, system glyph below;
    // the pearls are laid here as the rail layer lays them, so the heights hold whichever layer draws first
    std::vector<UiEdgeRailPearl> pearls;
    rail.pearls(pearls);
    if (!place_states(now, rail, pearls, failed)) {
        return false;
    }
    std::vector<double> heights;
    heights.reserve(pearls.size());
    for (const UiEdgeRailPearl& pearl : pearls) {
        heights.push_back(pearl.y);
    }
    body_.align(heights, rail.system_y());
    return true;
}

bool SurvivalView::draw_states(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now,
                               std::string& failed) {
    if (now.body == nullptr) {
        failed = "SurvivalViewFrame.body";
        return false;
    }
    // The states fade in on the clock of the signs, at the places place_states() laid this frame.
    states_.draw(canvas, frame, now.elapsed, now.still);
    return true;
}

bool SurvivalView::draw_body(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now,
                             std::string& failed) {
    if (now.body == nullptr || now.fire == nullptr || now.rest == nullptr || now.air == nullptr ||
        now.food == nullptr || now.water == nullptr) {
        failed = "SurvivalViewFrame: body, fire, rest, air, food and water";
        return false;
    }
    // The body rail on the same wall clock as the rail of signs: its rows fade in after the view appeared.
    // The scale CONFORTO hangs over the heat row on its leader and fades in with it (s.html corpo); the card of
    // the camp fire follows it, as render() lays fireCard(st) right after corpo(st) (s.html 239), and the card of
    // the resting figure after the fire, as render() lays rest(st) right after fireCard(st), and the mark of
    // the air after the rest, as render() lays air(st) right after rest(st), and the spoil ring of the bag's food
    // after the air, as render() lays food(st) right after air(st), and the water mark after the food, as
    // render() lays water(st) last; it reads the same sign poison of the body the rail SINAIS draws, and stands at
    // the brook's places the water bridge projected this frame (EXT_2 row 13f).
    // EXT_2 ANHANG A R1: the words of the air and the water stand in their flag, or in "show everything" (U.0)
    SurvivalAirFrame air = *now.air;
    air.opened = air.opened || now.all;
    SurvivalWaterFrame water = *now.water;
    water.opened = water.opened || now.all;
    water.level = now.level;  // Z8: the stage ase-skill filed picks the drop's fill
    // CONFORTO hangs on the heat row (s.html corpo): it opens with the heat row's own flag, never with a tap on
    // another row of the rail (operator order 2026-11-30: one tap, one flag)
    if (!body_.set(*now.body, now.all, failed)) {
        return false;
    }
    SurvivalBodyFrame heat = *now.body;
    heat.opened = body_.heat_open();
    if (!warmth_.set(heat, now.all, failed) || !fire_.set(*now.fire, failed) ||
        !rest_.set(*now.rest, failed) || !air_.set(air, failed) || !food_.set(*now.food, now.bag_open || now.all, failed) ||
        !water_.set(*now.body, water, failed)) {
        return false;
    }
    // Only the rail CORPO is the static part: CONFORTO opens with the heat row's flag (EXT_2 row 9, "Ebene body,
    // kontextabhaengig"), so draw_context() draws it, outside the tally of CORPO (run 20261130-094140: its card at
    // x 561 widened CORPO's whole to the plant panel's text, R6 294)
    body_.draw(canvas, frame, now.elapsed, now.still);
    return true;
}

void SurvivalView::draw_context(UiPen& canvas, const ::godot::Transform2D& frame, const SurvivalViewFrame& now) {
    // The marks set by draw_body() this frame, CONFORTO first, in the order of render() (s.html 239).
    warmth_.draw(canvas, frame, now.elapsed, now.still);
    fire_.draw(canvas, frame, now.elapsed, now.still);
    rest_.draw(canvas, frame, now.elapsed, now.still);
    air_.draw(canvas, frame, now.elapsed, now.still);
    food_.draw(canvas, frame, now.elapsed, now.still, now.thumbs);
    water_.draw(canvas, frame, now.elapsed, now.still);
}

bool SurvivalView::hit_rest(const ::godot::Vector2& point) const {
    return rest_.hit(point);
}

bool SurvivalView::rest_place(::godot::Rect2& out) const {
    return rest_.tap_place(out);
}

bool SurvivalView::hit_body(const ::godot::Vector2& point, uint32_t& row) const {
    int32_t index = 0;
    if (!body_.hit_row(point, index)) {
        return false;
    }
    row = static_cast<uint32_t>(index);
    return true;
}

bool SurvivalView::hit_air(const ::godot::Vector2& point) const {
    return air_.hit(point);
}

bool SurvivalView::hit_water(const ::godot::Vector2& point) const {
    return water_.hit(point);
}

void SurvivalView::body_places(std::vector<::godot::Rect2>& out) const {
    ::godot::Rect2 row;
    for (size_t index = 0; body_.row_place(index, row); ++index) {
        out.push_back(row);
    }
    body_.places(out);
}

bool SurvivalView::body_row_place(size_t index, ::godot::Rect2& out) const {
    return body_.row_place(index, out);
}

void SurvivalView::body_chain(std::vector<::godot::Rect2>& lines, std::vector<::godot::Rect2>& beads) const {
    body_.chain(lines, beads);
}

void SurvivalView::state_places(std::vector<::godot::Rect2>& out) const {
    states_.places(out);
}

void SurvivalView::warmth_places(std::vector<::godot::Rect2>& out) const {
    ::godot::Rect2 card;
    if (warmth_.place(card)) {
        out.push_back(card);
    }
}

bool SurvivalView::warmth_place(::godot::Rect2& card, bool& outside) const {
    outside = warmth_.outside();
    return warmth_.place(card);
}

void SurvivalView::fire_places(std::vector<::godot::Rect2>& out) const {
    fire_.places(out);
}

void SurvivalView::mark_places(std::vector<::godot::Rect2>& out) const {
    rest_.places(out);
    air_.places(out);
    food_.places(out);
    water_.places(out);
}

void SurvivalView::water_places(std::vector<::godot::Rect2>& out) const {
    water_.places(out);
}

}  // namespace ase::adp::godot
