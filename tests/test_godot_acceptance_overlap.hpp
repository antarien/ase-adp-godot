#pragma once

/**
 * ASE ADAPTER TESTS - NO HUD ELEMENT LIES ON ANOTHER ONE DRAWN IN THE SAME PICTURE
 *
 * @file        test_godot_acceptance_overlap.hpp
 * @design      DSGN_067
 * @brief       Scenarios hud_overlap (two drawn elements in one state) and hud_thumb_clear (elements on a thumb place)
 * @description Lays the drawn box of every element that stands without a tap from its tokens, as its drawing block does,
 *              and measures the deepest overlap of two elements shown in one picture. THE STATES: the empty hand with
 *              its hint, the empty hand with a message, a held tool, the full watering can with the rain line, and the
 *              activity bars over the whole band (VivariumHud::draw_inventory shows slots or bars, never both). Two
 *              elements that share no state never judge each other (ARCH_ASE_AUT, the overlap depends on the state). A
 *              text box runs from the cap height to the baseline; its width is the longest line the block writes. Left
 *              out as the plan decides: windows and rows that open on a tap and lie over the rest (conflicts 2 and 3)
 *              and tap areas, which draw nothing (12:27). One sample per screen of kPlaceWindows, overlap_depth in
 *              units. fault 1 moves the hand band by cover.hand once more, as the run of 2026-12-27 20:53 drew it.
 *
 *              THE THUMB PLACES are judged by hud_thumb_clear, one criterion each: param element 19 is the resting
 *              stick ring, 20 the resting cross. On a touch surface both are drawn in every state of the band while the
 *              player camera stands (godot_vivarium_figure_controls.cpp), so every element of every state counts. The
 *              place is the disc about the rest centre with the reach of the ring or the cross; thumb_overlap is the
 *              depth to which the deepest drawn area enters it, in units: the bag, drawn as a filled disc, counts as
 *              its disc, every other element as its box. cover 1 lays the bag sign on the rest centre.
 *
 *              WHAT GIVES WAY TO A THUMB is laid as the drawing lays it on a touch surface, through its own functions of
 *              godot_hud_hand_lane.hpp: the divider ends at the thumb zones, a line of a held thing, the rain line and
 *              the bars move by hand_lane_x, a slot sinks by hand_lane_drop, the word of the food stands only where
 *              hand_lane_clear lets it. Where the longest text finds no room, the free piece of its column is laid, since
 *              a shorter text still stands there. A held thing shows with and without a message, two states: only beside
 *              the message does a moved line yield to it. The depth is measured here and never by those functions.
 *              thumb_depth without give_way lays all of it at the token places; test_godot_acceptance.cpp holds that
 *              this stays red.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00003 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_place.hpp"

#include "ase/adp/godot/godot_hud_hand_lane.hpp"

namespace ase::adp::godot::test {

// The states of the picture, one bit each.
inline constexpr unsigned kShowRest = 1u;    // the empty hand with its hint
inline constexpr unsigned kShowToast = 2u;   // the empty hand with a message in place of the hint
inline constexpr unsigned kShowBars = 16u;   // the activity bars hold the band
inline constexpr unsigned kShowBusy = 32u | 64u;         // a thing in the hand and a message over it
inline constexpr unsigned kShowHeld = 4u | 32u;          // a tool in the hand, without and with a message
inline constexpr unsigned kShowWater = 8u | 64u;         // the watering can in the hand, rain is coming; the same two
inline constexpr unsigned kShowThing = kShowHeld | kShowWater;
inline constexpr unsigned kShowSlots = kShowRest | kShowToast | kShowThing;
inline constexpr unsigned kShowAll = kShowSlots | kShowBars;

inline constexpr double kOverlapCap = 0.72;      // the height of a capital over the font size
inline constexpr double kOverlapAdvance = 0.6;   // the advance of a letter over the font size
inline constexpr double kOverlapHours = 24.0;    // the sun row spans one day of 24 HORAX
inline constexpr int kOverlapArcPieces = 24;     // the strap's arc in straight pieces
inline constexpr double kOverlapHandBars = 20.0;  // the bars of one held tool

/** The drawn box of one element and the states it shows in; boxes of one element never judge each other. */
struct HudArea {
    int element;
    unsigned shows;
    double left;
    double top;
    double right;
    double bottom;
    bool round = false;  // drawn as the disc that fills the box

