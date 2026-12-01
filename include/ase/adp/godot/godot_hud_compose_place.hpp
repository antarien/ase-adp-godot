#pragma once

/**
 * ASE GODOT ADAPTER - HUD COMPOSE PLACE
 *
 * @file        godot_hud_compose_place.hpp
 * @brief       VivariumHudPlaces: where a tap lands on VivariumHud, the places the view's place lines name
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.5, see godot_hud_compose.hpp. VivariumHud::hit() asks its
 *              blocks for what a touch hits; this unit answers the other question, where on the frame a tap would
 *              land on each part, so that VivariumView::note_hud_places can name the places and the window
 *              acceptance taps only there (synt_hud_place_lines). Every function answers the rect hit() or
 *              hit_world() asks, in the middle band's mockup units, shifted by the same band offsets draw() used,
 *              and only while the layer or the hit area the mode lays shows it.
 *
 *              A FRIEND OF THE COMPOSITION, NOT A COPY. The places read VivariumHud's blocks and its resolved mode
 *              through `friend struct VivariumHudPlaces`; they keep no state and compute no rect a block does not
 *              already give. The tree's and the trunk's places are trimmed by reachable(): the part of a world place
 *              that lies on the surface, above the open drawer and beside the fan, the focus ring and the markers,
 *              which hit() asks before the world.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-12
 * @modified    2026-12-01
 * @version     00.00.23.00025 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose.hpp>

#include <godot_cpp/variant/rect2.hpp>

#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

/** The places a tap reaches the parts of VivariumHud through. */
struct VivariumHudPlaces {
    /** The places a tap reaches the debug layer through (mockup units), the same hit() asks: the sky band's
     *  debug switch in `debug_switch`, and while the layer shows its handle, or its fold, tabs and chips, in
     *  `out`; false with the reason in `failed`. */
    static bool debug_places(const VivariumHud& hud, const VivariumHudFrame& now, ::godot::Rect2& debug_switch,
                             std::vector<DebugLayerChip>& out, std::string& failed);

    /** The places Reiniciar is reached through (mockup units), as hit() asks: the system glyph at the rail's foot
     *  in `foot` while the rail shows, else true in `foot_hidden`; the ring's hold target in `ring` while the mode
     *  sys shows it, else true in `ring_hidden`; the close target leaving the mode in `close`, hidden with it. */
    static void system_places(const VivariumHud& hud, ::godot::Rect2& foot, bool& foot_hidden, ::godot::Rect2& ring,
                              bool& ring_hidden, ::godot::Rect2& close);

    /** The place a tap selects the tree through (mockup units), as hit_world() asks: the birch's stand beside its
     *  trunk, which answers the trunk first, while the tree is placed and the mode lays it, else true in `hidden`.
     *  It stays on the surface and ends where the open drawer or a sign's marker begins (hit() asks both first). */
    static void tree_place(const VivariumHud& hud, const VivariumHudFrame& now, ::godot::Rect2& tree, bool& hidden);

    /** The place a tap bores or pegs the birch through (mockup units), as hit_world() asks it before the stand: the
     *  trunk's rect while the tree is placed and the mode lays the trunk (sap, plug), trimmed like the tree's place,
     *  else true in `hidden`. */
    static void trunk_place(const VivariumHud& hud, const VivariumHudFrame& now, ::godot::Rect2& trunk, bool& hidden);

    /** The place a tap leaves the mode arrive through (mockup units): the play chip of the trail, resting the view
     *  on the tree, while the mode shows the trail and the chip stood in the last draw, else true in `hidden`. */
    static void arrive_place(const VivariumHud& hud, ::godot::Rect2& play, bool& hidden);

    /** The place a tap opens and closes the sky sheet through (mockup units): the sky band's rect beside its
     *  debug switch, the same hit() asks, while the band shows, else true in `hidden`. */
    static void band_place(const VivariumHud& hud, ::godot::Rect2& sky, bool& hidden);

    /** The places of the sky arc (mockup units): the rect a tap on the arc opens the calendar sheet through (the same
     *  hit() asks) and the needle, on the top band like the sky band's, true in `hidden` while the arc does not show. */
    static void arc_place(const VivariumHud& hud, ::godot::Rect2& arc, ::godot::Rect2& needle, bool& hidden);

    /** The bottom band's places (mockup units, the same hit() asks), true in `*_hidden` where not drawn: the bag
     *  disc's square, a tap opens or closes the pack; the thing in hand, a press pours a can, and its stow. */
    static void bottom_places(const VivariumHud& hud, ::godot::Rect2& bag, bool& bag_hidden, HandThingPlace& hand,
                              bool& hand_hidden);

