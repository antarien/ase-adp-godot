/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES
 *
 * @file        godot_vivarium_hud_place.cpp
 * @brief       VivariumView - the places a tap reaches the HUD through, logged as lines whenever they change
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5 and 06.11: after each drawn frame (godot_vivarium_hud.cpp:
 *              VivariumView::draw_hud) the view names, in logical pixels, every place the window acceptance taps
 *              or holds: the debug switch on the sky band, the handle or the fold and every chip of the open
 *              debug drawer, the system glyph at the foot of the rail and the ring of the mode sys (Reiniciar),
 *              and the stand of the birch beside its trunk, which a tap selects the tree through (ACT_TREE opens
 *              the mode focus, whose edge the view logs as "hud mode=focus place=N"), and the play chip of the
 *              trail, which a tap leaves the mode arrive through (the edge "hud mode=rest"), the hand's verb chips, the cut
 *              marks of the mode prune, the rows of the mode rack, the markers of the signs, the signs on the rail,
 *              the event rows of the trail and the things on the ground. A set is written as its changes
 *              (register B1448): the lines that came, the lines that went as "debug place gone part=...", and
 *              "debug place end count=N came=A gone=G held=H"; place_set in vivarium_acceptance.py rebuilds the
 *              whole set from them. The HUD is the one source of
 *              these places: each comes from the same rect its hit() asks (godot_hud_compose_place.cpp).
 *              The activity bars stand among them (MIG_ASE_SKILL_RSM B6), and the brook's place, a search of its
 *              own over the terrain, stands in godot_vivarium_hud_place_brook.cpp; how each line is written
 *              (place_line, drawn_line, place_part) stands in godot_vivarium_hud_place_line.cpp. Beside the taps the
 *              sky's measured parts stand here too: the weather group (T07) in this file; the SURA date and its fan
 *              (T06), the ends of the three rings with the room kept round the frames per second (T05) and the
 *              calendar sheet of the mode sky (List 1.4 row Z123) in godot_vivarium_hud_place_sky.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-03
 * @version     00.00.42.00052 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_brook.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_line.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_sky.hpp>
#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