    /** The distance of (x, y) from the drawn area; 0 inside it. */
    double away(double x, double y) const {
        if (round) {
            return std::fmax(0.0, std::hypot(0.5 * (left + right) - x, 0.5 * (top + bottom) - y) - 0.5 * (right - left));
        }
        return std::hypot(std::fmax(0.0, std::fmax(left - x, x - right)), std::fmax(0.0, std::fmax(top - y, y - bottom)));
    }
};

/** Reads tokens on one surface and lays areas; ok turns false at the first token that is missing. */
struct HudAreaLayer {
    const HudPlaceSurface& s;
    double frame_w;
    double frame_h;
    double lower = 0.0;  // the move of the hand band under the fault
    std::vector<HudArea> areas;
    int element = 0;
    bool ok = true;
    bool give_way = true;  // on a touch surface the divider and the held lines clear the thumbs, as they are drawn
    HandLane lane{};       // laid by overlap_hand; off without touch or without give_way

    double at(const char* token) {
        double q = 0.0;
        ok = place_at(token, s, frame_w, frame_h, q) && ok;
        return q;
    }
    void box(unsigned shows, double left, double top, double right, double bottom, bool low = false) {
        const double dy = low ? lower : 0.0;
        areas.push_back(HudArea{element, shows, left, top + dy, right, bottom + dy});
    }
    /** A line of `letters` at the baseline y; anchor 0 starts at x, 0.5 stands on it, 1 ends there. */
    void text(unsigned shows, double x, double y, double size, double letters, double anchor, bool low = false) {
        const double wide = letters * kOverlapAdvance * size;
        box(shows, x - anchor * wide, y - kOverlapCap * size, x + (1.0 - anchor) * wide, y, low);
    }
    /** The lane in a state with a message or without one: only beside the message does a moved line yield to it. */
    HandLane lane_in(bool busy) const {
        HandLane one = lane;
        one.toast_right = busy ? lane.toast_right : lane.toast_left;
        return one;
    }
    /** A line of a held thing: moved by the lane of the drawing; without room the free piece of its column. */
    void held(unsigned shows, double x, double y, double size, double letters, double anchor) {
        const double wide = letters * kOverlapAdvance * size;
        const bool left_side = x - anchor * wide < lane.lo;
        for (const bool busy : {false, true}) {
            const unsigned state = busy ? shows & kShowBusy : shows & ~kShowBusy;
            const HandLane one = lane_in(busy);
            double moved = x;
            if (hand_lane_x(one, anchor, wide, y, size, moved)) {
                text(state, moved, y, size, letters, anchor, true);
                continue;
            }
            double from = left_side ? one.lo : one.right_start;
            double to = left_side ? one.left_end : one.hi;
            if (one.toast_right > one.toast_left && y - size < one.toast_bottom && y > one.toast_top) {
                to = left_side ? std::fmin(to, one.toast_left) : to;       // the piece ends where the message begins
                from = left_side ? from : std::fmax(from, one.toast_right);  // or begins where it ends
            }
            if (to > from) {
                box(state, from, y - kOverlapCap * size, to, y, true);
            }
        }
    }
    /**
     * A row of bars from x, `wide` long and `high` tall on `base`: it moves with its sum, or both are left out. The
     * sum is judged as a line of its own too: where the row stands clear and its sum does not, the sum alone yields.
     */
    void bars(unsigned shows, double x, double wide, double base, double high, double sum_x, double sum_y, double size) {
        const double letters = 8.0;
        const double sum_wide = letters * kOverlapAdvance * size;
        for (const bool busy : {false, true}) {
            const unsigned state = busy ? shows & kShowBusy : shows & ~kShowBusy;
            const HandLane one = lane_in(busy);
            double moved = x;
            if (state != 0u && (hand_lane_clear(one, x, base - high, x + wide, base) ||
                                hand_lane_x(one, 0.0, wide, base, high, moved))) {
                box(state, moved, base - high, moved + wide, base, true);
                double sum = sum_x + moved - x;
                if (hand_lane_clear(one, sum, sum_y - size, sum + sum_wide, sum_y) ||
                    hand_lane_x(one, 0.0, sum_wide, sum_y, size, sum)) {
                    text(state, sum, sum_y, size, letters, 0.0, true);
                }
            }
        }
    }
    void circle(unsigned shows, double x, double y, double r, bool low = false) {
        box(shows, x - r, y - r, x + r, y + r, low);
    }
    /** An element whose own ink is a filled disc; circle() stays for a sign whose ink may reach into the corners. */
    void disc(unsigned shows, double x, double y, double r, bool low = false) {
        circle(shows, x, y, r, low);
        areas.back().round = true;
    }
};