    /** The activity bars as last drawn (mockup units, on the bottom band like the bag, the youngest first), a hold
     *  on one lights every bar of its action and shows their sum (usecase:101305, MIG_ASE_SKILL_RSM B6); empty while
     *  the bag layer does not show or no bar was drawn. */
    static void bars_places(const VivariumHud& hud, std::vector<ActivityBarPlace>& out);

    /** The band switch (mockup units, on the bottom band as hit() asks it) in `out`, hidden while it does not stand,
     *  and what the band shows (GODOT_RSM_BAND_*) in `shows`: the acceptance taps it and reads the content. */
    static void band_place(const VivariumHud& hud, ::godot::Rect2& out, bool& hidden, uint32_t& shows);

    /** The places a tap takes a tool or opens the tool place through (mockup units): every chip of the fan drawn
     *  last, the same hit() asks, while the focus shows; empty otherwise. mode_places: the cut marks while the
     *  mode prune shows them, the rows of the tool place while the mode rack shows it, as hit() asks them.
     *  sign_places: the square round each marker while the markers or an open sign show, as hit() asks them.
     *  focus_place: the square round the focus ring while the focus shows, the one way back to the mode rest. */
    static void fan_places(const VivariumHud& hud, std::vector<ActionFanPlace>& out);
    static void focus_place(const VivariumHud& hud, ::godot::Rect2& ring, bool& hidden);
    static void mode_places(const VivariumHud& hud, std::vector<PruneMarkPlace>& cuts, std::vector<RackToolPlace>& rows);
    static void sign_places(const VivariumHud& hud, std::vector<SignMarkerPlace>& out);

    /** The places a tap opens a sign or picks a thing up through (mockup units), as hit() and hit_world() ask
     *  them. rail_places: the target of each sign on the rail while the rail shows, keyed by the sign it opens
     *  (HudShown::signs in the rail's order). event_places: the row of each event of the trail while the mode
     *  arrive shows it, keyed by the sign it opens (UINT32_MAX rests). ground_places: the padded hit box of each
     *  thing on the ground while the mode lays the world's hits, the topmost last as the draw left them. */
    static void rail_places(const VivariumHud& hud, std::vector<SignMarkerPlace>& out);
    static void event_places(const VivariumHud& hud, std::vector<SignMarkerPlace>& out);
    static void ground_places(const VivariumHud& hud, std::vector<GroundThingPlace>& out);

    /** The place a tap opens and closes the rest flag through (mockup units): the square inside the disc round the
     *  rest pictogram over the resting figure, which hit_world() asks first while the layer body shows, else true
     *  in `hidden` (EXT_2 rest card, row Z131). */
    static void rest_place(const VivariumHud& hud, ::godot::Rect2& rest, bool& hidden);