void VivariumView::note_hud_places() {
    // The places a tap reaches the debug layer, Reiniciar and the tree through, in logical pixels: the switch on
    // the band, the handle or the fold and every chip of the open drawer; the system glyph at the foot of the
    // rail, which a long press opens the mode sys with, and in that mode the ring held for Reiniciar; the stand
    // of the birch beside its trunk, which a tap selects the tree through while the mode lays the tree, and the
    // trunk itself while the mode lays it (sap and plug, `trunk`), which a tap bores or pegs; the play
    // chip of the trail, which a tap leaves the mode arrive through while the trail stands; the sky band's rect,
    // which a tap opens and closes the sky sheet through, and while the sheet stands every hourglass chip (`glass
    // key=<factor>`), which a tap sets the pace through; the bag icon's disc, which a tap opens the pack
    // through; the box round the thing in hand, which a hold pours a can through, its stow button and its verb chips (`verb
    // key=<verb>`); every chip of the fan in focus, `rack` where the tool has no item and `take` where it has one;
    // in the mode prune every cut mark (`cut index=<internode>`), in the mode rack every row of the tool place
    // (`row key=<item>`, the item id, since the thing keys k<N> name no tool); while the markers show, every
    // marker's tap target (`sign index=<sign>`), which hit() asks before the tree, so the tree's stand ends where
    // one begins; in the mode focus the square round the ring (`focus`), the one way back to rest, since a tap on
    // the birch there selects it again and opens no edge; while the rail shows, the target of each of its signs
    // (`rail index=<sign>`), which opens that sign; in the mode arrive each event row of the trail (`event
    // index=<sign>`, no index where the row rests the view); and while the mode lays the world's hits, the padded
    // box of each thing on the ground (`ground key=<item>`), which a tap picks up; in the mode water the middle of
    // the brook's line (`brook`), which a tap fills the can of the hand at; and the figure's controls of Phase 07
    // (`cam_mode`, `stick`, `orbit`, `zoom`, `figure index=<object>`, `soul index=<object> key=self|ai`). The view
    // is the one source of these places; the window acceptance taps and holds where these lines name them.
    // While the bag layer shows, every activity bar (`bars index=<action>`, `key=lit` on the lit ones) is one more
    // place: a hold there lights every bar of its action and shows their sum (MIG_ASE_SKILL_RSM B6).
    ::godot::Rect2 debug_switch;
    std::vector<DebugLayerChip> chips;
    std::string failed;
    if (!VivariumHudPlaces::debug_places(hud_state_.hud_, hud_state_.hud_now_, debug_switch, chips, failed)) {
        fail_hud("debug places " + failed);
        return;
    }
    ::godot::Rect2 foot;
    ::godot::Rect2 ring;
    ::godot::Rect2 close;
    bool foot_hidden = true;
    bool ring_hidden = true;
    VivariumHudPlaces::system_places(hud_state_.hud_, foot, foot_hidden, ring, ring_hidden, close);
    ::godot::Rect2 tree;
    bool tree_hidden = true;
    VivariumHudPlaces::tree_place(hud_state_.hud_, hud_state_.hud_now_, tree, tree_hidden);
    ::godot::Rect2 trunk;
    bool trunk_hidden = true;
    VivariumHudPlaces::trunk_place(hud_state_.hud_, hud_state_.hud_now_, trunk, trunk_hidden);
    ::godot::Rect2 play;
    bool play_hidden = true;
    VivariumHudPlaces::arrive_place(hud_state_.hud_, play, play_hidden);
    ::godot::Rect2 sky;
    bool sky_hidden = true;
    VivariumHudPlaces::band_place(hud_state_.hud_, sky, sky_hidden);
    ::godot::Rect2 arc;
    ::godot::Rect2 needle;
    bool arc_hidden = true;
    VivariumHudPlaces::arc_place(hud_state_.hud_, arc, needle, arc_hidden);
    ::godot::Rect2 bag;
    bool bag_hidden = true;
    HandThingPlace hand;
    bool hand_hidden = true;
    VivariumHudPlaces::bottom_places(hud_state_.hud_, bag, bag_hidden, hand, hand_hidden);
    std::vector<ActivityBarPlace> bars;
    VivariumHudPlaces::bars_places(hud_state_.hud_, bars);
    ::godot::Rect2 band_switch;
    bool band_hidden = true;
    uint32_t band_shows = GODOT_RSM_BAND_SLOTS;
    VivariumHudPlaces::band_place(hud_state_.hud_, band_switch, band_hidden, band_shows);
    // The places a drag is carried to on the bottom band, while it shows: the hand's drop square and both holsters.
    // DragLayer::aim asks them at the finger less cover.hand, so they stand that far down in the middle band's frame.
    std::vector<std::pair<std::string, ::godot::Rect2>> drops;
    if (!bag_hidden) {
        drops.emplace_back(GODOT_HUD_PLACE_HAND, hud_state_.hud_.drag().hand_drop());
        hud_state_.hud_.belt().holster_places(drops);
        for (std::pair<std::string, ::godot::Rect2>& drop : drops) {
            drop.second.position.y += static_cast<float>(hud_state_.hud_now_.cover.hand);
        }
    }
    std::vector<ActionFanPlace> fan;
    VivariumHudPlaces::fan_places(hud_state_.hud_, fan);
    ::godot::Rect2 ring_focus;
    bool focus_hidden = true;
    VivariumHudPlaces::focus_place(hud_state_.hud_, ring_focus, focus_hidden);
    std::vector<PruneMarkPlace> cuts;
    std::vector<RackToolPlace> rows;
    VivariumHudPlaces::mode_places(hud_state_.hud_, cuts, rows);
    std::vector<SignMarkerPlace> signs;
    VivariumHudPlaces::sign_places(hud_state_.hud_, signs);
    std::vector<SignMarkerPlace> rail;
    VivariumHudPlaces::rail_places(hud_state_.hud_, rail);
    std::vector<SignMarkerPlace> events;
    VivariumHudPlaces::event_places(hud_state_.hud_, events);
    std::vector<GroundThingPlace> ground;
    VivariumHudPlaces::ground_places(hud_state_.hud_, ground);
    std::vector<BagThingPlace> pack;
    std::vector<BagThingPlace> pouch;
    ::godot::Rect2 pack_close;
    ::godot::Rect2 pouch_close;
    bool pack_hidden = true;
    bool pouch_hidden = true;
    VivariumHudPlaces::window_places(hud_state_.hud_, pack, pouch, pack_close, pack_hidden, pouch_close, pouch_hidden);
    ::godot::Rect2 pack_grip;
    ::godot::Rect2 pouch_grip;
    bool pack_grip_hidden = true;
    bool pouch_grip_hidden = true;
    VivariumHudPlaces::grip_places(hud_state_.hud_, pack_grip, pack_grip_hidden, pouch_grip, pouch_grip_hidden);
    ::godot::Rect2 tool_rack;
    const bool rack_shown = VivariumHudPlaces::rack_place(hud_state_.hud_, tool_rack);
    const std::string none;
    std::vector<std::string> lines;
    lines.push_back(place_line("switch", UINT32_MAX, none, hud_state_.hud_frame_, debug_switch));
    if (!foot_hidden) {
        lines.push_back(place_line("system", UINT32_MAX, none, hud_state_.hud_frame_, foot));
    }
    if (!ring_hidden) {
        lines.push_back(place_line("ring", UINT32_MAX, none, hud_state_.hud_frame_, ring));
        lines.push_back(place_line("close", UINT32_MAX, none, hud_state_.hud_frame_, close));  // the one way out of the mode sys
    }
    if (!tree_hidden) {
        lines.push_back(place_line("tree", UINT32_MAX, none, hud_state_.hud_frame_, tree));
    }
    if (!trunk_hidden) {
        lines.push_back(place_line("trunk", UINT32_MAX, none, hud_state_.hud_frame_, trunk));  // a tap here bores or pegs it
    }
    if (!play_hidden) {
        lines.push_back(place_line("play", UINT32_MAX, none, hud_state_.hud_frame_, play));
    }
    if (!sky_hidden) {
        lines.push_back(place_line("sky", UINT32_MAX, none, hud_state_.hud_frame_, sky));
    }
    if (!arc_hidden) {
        lines.push_back(place_line(GODOT_ARC_PLACE_ARC, UINT32_MAX, none, hud_state_.hud_frame_, arc));  // a tap here opens the sky sheet
        lines.push_back(place_line(GODOT_ARC_PLACE_NEEDLE, UINT32_MAX, none, hud_state_.hud_frame_, needle));  // the fixed needle
    }
    if (!bag_hidden) {
        lines.push_back(place_line("bag", UINT32_MAX, none, hud_state_.hud_frame_, bag));
    }
    if (!hand_hidden) {
        lines.push_back(place_line("hand", UINT32_MAX, none, hud_state_.hud_frame_, hand.box));  // a hold here pours a can in hand
        lines.push_back(place_line("stow", UINT32_MAX, none, hud_state_.hud_frame_, hand.stow));  // a tap here puts it away
        for (const std::pair<std::string, ::godot::Rect2>& verb : hand.verbs) {
            lines.push_back(place_line("verb", UINT32_MAX, verb.first, hud_state_.hud_frame_, verb.second));  // chooses the verb
        }
    }
    for (const ActivityBarPlace& bar : bars) {
        // A hold here lights every bar of the action (index) and shows their sum; key=lit marks the lit ones (B6).
        const ::godot::Rect2 rect(static_cast<float>(bar.x), static_cast<float>(bar.y), static_cast<float>(bar.w),
                                  static_cast<float>(bar.h));
        lines.push_back(place_line("bars", bar.action, bar.lit ? std::string("lit") : none, hud_state_.hud_frame_, rect));
    }
    // The band switch (operator order 2026-11-25): a tap here turns the bottom band; key names what it shows now,
    // index its GODOT_RSM_BAND_* value, so the acceptance reads the content before and after the tap.
    if (!band_hidden) {
        lines.push_back(place_line("band", band_shows,
                                   band_shows == GODOT_RSM_BAND_BARS ? std::string("bars") : std::string("slots"),
                                   hud_state_.hud_frame_, band_switch));
    }
    // The weather group of the sky band while it shows (EXT_2 row 5a, T07): it comes with a change of the kind or of
    // the wind as written and goes after rise, hold and fade; key=<kind>_<wind> names the weather that lit it.
    ::godot::Rect2 weather;
    std::string weather_key;
    bool weather_hidden = true;
    VivariumHudPlaces::weather_place(hud_state_.hud_, weather, weather_key, weather_hidden);
    if (!weather_hidden) {
        lines.push_back(place_line("weather", UINT32_MAX, weather_kind(weather_key), hud_state_.hud_frame_, weather));
    }
    // The set names the kind; the wind step stands in its own line at each change and rewrites no set (B1372).
    const std::string said = weather_line(!weather_hidden, weather_key, hud_state_.hud_weather_);
    if (!said.empty()) {
        note(::godot::String::utf8(said.c_str()));
    }
    // The sky's measured parts: the SURA date and its fan (T06), the ring ends and the room kept round the frames per
    // second (T05), the calendar sheet while the mode sky shows it (List 1.4 row Z123), godot_vivarium_hud_place_sky.cpp
    sky_place_lines(hud_state_.hud_, hud_state_.hud_frame_, lines);
    // T03 THE PEARL CHAINS (EXT_2 rows 10, 11, 12): every line piece `chainline key=<chain>_<n>` and every pearl it
    // breaks for `chainbead key=<chain>_<n>`, so the acceptance judges the gap of half a diameter on the drawn chain
    std::vector<std::pair<std::string, ::godot::Rect2>> chain_lines;
    std::vector<std::pair<std::string, ::godot::Rect2>> chain_beads;
    VivariumHudPlaces::chain_places(hud_state_.hud_, chain_lines, chain_beads);
    for (const std::pair<std::string, ::godot::Rect2>& piece : chain_lines) {
        lines.push_back(place_line("chainline", UINT32_MAX, piece.first, hud_state_.hud_frame_, piece.second));
    }
    for (const std::pair<std::string, ::godot::Rect2>& pearl : chain_beads) {
        lines.push_back(place_line("chainbead", UINT32_MAX, pearl.first, hud_state_.hud_frame_, pearl.second));
    }
    // T08 THE CARD CONFORTO (EXT_2 row 9): its box while it shows, keyed by the scale's own verdict on the comfort band
    ::godot::Rect2 warmth;
    bool warmth_outside = false;
    if (VivariumHudPlaces::warmth_place(hud_state_.hud_, warmth, warmth_outside)) {
        lines.push_back(place_line("warmth", UINT32_MAX, warmth_outside ? "outside" : "inside", hud_state_.hud_frame_,
                                   warmth));
    }
    for (const std::pair<std::string, ::godot::Rect2>& drop : drops) {
        lines.push_back(place_line("drop", UINT32_MAX, drop.first, hud_state_.hud_frame_, drop.second));  // a drag carried here
    }
    for (const ActionFanPlace& chip : fan) {
        lines.push_back(place_line(chip.act.rack ? "rack" : "take", chip.act.tool, none, hud_state_.hud_frame_, chip.rect));
    }
    if (!focus_hidden) {
        lines.push_back(place_line("focus", UINT32_MAX, none, hud_state_.hud_frame_, ring_focus));  // a tap here goes to rest
    }
    // T10 THE WORLD-ANCHORED MARKS (EXT_2 rows 16, 13f, 133): every box of the fire's card (`firecard index=<n>`,
    // none without a tap on the fire) and every water mark (`watermark index=<n>`), so the acceptance judges at the
    // drawn marks that the card stays shut at rest and every mark keeps the free area
    std::vector<::godot::Rect2> fire_card;
    std::vector<::godot::Rect2> water_marks;
    VivariumHudPlaces::world_marks(hud_state_.hud_, fire_card, water_marks);
    for (size_t index = 0; index < fire_card.size(); ++index) {
        lines.push_back(place_line("firecard", static_cast<uint32_t>(index), none, hud_state_.hud_frame_,
                                   fire_card[index]));
    }
    for (size_t index = 0; index < water_marks.size(); ++index) {
        lines.push_back(place_line("watermark", static_cast<uint32_t>(index), none, hud_state_.hud_frame_,
                                   water_marks[index]));
    }
    // T13 THE SKILL RINGS (EXT_2 row 204): each ring's square with its word (`skillring index=<n>`, DCD first), so the
    // acceptance reads their heights in the arc's frame units against hud_skill_ring_dcd_y and _acd_y
    std::vector<::godot::Rect2> skill_rings;
    VivariumHudPlaces::skill_ring_places(hud_state_.hud_, skill_rings);
    for (size_t index = 0; index < skill_rings.size(); ++index) {
        lines.push_back(place_line("skillring", static_cast<uint32_t>(index), none, hud_state_.hud_frame_,
                                   skill_rings[index]));
    }
    // T09 THE PLANT CARD (EXT_2 rows 12, 13d): every box of the card (`focuscard index=<n>`), the leader's knee
    // (`focusknee`) and the text middles of both ring numbers (`ringnum key=water|growth`), each point as a box of
    // no size, so the acceptance judges CORPO's distance, the dot off the knee and the one orbit on the drawn card
    std::vector<::godot::Rect2> card;
    ::godot::Vector2 knee;
    ::godot::Vector2 water_number;
    ::godot::Vector2 growth_number;
    bool numbers = false;
    if (VivariumHudPlaces::focus_detail(hud_state_.hud_, card, knee, water_number, growth_number, numbers)) {
        for (size_t index = 0; index < card.size(); ++index) {
            lines.push_back(place_line("focuscard", static_cast<uint32_t>(index), none, hud_state_.hud_frame_,
                                       card[index]));
        }
        lines.push_back(place_line("focusknee", UINT32_MAX, none, hud_state_.hud_frame_,
                                   ::godot::Rect2(knee, ::godot::Vector2())));
        if (numbers) {
            lines.push_back(place_line("ringnum", UINT32_MAX, "water", hud_state_.hud_frame_,
                                       ::godot::Rect2(water_number, ::godot::Vector2())));
            lines.push_back(place_line("ringnum", UINT32_MAX, "growth", hud_state_.hud_frame_,
                                       ::godot::Rect2(growth_number, ::godot::Vector2())));
        }
    }
    // The figure (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07-G), in the mockup's units of the same frame: cam.mode in every
    // camera (`cam_mode`); while the player camera stands the left half a finger takes the stick in (`stick`) and
    // the right half a drag turns the camera in (`orbit`), since the fixed view takes neither; while the seat's
    // figure stands the square round its reach (`figure`), whose middle opens and closes its focus; while that
    // focus is open the square round the comb soul.mode (`soul`), whose middle hands the figure to the AI or back.
    const VivariumFigureControls& figure = figure_state_.figure_controls_;
    lines.push_back(place_line("cam_mode", UINT32_MAX, none, hud_state_.hud_frame_, figure.cam_switch.place()));
    if (figure_state_.figure_view_shown_) {
        lines.push_back(place_line("stick", UINT32_MAX, none, hud_state_.hud_frame_, figure.stick_zone));
        lines.push_back(place_line("orbit", UINT32_MAX, none, hud_state_.hud_frame_, figure.orbit_zone));
    }
    // cam.zoom's rail wherever it was drawn: in the player camera and in the fixed view (EXT_2 row 17)
    if (figure.camera_drawn) {
        lines.push_back(place_line("zoom", UINT32_MAX, none, hud_state_.hud_frame_, figure.zoom.place()));
        // List 1.4 row 17c: the near and the far sign at the rail's ends, the "+" and the "−"
        ::godot::Rect2 zoom_ends;
        if (figure.zoom.ends_place(zoom_ends)) {
            lines.push_back(place_line("zoomends", UINT32_MAX, none, hud_state_.hud_frame_, zoom_ends));
        }
        // T03 at 17b: the zoom rail's pearl chain, the ink of its pieces and the knob
        std::vector<::godot::Rect2> zoom_lines;
        std::vector<::godot::Rect2> zoom_beads;
        figure.zoom.chain(zoom_lines, zoom_beads);
        for (size_t index = 0; index < zoom_lines.size(); ++index) {
            lines.push_back(place_line("chainline", UINT32_MAX, "zoom_" + std::to_string(index), hud_state_.hud_frame_,
                                       zoom_lines[index]));
        }
        for (size_t index = 0; index < zoom_beads.size(); ++index) {
            lines.push_back(place_line("chainbead", UINT32_MAX, "zoom_" + std::to_string(index), hud_state_.hud_frame_,
                                       zoom_beads[index]));
        }
    }
    ::godot::Rect2 reach;
    if (figure.led_known && figure.focus.reach_place(reach) && on_surface(reach)) {
        lines.push_back(place_line("figure", figure.led, none, hud_state_.hud_frame_, reach));
    }
    ::godot::Rect2 comb;
    if (figure.focus_open && figure.focus.comb_place(comb)) {
        lines.push_back(place_line("soul", figure.led, figure.led_self ? "self" : "ai", hud_state_.hud_frame_, comb));
    }
    // The rest pictogram over the resting figure (EXT_2 row Z131): a tap here opens its flag, a second closes it.
    ::godot::Rect2 rest;
    bool rest_hidden = true;
    VivariumHudPlaces::rest_place(hud_state_.hud_, rest, rest_hidden);
    if (!rest_hidden) {
        lines.push_back(place_line("rest", UINT32_MAX, none, hud_state_.hud_frame_, rest));
    }
    // Every shown row of CORPO (EXT_2 Anhang A R1): a tap on `bodyrow index=<n>` opens that row's flag alone.
    std::vector<::godot::Rect2> body_rows;
    VivariumHudPlaces::body_row_places(hud_state_.hud_, body_rows);
    for (size_t row = 0; row < body_rows.size(); ++row) {
        lines.push_back(place_line("bodyrow", static_cast<uint32_t>(row), none, hud_state_.hud_frame_, body_rows[row]));
    }
    for (const PruneMarkPlace& cut : cuts) {
        lines.push_back(place_line("cut", cut.internode, none, hud_state_.hud_frame_, cut.rect));  // a tap here cuts it
    }
    for (const RackToolPlace& row : rows) {
        lines.push_back(place_line("row", UINT32_MAX, row.id, hud_state_.hud_frame_, row.hit));  // a tap here equips it
    }
    for (const SignMarkerPlace& sign : signs) {
        lines.push_back(place_line("sign", sign.sign, none, hud_state_.hud_frame_, sign.rect));  // a tap here opens the sign
    }
    // the open sign's reading as drawn: no tap target, the box List 1.4 row Z128 is judged on
    ::godot::Rect2 reading;
    if (VivariumHudPlaces::reading_place(hud_state_.hud_, reading)) {
        lines.push_back(place_line("reading", UINT32_MAX, none, hud_state_.hud_frame_, reading));
    }
    for (const SignMarkerPlace& sign : rail) {
        lines.push_back(place_line("rail", sign.sign, none, hud_state_.hud_frame_, sign.rect));  // a tap opens the rail's sign
    }
    for (const SignMarkerPlace& event : events) {
        lines.push_back(place_line("event", event.sign, none, hud_state_.hud_frame_, event.rect));  // opens its sign or rests
    }
    // The things on the ground by their item id, as the windows name theirs: a tap picks the thing up.
    for (const GroundThingPlace& place : ground) {
        for (const VivariumHudThing& thing : hud_state_.hud_now_.things) {
            if (thing.key == place.key) {
                lines.push_back(place_line("ground", UINT32_MAX, thing.id, hud_state_.hud_frame_, place.hit));
            }
        }
    }
    // In the mode water a point of the first brook's bed under the middle of its line over the drawn surface
    // (`brook`), the point a tap on the ground asks brookTap at (ACT_GROUND sends ASK_BROOK there); the search is
    // brook_place (godot_vivarium_hud_place_brook.cpp). A column that lands no pixel names itself in `unplaced`.
    std::string unplaced;
    const ::godot::PackedVector2Array& brook = hud_state_.hud_now_.signs.brook;
    const std::vector<VivariumStreamView>& streams = resources_.get_streams();
    ::godot::Camera3D* camera = node_->get_viewport()->get_camera_3d();
    if (hud_state_.hud_.mode() == GODOT_HUD_MODE_WATER && brook.size() >= 2 && !streams.empty() && camera != nullptr) {
        ::godot::Rect2 tap;
        std::string detail;
        if (brook_place(hud_state_.hud_ground_, hud_state_.hud_anchor_, hud_state_.hud_frame_,
                        camera->get_global_transform(), brook, hud_state_.hud_now_.cover.surface.position.x,
                        hud_state_.hud_now_.cover.surface.position.x + hud_state_.hud_now_.cover.surface.size.x,
                        streams.front(), resources_.get_ground_raster(), figure_state_.figure_controls_,
                        scene_state_.scene_, camera, hud_state_.hud_now_.rack_world.bodied, tap, detail, unplaced)) {
            lines.push_back(place_line("brook", UINT32_MAX, none, hud_state_.hud_frame_, tap) + detail);
        }
    }
    // The open windows: each thing by its item id (the thing keys k<N> name no item), a tap chooses it, a double
    // tap equips it or opens the pouch; the crosses close the pack and the pouch.
    for (const std::pair<const char*, const std::vector<BagThingPlace>*> window :
         {std::pair<const char*, const std::vector<BagThingPlace>*>("pack", &pack),
          std::pair<const char*, const std::vector<BagThingPlace>*>("pouch", &pouch)}) {
        for (const BagThingPlace& place : *window.second) {
            for (const VivariumHudThing& thing : hud_state_.hud_now_.things) {
                if (thing.key == place.key) {
                    lines.push_back(place_line(window.first, UINT32_MAX, thing.id, hud_state_.hud_frame_, place.box));
                }
            }
        }
    }
    if (!pack_hidden) {
        lines.push_back(place_line("packclose", UINT32_MAX, none, hud_state_.hud_frame_, pack_close));  // a tap closes the pack
    }
    if (!pouch_hidden) {
        lines.push_back(place_line("pouchclose", UINT32_MAX, none, hud_state_.hud_frame_, pouch_close));  // closes the pouch
    }
    if (!pack_grip_hidden) {
        lines.push_back(place_line("packgrip", UINT32_MAX, none, hud_state_.hud_frame_, pack_grip));  // a drag moves the pack
    }
    if (!pouch_grip_hidden) {
        lines.push_back(place_line("pouchgrip", UINT32_MAX, none, hud_state_.hud_frame_, pouch_grip));  // a drag moves the pouch
    }
    if (rack_shown && on_surface(tool_rack)) {
        lines.push_back(place_line("toolrack", UINT32_MAX, none, hud_state_.hud_frame_, tool_rack));  // a tap opens the tool place
    }
    for (const DebugLayerChip& chip : chips) {
        uint32_t index = UINT32_MAX;
        const char* part = place_part(chip.act, index);
        lines.push_back(place_line(part, index, none, hud_state_.hud_frame_, chip.rect));
    }
    // In the mode all (EXT_2 U.0, T02) every layer's drawn rectangle and each of its texts and icons, already in the
    // canvas's units (UiPen::tally_close): `debug drawn layer=<layer> x= y= w= h=`, a mark with `index=<n>`. The
    // acceptance judges the pairs of R6 on these, never on the touch targets above.
    // They close with their own `debug drawn end count=M`, so the count of the place set stays the count of its lines.
    // The frames per second 1c are a label beside the pen: their size and digit height stand in a line of their own
    // before the set (`debug rate`), the floor every number of the set is judged against (EXT_2 T04, plan line 405).
    std::vector<std::string> drawn_lines;
    std::string rate;
    if (hud_state_.hud_.mode() == "all") {
        float rate_size = 0.0f;
        float rate_digit = 0.0f;
        if (hud_state_.frame_rate_.drawn(rate_size, rate_digit)) {
            rate = rate_line(rate_size, rate_digit);
        }
        for (const HudDrawnLayer& drawn : hud_state_.hud_.drawn()) {
            drawn_lines.push_back(drawn_line(drawn.layer, UINT32_MAX, drawn.whole, nullptr, 0.0f, 0.0f, nullptr));
            for (size_t mark = 0; mark < drawn.marks.size(); ++mark) {
                const ::godot::Transform2D* frame = mark < drawn.frames.size() ? &drawn.frames[mark] : nullptr;
                const float size = mark < drawn.sizes.size() ? drawn.sizes[mark] : 0.0f;
                const float digit = mark < drawn.numerals.size() ? drawn.numerals[mark] : 0.0f;
                const ::godot::PackedVector2Array* outline =
                    mark < drawn.outlines.size() ? &drawn.outlines[mark] : nullptr;
                drawn_lines.push_back(drawn_line(drawn.layer, static_cast<uint32_t>(mark), drawn.marks[mark], frame,
                                                 size, digit, outline));
            }
        }
    }
    hud_state_.hud_places_drift_ += place_settle(hud_state_.hud_places_, hud_state_.hud_places_seen_,  // F1488
                                                 hud_state_.hud_places_since_, hud_state_.hud_clock_, lines);  // F1689
    std::string joined;
    for (const std::string& line : lines) {
        joined += line;
        joined += '\n';
    }
    std::string after = rate;
    for (const std::string& line : drawn_lines) {
        after += line;
        after += '\n';
    }
    after += unplaced;
    if (joined + after == hud_state_.hud_places_) {
        return;
    }
    // B1448: the place lines as their changes against the set before (place_change_notes), the rest only when it moved
    std::vector<std::string> changes;
    const bool rest_changed = place_change_notes(hud_state_.hud_places_, lines, after, changes, hud_state_.hud_places_drift_);
    hud_state_.hud_places_ = joined + after;
    if (rest_changed && !unplaced.empty()) {
        note(::godot::String::utf8(unplaced.c_str()));
    }
    for (const std::string& line : changes) {
        note(::godot::String::utf8(line.c_str()));
    }
    if (rest_changed && !drawn_lines.empty()) {
        if (!rate.empty()) {
            note(::godot::String::utf8(rate.c_str()));
        }
        for (const std::string& line : drawn_lines) {
            note(::godot::String::utf8(line.c_str()));
        }
        note(::godot::String::utf8(("debug drawn end count=" + std::to_string(drawn_lines.size())).c_str()));
    }
}

}  // namespace ase::adp::godot