/** The head band and both rails with the zoom rail. */
inline void overlap_frame(HudAreaLayer& l) {
    ++l.element;  // E2 to E5: the sky arc with its two lines
    l.box(kShowAll, l.at("hud_arc_hit_x"), l.at("hud_arc_hit_y"), l.at("hud_arc_hit_x") + l.at("hud_arc_hit_w"),
          l.at("hud_arc_hit_y") + l.at("hud_arc_hit_h"));
    ++l.element;  // E7
    const double rate = 0.5 * l.at("hud_band_rate_size");
    l.box(kShowAll, l.at("hud_band_rate_x"), l.at("hud_band_rate_y") - rate, l.at("hud_band_rate_right"),
          l.at("hud_band_rate_y") + rate);
    ++l.element;  // E8
    const double sun = 0.5 * l.at("hud_band_sun_size");
    l.box(kShowAll, l.at("hud_band_sun_x") - sun, l.at("hud_band_sun_y") - sun,
          l.at("hud_band_sun_x") + kOverlapHours * l.at("hud_band_sun_step") + sun, l.at("hud_band_sun_y") + sun);
    ++l.element;  // E10
    l.circle(kShowAll, l.at("hud_band_debug_x"), l.at("hud_band_debug_y"), l.at("hud_band_debug_radius"));
    for (const char* y : {"hud_skill_ring_dcd_y", "hud_skill_ring_acd_y"}) {
        ++l.element;  // E11: the ring and its word on the left
        const double x = l.at("hud_skill_ring_x");
        l.circle(kShowAll, x, l.at(y), l.at("hud_skill_ring_r") + 0.5 * l.at("hud_skill_ring_line"));
        l.text(kShowAll, x + l.at("hud_skill_ring_word_dx"), l.at(y) + l.at("hud_skill_ring_word_dy"),
               l.at("hud_skill_ring_word_size"), 3.0, 1.0);
    }
    ++l.element;  // E53
    l.circle(kShowAll, l.at("hud_figure_switch_x"), l.at("hud_figure_switch_y"),
             l.at("hud_figure_switch_radius") + 0.5 * l.at("hud_figure_switch_line"));
    ++l.element;  // E24: the widest notice
    const double notice = l.at("hud_rsm_notice_y");
    l.box(kShowAll, l.at("hud_rsm_notice_x"), notice - kOverlapCap * l.at("hud_rsm_notice_size"),
          l.at("hud_rsm_notice_x") + l.at("hud_rsm_notice_max_w"), notice);
    ++l.element;  // E13: the word SINAIS runs upwards from its pivot, the line down to the history sign
    const double word = l.at("hud_rail_label_size");
    l.box(kShowAll, l.at("hud_rail_label_x") - kOverlapCap * word,
          l.at("hud_rail_label_y") - 6.0 * kOverlapAdvance * word, l.at("hud_rail_label_x"), l.at("hud_rail_label_y"));
    const double sign = 0.5 * l.at("hud_rail_system_size");
    l.box(kShowAll, l.at("hud_rail_x") - sign, l.at("hud_rail_top"), l.at("hud_rail_x") + sign,
          l.at("hud_rail_system_y") + sign);
    ++l.element;  // E15: the word CORPO runs downwards, the line down to the pulse, whose box is its size on each side
    const double body = l.at("hud_survival_rail_label_size");
    l.box(kShowAll, l.at("hud_survival_rail_label_x"), l.at("hud_survival_rail_label_y"),
          l.at("hud_survival_rail_label_x") + kOverlapCap * body,
          l.at("hud_survival_rail_label_y") + 5.0 * kOverlapAdvance * body);
    const double pulse = l.at("hud_survival_rail_pulse_size");
    l.box(kShowAll, l.at("hud_survival_rail_x") - pulse, l.at("hud_survival_rail_top"),
          l.at("hud_survival_rail_x") + pulse, l.at("hud_rail_system_y") + pulse);
    ++l.element;  // E17: from the cap of the plus over the near end to the symbol under the foot
    const double zoom = l.at("hud_figure_zoom_x");
    const double mark = l.at("hud_figure_zoom_sign_size");
    l.box(kShowAll, zoom - 0.5 * mark, l.at("hud_figure_zoom_top") + l.at("hud_figure_zoom_plus_dy") - kOverlapCap * mark,
          zoom + 0.5 * mark, l.at("hud_figure_zoom_top") + l.at("hud_figure_zoom_length") +
                                 l.at("hud_figure_zoom_symbol_dy") + l.at("hud_figure_zoom_symbol_size"));
}

