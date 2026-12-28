#pragma once

/**
 * ASE GODOT ADAPTER - HUD ACTIVITY BARS BLOCK
 *
 * @file        godot_hud_activity_bars_draw.hpp
 * @brief       ActivityBars: the bars of the time slices of the led figure on the bottom band, right of the hand
 * @description MIG_ASE_SKILL_RSM step B5, usecase:101305 show skill progress. A block of the layer inventory, drawn
 *              after HandSlot, BeltHolster and BagIcon (row 13 of the table "Ebenen"): it shows wherever the inventory
 *              shows and hides by the same rule hud.modes.hides.
 *
 *              WHAT IT SHOWS: one bar per time slice of avatar.skill.bar.v1 of the led figure, the youngest left
 *              (godot_hud_activity_bars.hpp), each as tall as its quantity times hud_bars_unit, filled in the tone of
 *              the domain of its action. A lit action fills its bars in full cover and edges them in the HUD white
 *              with the stroke hud_line, every other bar is filled at hud_bars_dim_alpha; while an action is lit the
 *              sum of the quantities of its bars stands in the data face at hud_bars_text_x, hud_bars_text_y.
 *              THE LIT ACTION: the action of the bar a finger holds (the HUD sets ActivityBarsFrame::held); while no
 *              finger holds one, every action whose tool is in the hand (hud.bars.<code>.items names it).
 *              THE DOMAIN AND THE TOOLS OF AN ACTION are data, hud.bars of the start configuration, keyed by the
 *              action code BDI_CONST_ACTION_* the server sends: tone names a domain tone of hud.tones (DOMAIN_<TONE>
 *              of colors.json), items the items of hud.items whose holding lights it. A bar of a code hud.bars does
 *              not name stops the drawing with its code in `failed`: a colour of its own would be a guess.
 *              THE PLACE: the strip hud_bars_x .. + 20 bars, hud_bars_base - hud_bars_h .. hud_bars_base, measured
 *              against the hits of row 13: right of the hand's hit (x 214) and of the right verb of three (x 227.3),
 *              left of the put-away hit (x 300), above the right holster (y 584) and the put-away hit (y 574), under
 *              the hand's divider (y 552).
 *              IT ASKS NOTHING: hit() names the action of the bar under a touch; the HUD keeps it lit while the finger
 *              stays and sends no request for it.
 *              THE BAND (operator order 2026-11-25, godot_hud_activity_bars.hpp): the block keeps what the bottom band
 *              shows (step() once a frame, toggle() on a tap of the switch, band() for the HUD); on the bars they stand on the whole band under the layout hud_band_bars_*
 *              (x 27 .. 333, foot y 628, at most 60 tall: under the dividers at y 552) and HandSlot, BeltHolster and
 *              BagIcon stand hidden; on the slots they stand in the strip above. THE SWITCH stands in the gap of the
 *              dividers over the hand (hud_band_switch_*) while there is a bar to turn to; it names the content a tap
 *              turns the band to (texts.hud.band.slots, texts.hud.band.bars), switch_hit() answers the tap.
 *              THE SWITCH YIELDS TO THE VERB CHIPS: the top chip of the hand's verb arc (r 52 over the hand) stands in
 *              the same gap; where a chip the hand drew this frame (ActivityBarsFrame::covers) overlaps the switch, the
 *              switch is neither drawn nor hit, so the tap chooses the verb (register B1020, run
 *              rsm_20261128-173942: the tap on amontoar reached the switch).
 *              THE LOOK OF A BAR (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5): each bar is a quad on the UiShade the view
 *              hands in (ActivityBarsFrame::shade), drawn with the block's material of hud_rsm_bar.gdshader: the
 *              domain tone at the foot, lifted toward the HUD white (OVERLAY_INK) at the top (hud_rsm_bar_lift, a lit bar hud_rsm_bar_glow
 *              more), soft sides and a grid line on every whole quantity. The shaded item draws above the pen's item,
 *              so while a part that comes and goes stands over the band (ActivityBarsFrame::flat: the bag window, a
 *              drag, the debug view, a toast), without a shade and while the shader did not load, the bar is drawn
 *              flat through the pen as before.
 *              THE GOAL OF THE LIT ACTION (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 7): while the band shows the bars, the
 *              milestone strip and the record line of the first lit action with a limit stand over the row
 *              (ActivityGoalBlock, godot_hud_activity_goal_draw.hpp), from ActivityBarsFrame::goals.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-03
 * @version     00.00.03.00007 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_activity_bars.hpp>
#include <ase/adp/godot/godot_hud_activity_goal_draw.hpp>
#include <ase/adp/godot/godot_hud_activity_sess_draw.hpp>
#include <ase/adp/godot/godot_hud_hand_lane.hpp>
#include <ase/adp/godot/godot_hud_ui_shade.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** What the bars show this frame. */
struct ActivityBarsFrame {
    std::vector<ActivityBar> bars;     // avatar.skill.bar.v1 of the led figure as the port laid it, written by the view
    std::string hand;                  // the item in the hand (HandThing::id), set by the HUD; empty while the hand is free
    uint32_t held = UINT32_MAX;        // the action of the bar a finger holds, set by the HUD; GODOT_RSM_ACTION_NONE: none
    std::vector<ActivityRect> covers;  // the verb chips the hand drew this frame (HandThingPlace::verbs), set by the HUD: the switch yields where one overlaps it
    HandLane thumbs;                   // the resting thumbs (HandSlot::thumbs): a row in a disc moves toward the middle or hides
    bool flat = false;                 // a layer drawn after the bars stands over the band (window, drag, debug, toast), set by the HUD: the bars go flat through the pen
    UiShade* shade = nullptr;          // the view's shade of hud_rsm_bar.gdshader, set by the view; nullptr: flat through the pen
    std::vector<ActivityGoal> goals;   // the learning entries of the led figure as the skill port laid them, written by the view (step 7)
    std::vector<ActivitySess> sessions;  // the booked sessions of the led figure as avatar.skill.sess.v1 laid them, written by the view (EXT.5 item 2)
    double now = 0.0;                  // the HUD's clock in seconds, set by the HUD: the record line's gold runs on it (step 7)
};

