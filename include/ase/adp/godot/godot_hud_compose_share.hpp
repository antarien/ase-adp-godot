#pragma once

/**
 * ASE GODOT ADAPTER - HUD COMPOSE SHARE
 *
 * @file        godot_hud_compose_share.hpp
 * @brief       HudDrawShare and HudDrawStep: the steps of VivariumHud::draw and the CPU time each took (P0692)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.5 and register entry P0692. The view's hud_draw_split line
 *              named the drawing of the HUD as one number of about 28 ms per frame; to see where the time goes,
 *              VivariumHud::draw writes one HudDrawShare per step into its shares, and the view prints them after its
 *              own share (godot_vivarium_hud.cpp). The steps before the layers - the shade under the birch, the world
 *              group, the tool place in the world, the holes, the veil and the screen shade - and the parts of the
 *              layer inventory are named here by HudDrawStep; every layer of HudShown::layers is named by itself.
 *
 *              THE PARTS OF THE INVENTORY (P0695) are written before the layer's own share, which still names their
 *              sum; the parts of the hand come from HandSlot::cost() and are written before the hand's own share, the
 *              lines of the hand's text and the shaping in all of them are the parts of inventory_hand_text.
 *
 *              THE READYING OF THE TOP BAND (PLAN_ASE_TICK T.7 point 5): the arc readout, the band and the skill rings
 *              ready their glyphs in every frame from the frame's one budget (ArcReadout::ready, SkyBand::ready,
 *              SkillRings::ready); each readying writes its own share, arc_warm, band_warm and skill_warm, beside the
 *              shares of the layers that draw them.
 *
 *              The record measures, it never decides: nothing in the drawing reads a share back.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0692, P0695
 * @created     2026-11-20
 * @modified    2026-12-07
 * @version     00.00.25.00027 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** One step of VivariumHud::draw and the main thread's CPU time it took. */
struct HudDrawShare {
    std::string step;
    uint64_t    cpu_usec = 0;
};

/**
 * What one layer drew in the last frame of the debug view, in the canvas's units (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2
 * U.0, T02): the rectangle all its shapes cover, the rectangle of each text or icon, and each one's frame as drawn,
 * turned with a turned line (UiPen::tally_close, B1114).
 */
struct HudDrawnLayer {
    std::string                layer;
    ::godot::Rect2             whole;
    std::vector<::godot::Rect2> marks;
    std::vector<::godot::Transform2D> frames;  // one per mark: the unit square onto the mark as drawn
    std::vector<float> sizes;                  // one per mark: the font size of a text in the canvas's units, 0 else (T04)
    std::vector<float> numerals;               // one per mark: the drawn height of a digit of the text, 0 for none (T04)
    std::vector<::godot::PackedVector2Array> outlines;  // one per mark: the convex ink of a hexagonal chip, empty else (T02)
};

/** The names of the tallies a layer splits into, each a HudDrawnLayer of its own beside the layer's name. */
struct HudDrawnPart {
    // The body layer's parts at their thing in the world (fire, rest, air, spoil, water), apart from CORPO (T02, R6).
    static constexpr const char* BODY_CONTEXT = "body_context";
};

/** The names of the steps of VivariumHud::draw that are no layer of HudShown::layers. */
struct HudDrawStep {
    // The steps before the layers.
    static constexpr const char* TREE_SHADE = "tree_shade";  // ShadeTree: the shade under the birch
    static constexpr const char* WORLD = "world";            // GroundThings: the things on the ground
    static constexpr const char* RACK_WORLD = "rack_world";  // ToolRack: the tool place in the world
    static constexpr const char* HOLES = "holes";            // the tap hole and the sow hole
    static constexpr const char* VEIL = "veil";              // WeatherVeil
    static constexpr const char* SHADE = "shade";            // ScreenShade
    // The parts of the layer inventory (P0695).
    static constexpr const char* INV_HAND = "inventory_hand";      // HandSlot
    // The parts of the hand, from HandSlot::cost().
    static constexpr const char* INV_HAND_LOOK = "inventory_hand_look";  // look() and sprite()
    static constexpr const char* INV_HAND_ART = "inventory_hand_art";    // hexagon and drawing
    static constexpr const char* INV_HAND_STOW = "inventory_hand_stow";  // count and stow button
    static constexpr const char* INV_HAND_MODE = "inventory_hand_mode";  // HandMode::draw
    static constexpr const char* INV_HAND_TEXT = "inventory_hand_text";  // name, hint, case, reading
    // The lines of the hand's text and the shaping in all of them: the parts of inventory_hand_text.
    static constexpr const char* INV_HAND_TITLE = "inventory_hand_title";      // the item's name
    static constexpr const char* INV_HAND_HINT = "inventory_hand_hint";        // the instruction
    static constexpr const char* INV_HAND_CASE = "inventory_hand_case";        // the case words
    static constexpr const char* INV_HAND_READING = "inventory_hand_reading";  // label and value
    static constexpr const char* INV_HAND_VALUE = "inventory_hand_value";      // of the reading: value
    static constexpr const char* INV_HAND_SHAPE = "inventory_hand_shape";      // shaping, every line
    static constexpr const char* INV_HAND_WARM = "inventory_hand_warm";        // readying, every line
    static constexpr const char* INV_BELT = "inventory_belt";      // ToolBelt
    static constexpr const char* INV_BAG = "inventory_bag";        // BagIcon
    static constexpr const char* INV_BARS = "inventory_bars";      // ActivityBars (usecase:101305, MIG_ASE_SKILL_RSM B5)
    static constexpr const char* INV_TOAST = "inventory_toast";    // Toast
    static constexpr const char* INV_WINDOW = "inventory_window";  // BagWindow: the pack and the pouch
    static constexpr const char* INV_SELECT = "inventory_select";  // SelectLabel
    // The parts of the layer arc, from SkyArc::cost() (P0788).
    static constexpr const char* ARC_LAY = "arc_lay";          // ArcRing::lay of the three rings
    static constexpr const char* ARC_STROKES = "arc_strokes";  // the strokes of the three rings, faded per point
    static constexpr const char* ARC_SIGNS = "arc_signs";      // the signs of the three rings
    static constexpr const char* ARC_NEEDLE = "arc_needle";    // ArcNeedle
    static constexpr const char* ARC_READOUT = "arc_readout";  // ArcReadout
    // The readying of the top band's parts in every frame (PLAN_ASE_TICK T.7 point 5).
    static constexpr const char* ARC_WARM = "arc_warm";      // ArcReadout::ready, through SkyArc::ready
    static constexpr const char* BAND_WARM = "band_warm";    // SkyBand::ready
    static constexpr const char* SKILL_WARM = "skill_warm";  // SkillRings::ready
};

}  // namespace ase::adp::godot