/** The hand band: slots, hand, bag, lines of the thing, messages, bars, switch and handle. */
inline void overlap_hand(HudAreaLayer& l) {
    const double hand_x = l.at("hud_hand_x");
    const double hand_y = l.at("hud_hand_y");
    const double left_from = l.at("hud_hand_divider_left_from");
    const double left_to = l.at("hud_hand_divider_left_to");
    const double right_from = l.at("hud_hand_divider_right_from");
    const double right_to = l.at("hud_hand_divider_right_to");
    l.lane.on = l.give_way && l.s.touch > 0.5;
    l.lane.touch = l.lane.on;
    l.lane.stick_x = l.at("hud_figure_stick_rest_x");
    l.lane.orbit_x = l.at("hud_figure_orbit_rest_x");
    // the message over a held thing, its box as Toast::box hands it to the lane
    const double busy_size = l.at("hud_hand_toast_size");
    const double busy_half = 0.5 * 20.0 * kOverlapAdvance * busy_size;
    l.lane.toast_left = hand_x - busy_half;
    l.lane.toast_right = hand_x + busy_half;
    l.lane.toast_bottom = l.at("hud_hand_toast_busy_y");
    l.lane.toast_top = l.lane.toast_bottom - busy_size;
    l.lane.lo = l.at("hud_figure_stick_zone_x") + l.at("hud_figure_stick_zone_w");
    l.lane.hi = l.at("hud_figure_orbit_zone_x");
    l.lane.left_end = left_to;
    l.lane.right_start = right_from;
    l.lane.stick_y = l.at("hud_figure_stick_rest_y");
    l.lane.orbit_y = l.at("hud_figure_orbit_rest_y");
    l.lane.reach = l.at("hud_figure_stick_radius");
    l.lane.cross_reach = l.at("hud_figure_orbit_cross_reach");
    ++l.element;  // E32: the diamond, empty with its word under it
    l.circle(kShowSlots, hand_x, hand_y, l.at("hud_hand_radius"), true);
    l.text(kShowRest | kShowToast, hand_x, hand_y + l.at("hud_hand_empty_label_dy"), l.at("hud_hand_empty_label_size"),
           9.0, 0.5, true);
    const double half = l.at("hud_belt_holster_half");
    const double step = 2.0 * half + l.at("hud_belt_slot_gap");
    const int side = static_cast<int>(0.5 * l.at("hud_belt_count"));
    for (int k = 0; k < side; ++k) {
        const double slots[2][2] = {{l.at("hud_belt_1_x") - step * k, l.at("hud_belt_1_y")},
                                    {l.at("hud_belt_2_x") + step * k, l.at("hud_belt_2_y")}};
        for (const auto& slot : slots) {
            ++l.element;  // E33: every slot by itself, sunk clear of a thumb's disc
            const double sunk = hand_lane_drop(l.lane, slot[0] - half, slot[1] - half, slot[0] + half, slot[1] + half);
            l.circle(kShowSlots, slot[0], slot[1] + sunk, half, true);
        }
    }
    ++l.element;  // K8: the strap's arc, its chord on arc_y, its sag below the middle
    const double reach = l.at("hud_belt_2_x") + step * (side - 1) + l.at("hud_belt_arc_reach") - hand_x;
    const double line = 0.5 * l.at("hud_belt_line");
    for (int k = 0; k < kOverlapArcPieces; ++k) {
        const double a = -1.0 + 2.0 * k / kOverlapArcPieces;
        const double b = -1.0 + 2.0 * (k + 1) / kOverlapArcPieces;
        const double ya = l.at("hud_belt_arc_y") + l.at("hud_belt_arc_sag") * (1.0 - a * a);
        const double yb = l.at("hud_belt_arc_y") + l.at("hud_belt_arc_sag") * (1.0 - b * b);
        l.box(kShowSlots, hand_x + a * reach, std::fmin(ya, yb) - line, hand_x + b * reach, std::fmax(ya, yb) + line,
              true);
    }
    ++l.element;  // E34 with its load; the ring of E61 stands inside it by design
    // godot_hud_bag_icon.cpp draws the pack as a filled disc of this radius
    l.disc(kShowSlots, l.at("hud_bag_icon_x"), l.at("hud_bag_icon_y"), l.at("hud_bag_icon_radius"), true);
    l.text(kShowSlots, l.at("hud_bag_icon_x"), l.at("hud_bag_icon_y") + l.at("hud_bag_icon_load_dy"),
           l.at("hud_bag_icon_load_size"), 9.0, 0.5, true);
    ++l.element;  // E61: the word of the food over the bag, left out where it reaches into a thumb's disc
    const double food_x = l.at("hud_survival_food_word_x");
    const double food_y = l.at("hud_survival_food_word_y");
    const double food = l.at("hud_survival_food_word_size");
    const double food_half = 0.5 * 8.0 * kOverlapAdvance * food;
    if (hand_lane_clear(l.lane, food_x - food_half, food_y - food, food_x + food_half, food_y)) {
        l.text(kShowSlots, food_x, food_y, food, 8.0, 0.5, true);
    }
    ++l.element;  // E30: both spans, on a touch surface only between the thumb zones, as HandSlot::draw ends them
    const double rule = 0.5 * l.at("hud_hand_divider_line");
    const double rule_y = l.at("hud_hand_divider_y");
    const double rule_lo = l.lane.on ? l.lane.lo : std::fmin(left_from, right_from);
    const double rule_hi = l.lane.on ? l.lane.hi : std::fmax(left_to, right_to);
    const double spans[2][2] = {{left_from, left_to}, {right_from, right_to}};
    for (const auto& span : spans) {
        const double from = std::fmax(rule_lo, std::fmin(rule_hi, span[0]));
        const double to = std::fmax(rule_lo, std::fmin(rule_hi, span[1]));
        if (to > from) {
            l.box(kShowSlots, from, rule_y - rule, to, rule_y + rule, true);
        }
    }
    ++l.element;  // E31
    l.box(kShowAll, l.at("hud_band_switch_x"), l.at("hud_band_switch_y"),
          l.at("hud_band_switch_x") + l.at("hud_band_switch_w"), l.at("hud_band_switch_y") + l.at("hud_band_switch_h"),
          true);
    ++l.element;  // E55
    l.text(kShowRest, hand_x, l.at("hud_hand_hint_y"), l.at("hud_hand_hint_size"), 29.0, 0.5, true);
    ++l.element;  // E40: over the free band, higher while a thing is in the hand
    l.text(kShowToast | kShowBars, hand_x, l.at("hud_hand_toast_y"), l.at("hud_hand_toast_size"), 20.0, 0.5, true);
    l.text(kShowBusy, hand_x, l.at("hud_hand_toast_busy_y"), busy_size, 20.0, 0.5, true);
    ++l.element;  // E35: the name of the thing
    l.held(kShowThing, l.at("hud_hand_title_x"), l.at("hud_hand_title_y"), l.at("hud_hand_title_size"), 10.0, 0.0);
    ++l.element;  // the instruction of the thing
    l.held(kShowThing, l.at("hud_hand_title_x"), l.at("hud_hand_hint_line_y"), l.at("hud_hand_hint_line_size"), 20.0, 0.0);
    ++l.element;  // the case line under it
    l.held(kShowThing, l.at("hud_hand_title_x"), l.at("hud_hand_case_y"), l.at("hud_hand_case_size"), 16.0, 0.0);
    ++l.element;  // E39: the root line of the ground, over the reading
    l.held(kShowHeld, l.at("hud_hand_root_text_x"), l.at("hud_hand_root_text_y"), l.at("hud_hand_root_text_size"), 20.0,
           1.0);
    ++l.element;  // E59
    l.circle(kShowWater, l.at("hud_hand_rain_glyph_x"), l.at("hud_hand_rain_glyph_y"),
             0.5 * l.at("hud_hand_rain_glyph_size"), true);
    l.held(kShowWater, l.at("hud_hand_rain_text_x"), l.at("hud_hand_rain_text_y"), l.at("hud_hand_rain_text_size"), 14.0,
           0.0);
    ++l.element;  // E36: the label of the reading
    l.held(kShowThing, l.at("hud_hand_reading_x"), l.at("hud_hand_reading_label_y"), l.at("hud_hand_reading_label_size"),
           5.0, 1.0);
    ++l.element;  // E36: its value
    l.held(kShowThing, l.at("hud_hand_reading_x"), l.at("hud_hand_reading_value_y"), l.at("hud_hand_reading_value_size"),
           6.0, 1.0);
    ++l.element;  // E37 with its word
    l.circle(kShowThing, l.at("hud_hand_put_away_x"), l.at("hud_hand_put_away_y"), 0.5 * l.at("hud_hand_put_away_size"),
             true);
    l.text(kShowThing, l.at("hud_hand_put_away_x"), l.at("hud_hand_put_away_label_y"),
           l.at("hud_hand_put_away_label_size"), 7.0, 0.5, true);
    ++l.element;  // E54 with its sum
    l.bars(kShowThing, l.at("hud_bars_x"), kOverlapHandBars * (l.at("hud_bars_w") + l.at("hud_bars_gap")),
           l.at("hud_bars_base"), l.at("hud_bars_h"), l.at("hud_bars_text_x"), l.at("hud_bars_text_y"),
           l.at("hud_bars_text_size"));
    ++l.element;  // E29 from edge to edge with its sum
    l.bars(kShowBars, l.at("hud_band_bars_x"), l.s.width - 2.0 * l.at("hud_band_bars_x"), l.at("hud_band_bars_base"),
           l.at("hud_band_bars_h"), l.at("hud_band_bars_text_x"), l.at("hud_band_bars_text_y"),
           l.at("hud_bars_text_size"));
    ++l.element;  // E41: the handle in the lower left corner
    l.box(kShowAll, l.at("hud_debug_handle_x"), l.at("hud_debug_handle_y"),
          l.at("hud_debug_handle_x") + l.at("hud_debug_handle_w"),
          l.at("hud_debug_handle_y") + l.at("hud_debug_handle_h"), true);
}

