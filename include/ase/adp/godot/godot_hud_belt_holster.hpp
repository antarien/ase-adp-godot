#pragma once

/**
 * ASE GODOT ADAPTER - HUD BELT HOLSTER
 *
 * @file        godot_hud_belt_holster.hpp
 * @brief       The slot row across the foot of the screen, its half arc and its holsters, one tool each
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.7, block BeltHolster (the mockup's belt strap and BELT in
 *              hand(), layer 13 with HandSlot and the bag); PLAN_ASE_VIVARIUM_LANDSCAPE place correction K8.
 *
 *              THE HOLSTERS. hud_belt_count squares of side twice hud_belt_holster_half with corner
 *              hud_belt_holster_radius, filled HOLSTER_GROUND at hud_belt_holster_fill_alpha. They stand on both
 *              sides of the hand, symmetric to the surface middle: the innermost left at (hud_belt_1_x,
 *              hud_belt_1_y), the innermost right at (hud_belt_2_x, hud_belt_2_y), every further one outward by
 *              twice hud_belt_holster_half plus hud_belt_slot_gap, in turn left and right (an odd count gives the
 *              left side the one more). Slot n is the place GODOT_HUD_CONTAINER_BELT followed by n: belt0 and belt1
 *              beside the hand on every surface, belt2 and belt3 one step out, and so on; read from the left the ten
 *              slots of the landscape are the keys 1 to 5, the hand, 6 to 9 and 0. A holster that holds a thing is
 *              edged HOLSTER_EDGE and draws the thing fitted into hud_belt_art (UiItemSprite, the mockup's artFit),
 *              except while that thing is dragged; an empty one is edged OVERLAY_INK_FAINT, dashed
 *              hud_belt_empty_dash / hud_belt_empty_gap. While a moved drag stands over a holster, its edge is
 *              DOMAIN_LIFE, or DOMAIN_ALERT when the FitCheck refuses the thing, at hud_belt_holster_hot_line.
 *
 *              THE HALF ARC. A circular arc under the row, its chord on hud_belt_arc_y from hud_belt_arc_reach
 *              beyond the outer edge of the leftmost slot to as far beyond the rightmost, its sag hud_belt_arc_sag,
 *              radius R = (c * c + s * s) / (2 * s) with the half chord c; flattened by read_svg_path as every curve
 *              of the HUD. Stroked in BELT_STRAP at hud_belt_line, then once more in BELT_STRAP_SHADE at
 *              hud_belt_stitch_line, dashed hud_belt_stitch_dash / hud_belt_stitch_gap. The portrait values (two
 *              slots at 116 and 244, half 15, reach 31, chord 621, sag 10) give the mockup's strap M70 621 Q180 641
 *              290 621 back.
 *
 *              THE GROUP FACTOR. The sizes of the group that carry a place row of their own (half, radius, art, box,
 *              the lines, the reach) arrive scaled; the dashes, gaps and the drop reach hud_drop_belt_radius are
 *              scaled here by hud_belt_group_scale, the same factor, so the group shrinks as one.
 *
 *              THE PLACES. A held thing's place is the box of side hud_belt_box about the holster's middle, its
 *              scale hud_belt_box over the drawing's longer side (the mockup's POS), for the drag layer to lift it.
 *              The slot names are built once per bind and stay unchanged until the next one, so a name over()
 *              handed out stays valid for the run of the HUD.
 *
 *              THE GESTURES. hit names a held thing (GODOT_HUD_ACT_ITEM with its key) or an empty holster
 *              (GODOT_HUD_ACT_NOOP); over names the nearest holster within the scaled drop reach of a drag.
 *
 *              BRIDGE GAP N0451. What a holster holds is state of ase-inventory on flora.carry.v1. The belt draws
 *              every holster in full from BeltHolsterFrame and never asks whether the port delivered: while it
 *              delivers nothing VivariumCarryBridge fills the frame with the mockup's tools, and VivariumView logs
 *              the gap once on its edge (design decision 2026-11-10).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-09
 * @version     00.00.21.00023 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_bag_contents.hpp>
#include <ase/adp/godot/godot_hud_hand_lane.hpp>
#include <ase/adp/godot/godot_hud_ui_item_sprite.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_path.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

/** One thing on the belt: the slot it is in and the thing. */
struct BeltThing {
    const char* place = nullptr;  // GODOT_HUD_CONTAINER_BELT followed by the slot number
    BagThing thing;
};

/** What the belt shows this frame. */
struct BeltHolsterFrame {
    const std::vector<BeltThing>* things = nullptr;  // the things on the belt, nullptr or empty while it holds none
    std::string dragged;                // the item a moved drag holds
    const char* hot = nullptr;          // the belt place a moved drag stands over
    bool refused = false;               // the FitCheck refuses the dragged thing there
    HandLane thumbs;                    // the resting thumbs (HandSlot::thumbs): a slot in a disc sinks clear of it
};