/** One action of hud.bars: the colour of its domain and the items whose holding lights it. */
struct ActivityBarsAction {
    uint32_t code = 0;                 // BDI_CONST_ACTION_*: the key of hud.bars
    ::godot::Color tone;               // DOMAIN_<TONE> of hud.bars.<code>.tone
    std::vector<std::string> items;    // hud.bars.<code>.items, each an item of hud.items
    std::string measure;               // hud.bars.<code>.measure: "units" or "m3", the unit the working module books in
};

/** The bars of the time slices of the led figure. */
class ActivityBars {
public:
    /** Binds the tokens hud_bars_*, the HUD white and hud.bars of `root`; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, const ::godot::Dictionary& root, std::string& failed);

    /** Turns the band for this frame (activity_band_step): the bars of `bars` at the wall seconds `wall`, the
     *  inventory in use where `needs_slots`, the inventory without content and without anything to take where
     *  `inventory_empty`, a skill in its time under condition where `time_under` (EXT_2 row 19), and the switch where
     *  toggle() was called since the last step. */
    void step(const std::vector<ActivityBar>& bars, double wall, bool needs_slots, bool inventory_empty,
              bool time_under);

    /** The switch was tapped: the next step() turns the band to the other content and holds it there. */
    void toggle();

    /** What the bottom band shows (GODOT_RSM_BAND_*): the HUD hides the slots while it shows the bars. */
    uint32_t band() const;

    /** Draws the bars of `now` and the band switch under `frame`; false with the code hud.bars does not name in `failed`. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const ActivityBarsFrame& now, std::string& failed);

    /**
     * Readies the two words of the band switch and the numbers and alphabet of the sum at the rasters draw() gives
     * them under `frame`, a slice of the frame's one `budget` each (UiTextBlock::ready, UiTextBlock::warm), while the
     * inventory layer is not drawn (P0777), so the first frame that draws the band rasters no glyph of its texts.
     */
    void ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget);

    /** The action of the bar a touch at `point` chooses, as last drawn, in `action`; false off the bars. */
    bool hit(const ::godot::Vector2& point, uint32_t& action) const;

    /** Whether a touch at `point` lies on the band switch as last drawn. */
    bool switch_hit(const ::godot::Vector2& point) const;

    /** The strip a touch reaches the bars on (in the mockup's units) in `out`; false while no bar was drawn. */
    bool place(::godot::Rect2& out) const;

    /** The band switch (in the mockup's units) in `out`; false while it was not drawn. */
    bool switch_place(::godot::Rect2& out) const;

    /** The bars as last drawn (in the mockup's units, the youngest first, each with its action and whether it is lit)
     *  in `out`; empty while no bar was drawn. The acceptance's place lines aim a hold at one of them (B6). */
    void bars(std::vector<ActivityBarPlace>& out) const;