/** The deepest overlap of two elements shown in one picture on the surface; false without a token. */
inline bool overlap_depth(bool fault, const PlaceWindow& w, double frame_w, double frame_h, double& depth, int& pairs) {
    HudPlaceSurface s;
    if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
        return false;
    }
    HudAreaLayer layer{s, frame_w, frame_h, fault ? s.hand : 0.0, {}, 0, true};
    overlap_frame(layer);
    overlap_hand(layer);
    depth = 0.0;
    pairs = 0;
    for (std::size_t i = 0u; i < layer.areas.size(); ++i) {
        for (std::size_t k = i + 1u; k < layer.areas.size(); ++k) {
            const HudArea& a = layer.areas[i];
            const HudArea& b = layer.areas[k];
            if (a.element == b.element || (a.shows & b.shows) == 0u) {
                continue;
            }
            const double across = std::fmin(a.right, b.right) - std::fmax(a.left, b.left);
            const double down = std::fmin(a.bottom, b.bottom) - std::fmax(a.top, b.top);
            const double both = std::fmin(across, down);
            pairs += both > 0.0 ? 1 : 0;
            depth = std::fmax(depth, both);
        }
    }
    return layer.ok;
}

/** Scenario hud_overlap: param fault (0 the tree as it stands, 1 the hand band moved once more). */
inline place_acc::Trace hud_overlap(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float fault = place_acc::param_of(params, "fault");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(fault) || place_book().theme.empty() || place_book().table.empty() ||
        !place_token("hud_frame_width", frame_w) || !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        double depth = 0.0;
        int pairs = 0;
        if (!overlap_depth(fault >= 0.5f, w, frame_w, frame_h, depth, pairs)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "overlap_pairs", static_cast<float>(pairs));
        place_acc::record(trace, "overlap_depth", static_cast<float>(depth));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

/** The depth to which the deepest drawn box enters the thumb place on the surface; false without a token. */
inline bool thumb_depth(bool stick, bool cover, const PlaceWindow& w, double frame_w, double frame_h, double& depth,
                        bool give_way = true) {
    HudPlaceSurface s;
    if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
        return false;
    }
    HudAreaLayer layer{s, frame_w, frame_h, 0.0, {}, 0, true, give_way};
    overlap_frame(layer);
    overlap_hand(layer);
    const double x = layer.at(stick ? "hud_figure_stick_rest_x" : "hud_figure_orbit_rest_x");
    const double y = layer.at(stick ? "hud_figure_stick_rest_y" : "hud_figure_orbit_rest_y");
    const double reach = layer.at(stick ? "hud_figure_stick_radius" : "hud_figure_orbit_cross_reach");
    if (cover) {
        ++layer.element;
        layer.circle(kShowSlots, x, y, layer.at("hud_bag_icon_radius"));
    }
    depth = 0.0;
    for (const HudArea& a : layer.areas) {
        depth = std::fmax(depth, reach - a.away(x, y));
    }
    return layer.ok;
}

/** Scenario hud_thumb_clear: params element (19 stick ring, 20 cross) and cover (1 lays the bag sign on it). */
inline place_acc::Trace hud_thumb_clear(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float element = place_acc::param_of(params, "element");
    const float cover = place_acc::param_of(params, "cover");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (!(element == 19.0f || element == 20.0f) || std::isnan(cover) || place_book().theme.empty() ||
        place_book().table.empty() || !place_token("hud_frame_width", frame_w) ||
        !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        double depth = 0.0;
        if (!thumb_depth(element == 19.0f, cover >= 0.5f, w, frame_w, frame_h, depth)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "thumb_overlap", static_cast<float>(depth));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