/** The part of the belt a touch landed on. */
struct BeltHolsterHit {
    const char* part = nullptr;  // GODOT_HUD_ACT_ITEM or GODOT_HUD_ACT_NOOP, nullptr when the touch missed
    std::string key;             // the item, for GODOT_HUD_ACT_ITEM
};

/** The slot row, its half arc and its holsters. */
class BeltHolster {
public:
    /** The place of slot `slot`: GODOT_HUD_CONTAINER_BELT followed by the slot number. */
    static std::string place_name(size_t slot);

    /** `place` names a belt slot: GODOT_HUD_CONTAINER_BELT followed by one or more digits. */
    static bool is_place(const char* place);

    /** Binds measures, colours, the slots, the arc and the sprite tokens; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Draws arc and holsters under `frame`; false with the reason in `failed`. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const BeltHolsterFrame& now,
              std::string& failed);

    /** The holster under `point` as last drawn. */
    BeltHolsterHit hit(const ::godot::Vector2& point) const;

    /** The belt place nearest a drag at `point` within the scaled hud_drop_belt_radius, nullptr when none. */
    const char* over(const ::godot::Vector2& point) const;

    /** Where each held thing was last drawn (the mockup's POS). */
    const std::vector<BagThingPlace>& places() const { return places_; }

    /**
     * Each holster's square as last drawn, keyed by its belt place, held or empty: the places a drag can be carried
     * to (over()); none before the first draw.
     */
    void holster_places(std::vector<std::pair<std::string, ::godot::Rect2>>& out) const;

    /** Appends the box of every outline of the arc as last drawn, grown by half its stroke (mockup units): a part a
     *  world sign never covers; none before the first draw. */
    void strap_places(std::vector<::godot::Rect2>& out) const;

private:
    /** Lays `count` slots out from the innermost pair and the arc under them; false with the reason in `failed`. */
    bool lay_out(const ::godot::Vector2& inner_left, const ::godot::Vector2& inner_right, size_t count,
                 std::string& failed);

    /** Draws slot `slot` holding `thing` (nullptr when empty); its key goes to held_[slot]. */
    bool draw_holster(UiPen& canvas, const ::godot::Transform2D& frame, size_t slot, const BagThing* thing,
                      const BeltHolsterFrame& now, std::string& failed);

    /** The drawing of `art`, read once. */
    const UiItemSprite* sprite(const std::string& art, std::string& failed);

    const UiTheme* theme_ = nullptr;
    std::vector<UiSvgOutline> strap_;  // the half arc from hud_belt_arc_*
    double strap_line_ = 0.0;          // hud_belt_line
    double stitch_line_ = 0.0;         // hud_belt_stitch_line
    double stitch_dash_ = 0.0;         // hud_belt_stitch_dash times hud_belt_group_scale
    double stitch_gap_ = 0.0;          // hud_belt_stitch_gap times hud_belt_group_scale
    double slot_gap_ = 0.0;            // hud_belt_slot_gap
    double arc_y_ = 0.0;               // hud_belt_arc_y
    double arc_sag_ = 0.0;             // hud_belt_arc_sag
    double arc_reach_ = 0.0;           // hud_belt_arc_reach
    std::vector<::godot::Vector2> at_;  // the middle of each slot, by slot number
    std::vector<::godot::Vector2> shown_;  // the middle each slot was last drawn at: at_, sunk clear of a resting thumb
    std::vector<std::string> names_;   // the belt place of each slot, by slot number, built once per bind
    double half_ = 0.0;                // hud_belt_holster_half
    double radius_ = 0.0;              // hud_belt_holster_radius
    double line_ = 0.0;                // hud_belt_holster_line
    double hot_line_ = 0.0;            // hud_belt_holster_hot_line
    double empty_dash_ = 0.0;          // hud_belt_empty_dash times hud_belt_group_scale
    double empty_gap_ = 0.0;           // hud_belt_empty_gap times hud_belt_group_scale
    double art_ = 0.0;                 // hud_belt_art
    double box_ = 0.0;                 // hud_belt_box
    double drop_radius_ = 0.0;         // hud_drop_belt_radius times hud_belt_group_scale
    ::godot::Color strap_ink_, shade_ink_, ground_, edge_, empty_, life_, alert_;
    std::vector<std::pair<std::string, UiItemSprite>> sprites_;

    std::vector<BagThingPlace> places_;
    std::vector<std::string> held_;    // the key in each slot as last drawn, empty when none
    bool drawn_ = false;
};

}  // namespace ase::adp::godot