    /** The target of every shown row of the rail CORPO (mockup units, the rects hit_world() asks with hit_body), in
     *  the rows' order, while the layer body shows; empty otherwise. A tap on one opens that row's flag alone (EXT_2
     *  Anhang A R1), which the window acceptance needs for the body rows of List 1.4. */
    static void body_row_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out);

    /** The weather glyph of the sky band (mockup units, on the top band as the switch) while the group drew at the
     *  last draw, `key` the weather it shows (SkyBand::weather_place), else true in `hidden` (EXT_2 row 5a, T07). */
    static void weather_place(const VivariumHud& hud, ::godot::Rect2& weather, std::string& key, bool& hidden);

    /** The SURA date of the sky arc (mockup units, on the top band as the arc) a finger over it lights the fan
     *  through, true in `date_hidden` while the arc layer is out; while the fan drew at the last draw its box in
     *  `fan` and in `key` what lit it (ArcReadout::fan_place), else true in `fan_hidden` (EXT_2 row 3a, T06). */
    static void date_fan_place(const VivariumHud& hud, ::godot::Rect2& date, bool& date_hidden, ::godot::Rect2& fan,
                               std::string& key, bool& fan_hidden);

    /** The box between the two ends of every ring of the sky arc (mockup units, on the top band as the arc), index
     *  GODOT_ARC_SLOT_*, whether the room round the frames per second ended it in `kept`, and that room in `keep`;
     *  true in `hidden` while the arc layer is out (SkyArc::end_place, keep_place; EXT_2 row 2a, T05). */
    static void ring_end_places(const VivariumHud& hud, ::godot::Rect2 (&ends)[GODOT_ARC_RINGS],
                                bool (&kept)[GODOT_ARC_RINGS], ::godot::Rect2& keep, bool& hidden);

    /** The pearl chains as last drawn (mockup units, T03, EXT_2 rows 10, 11, 12): every line piece in `lines` and
     *  every pearl box in `beads`, keyed `<chain>_<n>` with chain rail (SINAIS, UiEdgeRail), body (CORPO,
     *  SurvivalBodyRail) or focus (the focus card's leader, FocusCluster), each only while its layer shows. */
    static void chain_places(const VivariumHud& hud, std::vector<std::pair<std::string, ::godot::Rect2>>& lines,
                             std::vector<std::pair<std::string, ::godot::Rect2>>& beads);

    /** The body card CONFORTO as last drawn (mockup units) and whether the scale judged the felt temperature outside
     *  the comfort band (SurvivalView::warmth_place, EXT_2 row 9, T08); false while the body layer or the card is
     *  hidden. */
    static bool warmth_place(const VivariumHud& hud, ::godot::Rect2& card, bool& outside);

    /** The plant card as last drawn (mockup units, T09, EXT_2 rows 12 and 13d), while the focus layer shows: every
     *  box of the card without the ring in `card` (FocusCluster::card), the leader's knee in `knee`
     *  (FocusCluster::knee), and in `water` and `growth` the text middles of both ring numbers with `numbers` true
     *  when the ring drew them (FocusRing::numbers); false while the layer is hidden or no leader was drawn. */
    static bool focus_detail(const VivariumHud& hud, std::vector<::godot::Rect2>& card, ::godot::Vector2& knee,
                             ::godot::Vector2& water, ::godot::Vector2& growth, bool& numbers);

    /** The world-anchored marks as last drawn (mockup units, T10, EXT_2 rows 16, 13f, 133): every box of the camp
     *  fire's card in `fire` (empty while no tap opened it, SurvivalFireCard::places) and every water mark in `water`
     *  while the layer body draws them (SurvivalView::water_places). */
    static void world_marks(const VivariumHud& hud, std::vector<::godot::Rect2>& fire,
                            std::vector<::godot::Rect2>& water);

    /** The skill rings DCD and ACD as last drawn, each square with its word (mockup units, shifted onto the top band
     *  as arc_place() shifts the arc, T13, EXT_2 row 204), while the layer skill shows (SkillRings::places). */
    static void skill_ring_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out);

    /** The places of the open windows (mockup units, the raw point hit() asks them with), while the bag layer
     *  shows: every thing of the pack and of the pouch (key = the thing key, VivariumHudThing::key), a tap
     *  chooses it and a double tap equips it or opens the pouch; the crosses, true in `*_hidden` where not drawn. */
    static void window_places(const VivariumHud& hud, std::vector<BagThingPlace>& pack,
                              std::vector<BagThingPlace>& pouch, ::godot::Rect2& pack_close, bool& pack_hidden,
                              ::godot::Rect2& pouch_close, bool& pouch_hidden);

    /** The grips of the open windows (BagWindow::grip_places) while the bag layer shows; hidden ones stay out. */
    static void grip_places(const VivariumHud& hud, ::godot::Rect2& pack, bool& pack_hidden, ::godot::Rect2& pouch,
                            bool& pouch_hidden);

    /** The tool place's hit box while the world answers taps (hit_world: ACT_RACK); false when it does not. */
    static bool rack_place(const VivariumHud& hud, ::godot::Rect2& box);

    /** The calendar sheet over its dimmed ground as last drawn (mockup units, CalendarSheet::ground), while the mode
     *  sky shows it; false otherwise. The window acceptance judges List 1.4 row Z123 on it, since a mode picture
     *  without debug_on writes no `debug drawn` set (EXT_2 AW-EXT2 1.4). */
    static bool sheet_place(const VivariumHud& hud, ::godot::Rect2& sheet);

    /** The text box of the open sign's reading as last drawn (mockup units, SignMarker::reading_box), while the layer
     *  sign_open shows it; false otherwise. The window acceptance judges List 1.4 row Z128 on it, as on sheet_place. */
    static bool reading_place(const VivariumHud& hud, ::godot::Rect2& reading);

    /**
     * The static parts the mode shows this frame, each as the rect its block hit-tests: the sky band and the sky arc on
     * the top band, the rail's signs and its system glyph, the rows of CORPO, the bag icon, the hand and the bars on the
     * bottom band. A weather sign anchored in the world stands only where none of them lies (EXT_2, Jan 27.11. 19:51).
     */
    static void static_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out);

    /**
     * Appends the context parts the mode shows this frame, each as the rect its block draws or hit-tests: the fan's
     * chips and the focus ring, the cut marks and the tool place's rows, the trail's events, the ring of the mode sys
     * with its close target, and the open windows with their crosses and grips. A weather sign stands only on free
     * area, so none of them lies under it either (EXT_2 rule "Kontextabhängiges nur auf freier Fläche").
     */
    static void context_places(const VivariumHud& hud, std::vector<::godot::Rect2>& out);

private:
    /** The part of a world place (mockup units) a tap reaches: on the surface, above the open drawer and beside the
     *  fan's chips, the focus ring and the signs' markers, which hit() asks before the world; empty when none is. */
    static ::godot::Rect2 reachable(const VivariumHud& hud, const VivariumHudFrame& now, const ::godot::Rect2& place);
};

}  // namespace ase::adp::godot