private:
    /** Draws the switch: its frame and the word of the content a tap turns the band to. */
    void draw_toggle(UiPen& canvas, const ::godot::Transform2D& frame, uint32_t band);

    /** Lays every bar of places_ as one quad each on `shade`, the vertices in screen pixels (hud_rsm_bar.gdshader). */
    void draw_shaded(UiPen& canvas, const ::godot::Transform2D& frame, UiShade& shade);

    ActivityBarsLayout layout_;                 // hud_bars_x, _base, _w, _gap, _unit, _h, _hit_pad: the strip beside the slots
    ActivityBarsLayout band_layout_;            // hud_band_bars_*: the bars on the whole band, the slots hidden
    uint32_t band_places_ = 0;                  // the places of the band row: floor((hud_frame_width − 2 · x + gap) / (w + gap))
    double dim_ = 0.0;                          // hud_bars_dim_alpha: the cover of a bar whose action is not lit
    double line_ = 0.0;                         // hud_line: the edge of a lit bar
    ::godot::Vector2 text_at_;                  // hud_bars_text_x, hud_bars_text_y: the baseline of the lit sum
    ::godot::Vector2 band_text_at_;             // hud_band_bars_text_x, _text_y: the lit sum over the bars of the band
    ::godot::Vector2 band_text_off_;            // the lit sum over its bar: hud_band_bars_text_x − x beside its left
                                                // edge, hud_band_bars_text_y − (base − h) over its top (Jan 15:57)
    double text_size_ = 0.0;                    // hud_bars_text_size
    double decimals_ = 0.0;                     // hud_bars_text_decimals: the lit sum counted in units
    double decimals_m3_ = 0.0;                  // hud_bars_text_decimals_m3: the lit sum in cubic metres
    ::godot::Rect2 switch_;                     // hud_band_switch_x, _y, _w, _h: the switch in the gap of the dividers over the hand
    double switch_text_size_ = 0.0;             // hud_band_switch_text_size
    double switch_text_dy_ = 0.0;               // hud_band_switch_text_dy: the baseline of the word below the switch's middle
    double switch_alpha_ = 0.0;                 // hud_band_switch_alpha: the cover of the switch's ground
    ::godot::Color ground_;                     // OVERLAY_SHADOW at hud_band_switch_alpha: the ground of the switch
    std::vector<UiTextBlock> words_;            // texts.hud.band.slots, texts.hud.band.bars, by GODOT_RSM_BAND_*
    const ActivityBarsLayout* drawn_layout_ = nullptr;  // the layout of the last draw: hit() and place() ask it
    ActivityBarsLayout shifted_;                // the layout of this frame, moved clear of a resting thumb (hand_lane_x)
    ActivityBandState band_;                    // what the bottom band shows and since when (godot_hud_activity_bars.hpp)
    bool toggled_ = false;                      // toggle() was called since the last step()
    bool switch_drawn_ = false;                 // the switch stood in the last frame: there was a bar to turn to
    bool switch_turns_ = false;                 // a tap on the switch turns the band: the inventory holds content
    ::godot::Color ink_;                        // OVERLAY_INK: the HUD white of the edge and the sum
    std::vector<ActivityBarsAction> actions_;   // hud.bars
    UiTextBlock data_;                          // class d: the sum of the lit bars
    std::vector<ActivityBar> ordered_;          // the bars of the last frame, the youngest first
    std::vector<uint32_t> lit_;                 // the lit actions of the last frame
    std::vector<uint32_t> cubic_;               // the actions whose quantity is cubic metres (hud.bars.<code>.measure)
    std::vector<ActivityBarPlace> places_;      // the bars as last drawn
    ::godot::Ref<::godot::ShaderMaterial> material_;  // hud_rsm_bar.gdshader with its uniforms; null while it did not load
    double lift_ = 0.0;                         // hud_rsm_bar_lift: the top corners' tone toward the HUD white ink_
    double glow_ = 0.0;                         // hud_rsm_bar_glow: a lit bar's top this much more toward ink_
    ActivityGoalBlock goal_;                    // the milestone strip and the record line over the bars of the band (step 7)
    ActivitySessBlock sess_;                    // the session curve of the held bar over the band (EXT.5 item 2)

    bool drawn_ = false;
};

}  // namespace ase::adp::godot
