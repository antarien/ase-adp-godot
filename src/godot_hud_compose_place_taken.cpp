/**
 * ASE GODOT ADAPTER - HUD COMPOSE PLACE TAKEN
 *
 * @file        godot_hud_compose_place_taken.cpp
 * @brief       VivariumHudPlaces: the areas of VivariumHud a world sign never covers, static and context parts
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 511 and its rule: what stands still never lies under a
 *              sign, what shows by context only stands on free area. static_places gathers every part the frame
 *              draws in every mode that names its layer, context_places every part a mode, a tap or a window adds;
 *              VivariumView::bridge_signs hands both into SignMarkerFrame::taken, and SignMarker::place tests each
 *              sign's tap square against them. Each part is the box its block kept while drawing, shifted onto the
 *              band draw() put the block on: the top band by cover_.head, the bottom band by cover_.hand.
 *              godot_hud_compose_place.cpp answers the rects a tap is asked on; this unit reads those answers and
 *              the drawn boxes, it asks no tap.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    T0442, carrier N0448
 * @created     2026-11-28
 * @modified    2026-11-28
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose_place.hpp>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

void VivariumHudPlaces::static_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out) {
    out.clear();
    ::godot::Rect2 sky;
    bool hidden = true;
    band_place(hud, sky, hidden);
    if (!hidden) {
        out.push_back(sky);
        // the debug switch stands on the top band next to the band's sky place, as hit() asks it there
        ::godot::Rect2 debug = hud.band_.debug_switch();
        debug.position.y += static_cast<float>(hud.cover_.head);
        out.push_back(debug);
        // clock, battery, sun or moon and the lit weather group as the band drew them, on the top band
        const size_t from = out.size();
        hud.band_.places(out);
        for (size_t index = from; index < out.size(); ++index) {
            out[index].position.y += static_cast<float>(hud.cover_.head);
        }
    }
    ::godot::Rect2 arc;
    ::godot::Rect2 needle;
    arc_place(hud, arc, needle, hidden);
    if (!hidden) {
        out.push_back(arc);
        out.push_back(needle);
        // the readout's date, next line and fan as the arc drew them, on the top band
        const size_t from = out.size();
        hud.arc_.readout_places(out);
        for (size_t index = from; index < out.size(); ++index) {
            out[index].position.y += static_cast<float>(hud.cover_.head);
        }
    }
    // the skill rings DCD and ACD with their words on the top band, in every mode that names the layer skill
    if (hud.shows(VivariumHud::LAYER_SKILL)) {
        std::vector<::godot::Rect2> rings;
        hud.rings_.places(rings);
        for (::godot::Rect2& ring : rings) {
            ring.position.y += static_cast<float>(hud.cover_.head);
            out.push_back(ring);
        }
    }
    if (hud.shows(VivariumHud::LAYER_RAIL)) {
        ::godot::Rect2 sign;
        for (size_t index = 0; hud.rail_.sign_place(index, sign); ++index) {
            out.push_back(sign);
        }
        out.push_back(hud.rail_.system_place());
        // the rail's pearl line and its turned word SINAIS as drawn this frame
        hud.rail_.places(out);
        // the states of the body under the signs (U02), placed by the rail's pearl chain this frame
        hud.survival_.state_places(out);
    }
    if (hud.shows(VivariumHud::LAYER_BODY)) {
        hud.survival_.body_places(out);
    }
    ::godot::Rect2 bag;
    bool bag_hidden = true;
    HandThingPlace hand;
    bool hand_hidden = true;
    bottom_places(hud, bag, bag_hidden, hand, hand_hidden);
    if (!bag_hidden) {
        out.push_back(bag);
    }
    if (!hand_hidden) {
        out.push_back(hand.box);
        out.push_back(hand.stow);
        for (const std::pair<std::string, ::godot::Rect2>& verb : hand.verbs) {
            out.push_back(verb.second);
        }
    }
    // the belt's holsters stand on the bottom band while the slots show, held or empty, as hit() asks them there;
    // the hand's dividers, its empty hexagon and its words on the same band, whether it holds a thing or not
    if (hud.shows(VivariumHud::LAYER_INVENTORY) && hud.bars_.band() != GODOT_RSM_BAND_BARS) {
        const size_t from = out.size();
        hud.hand_.places(out);
        hud.belt_.strap_places(out);
        for (size_t index = from; index < out.size(); ++index) {
            out[index].position.y += static_cast<float>(hud.cover_.hand);
        }
        std::vector<std::pair<std::string, ::godot::Rect2>> holsters;
        hud.belt_.holster_places(holsters);
        for (std::pair<std::string, ::godot::Rect2>& holster : holsters) {
            holster.second.position.y += static_cast<float>(hud.cover_.hand);
            out.push_back(holster.second);
        }
    }
    // the debug layer while the debug view shows it: the handle of the closed drawer, the body of the open one
    if (hud.shows(VivariumHud::LAYER_DEBUG)) {
        DebugLayerFrame drawer;
        drawer.open = hud.drawer_open_;
        drawer.tab = hud.debug_tab_;
        drawer.reach = hud.cover_;
        ::godot::Rect2 body;
        out.push_back(hud.debug_.drawer_place(drawer, body) ? body : hud.debug_.handle());
        hud.debug_.line_places(out);
    }
    // the body card CONFORTO over the heat row while it shows
    if (hud.shows(VivariumHud::LAYER_BODY)) {
        hud.survival_.warmth_places(out);
    }
    // the band switch in the gap of the dividers over the hand, while there is a bar to turn to
    ::godot::Rect2 band_switch;
    bool switch_hidden = true;
    uint32_t band_shows = 0;
    band_place(hud, band_switch, switch_hidden, band_shows);
    if (!switch_hidden) {
        out.push_back(band_switch);
    }
    std::vector<ActivityBarPlace> bars;
    bars_places(hud, bars);
    for (const ActivityBarPlace& bar : bars) {
        out.push_back(::godot::Rect2(static_cast<float>(bar.x), static_cast<float>(bar.y), static_cast<float>(bar.w),
                                     static_cast<float>(bar.h)));
    }
}

void VivariumHudPlaces::context_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out) {
    // the fan's chips and the whole focus while it shows: the ring with its ticks and numbers, the head, the rows and
    // the forecast as FocusCluster drew them
    std::vector<ActionFanPlace> fan;
    fan_places(hud, fan);
    for (const ActionFanPlace& chip : fan) {
        out.push_back(chip.rect);
    }
    if (hud.shows(VivariumHud::LAYER_FOCUS)) {
        hud.focus_.places(out);
    }
    // the cut marks of the mode prune and the rows of the tool place of the mode rack
    std::vector<PruneMarkPlace> cuts;
    std::vector<RackToolPlace> rows;
    mode_places(hud, cuts, rows);
    for (const PruneMarkPlace& cut : cuts) {
        out.push_back(cut.rect);
    }
    for (const RackToolPlace& row : rows) {
        out.push_back(row.hit);
    }
    // the events of the trail while the mode arrive shows it
    std::vector<SignMarkerPlace> events;
    event_places(hud, events);
    for (const SignMarkerPlace& event : events) {
        out.push_back(event.rect);
    }
    // the ring of the mode sys and its close target
    ::godot::Rect2 foot;
    bool foot_hidden = true;
    ::godot::Rect2 hold;
    bool hold_hidden = true;
    ::godot::Rect2 close;
    system_places(hud, foot, foot_hidden, hold, hold_hidden, close);
    if (!hold_hidden) {
        out.push_back(hold);
        out.push_back(close);
    }
    // the card of the camp fire at the projected fire while a tap opened it
    hud.survival_.fire_places(out);
    // the rest card at the projected figure, the mark of the air, the spoil ring of the bag's food and the water marks
    // at the brook, while the layer body draws them
    if (hud.shows(VivariumHud::LAYER_BODY)) {
        hud.survival_.mark_places(out);
    }
    // the carried thing under the finger, its shadow and its verdict while a drag has moved
    hud.drag_.places(out);
    // the calendar sheet over its dimmed ground while the mode sky shows it
    if (hud.shows(VivariumHud::LAYER_SKY) && hud.sheet_.ground().has_area()) {
        out.push_back(hud.sheet_.ground());
    }
    // the reading of a single tap, its leader and its words, while a thing is chosen
    hud.select_.places(out);
    // the toast over the hand while it stands, drawn on the bottom band
    ::godot::Rect2 toast;
    if (hud.toast_.place(toast)) {
        toast.position.y += static_cast<float>(hud.cover_.hand);
        out.push_back(toast);
    }
    // the open windows: their outlines, their crosses and their grips
    if (hud.shows(VivariumHud::LAYER_INVENTORY)) {
        hud.window_.body_places(out);
        std::vector<BagThingPlace> pack;
        std::vector<BagThingPlace> pouch;
        ::godot::Rect2 pack_close;
        ::godot::Rect2 pouch_close;
        bool pack_hidden = true;
        bool pouch_hidden = true;
        window_places(hud, pack, pouch, pack_close, pack_hidden, pouch_close, pouch_hidden);
        if (!pack_hidden) {
            out.push_back(pack_close);
        }
        if (!pouch_hidden) {
            out.push_back(pouch_close);
        }
        ::godot::Rect2 pack_grip;
        ::godot::Rect2 pouch_grip;
        grip_places(hud, pack_grip, pack_hidden, pouch_grip, pouch_hidden);
        if (!pack_hidden) {
            out.push_back(pack_grip);
        }
        if (!pouch_hidden) {
            out.push_back(pouch_grip);
        }
    }
}

}  // namespace ase::adp::godot
