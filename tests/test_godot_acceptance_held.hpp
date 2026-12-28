#pragma once

/**
 * ASE ADAPTER TESTS - A HELD THING'S LINES CLEAR OF THE RESTING THUMBS
 *
 * @file        test_godot_acceptance_held.hpp
 * @design      DSGN_067
 * @brief       Scenario hud_held_clear: one line beside a held thing on a touch surface, at its place or not drawn
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE E35, E36, E39 and the operator's rule of 2026-12-28 05:33: the resting
 *              stick ring (E19) and the orbit cross (E20) keep their place, the movable element gives way or hides by
 *              context. While a thing is held on a touch surface, HandSlot and HandMode draw each line beside it
 *              through hand_lane_x (godot_hud_hand_lane.cpp). This scenario lays the line from its tokens with the
 *              box hud_overlap gives a text (the cap height over the baseline, letters times kOverlapAdvance times
 *              the size; the letters are the ones overlap_hand lays for the same line), runs it through the same
 *              hand_lane_x, and measures held_miss on each screen of kPlaceWindows: the largest of the depth to which
 *              the drawn box enters the disc of its thumb (the ring's or the cross's reach about the rest centre, as
 *              hud_thumb_clear lays it) and the distance of the drawn line from its target. THE TARGET is derived
 *              here, not taken from the rule: a line of the left column that reaches into the stick zone starts at
 *              hud_figure_stick_zone_x + _w, one of the right column that reaches into the orbit zone ends at
 *              hud_figure_orbit_zone_x, and a line the column (hud_hand_divider_left_to, _right_from) has no room
 *              for is not drawn; a line drawn where the target hides it, or hidden where the target places it,
 *              counts its whole width. Every other number comes from the criterion or the token values of the tree.
 *              lane 0 draws the line at its token place, as the drawing did before the lane, and turns red.
 *              PARTS: 1 the name (E35), 2 the instruction (K6), 3 the case line, 4 the reading (E36, label and value),
 *              5 the root line (E39).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_overlap.hpp"

#include <ase/adp/godot/godot_hud_hand_lane.hpp>

#include <cmath>
#include <vector>

namespace ase::adp::godot::test {

/** One line of a held thing: its part, its tokens, the letters of its longest text and its anchor (0 start, 1 end). */
struct HeldLine {
    int part;
    const char* x_token;
    const char* y_token;
    const char* size_token;
    double letters;
    double anchor;
};

inline constexpr HeldLine kHeldLines[] = {
    {1, "hud_hand_title_x", "hud_hand_title_y", "hud_hand_title_size", 10.0, 0.0},
    {2, "hud_hand_title_x", "hud_hand_hint_line_y", "hud_hand_hint_line_size", 20.0, 0.0},
    {3, "hud_hand_title_x", "hud_hand_case_y", "hud_hand_case_size", 16.0, 0.0},
    {4, "hud_hand_reading_x", "hud_hand_reading_label_y", "hud_hand_reading_label_size", 5.0, 1.0},
    {4, "hud_hand_reading_x", "hud_hand_reading_value_y", "hud_hand_reading_value_size", 6.0, 1.0},
    {5, "hud_hand_root_text_x", "hud_hand_root_text_y", "hud_hand_root_text_size", 20.0, 1.0},
};

/** held_miss of every line of `part` on the touch surface of `w`; false without a token. */
inline bool held_miss(int part, bool lane_on, const PlaceWindow& w, double frame_w, double frame_h, double& miss) {
    HudPlaceSurface s;
    if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
        return false;
    }
    HudAreaLayer l{s, frame_w, frame_h, 0.0, {}, 0, true};
    HandLane lane;
    lane.on = lane_on;
    lane.lo = l.at("hud_figure_stick_zone_x") + l.at("hud_figure_stick_zone_w");
    lane.hi = l.at("hud_figure_orbit_zone_x");
    lane.left_end = l.at("hud_hand_divider_left_to");
    lane.right_start = l.at("hud_hand_divider_right_from");
    lane.stick_y = l.at("hud_figure_stick_rest_y");
    lane.orbit_y = l.at("hud_figure_orbit_rest_y");
    lane.reach = l.at("hud_figure_stick_radius");
    lane.cross_reach = l.at("hud_figure_orbit_cross_reach");
    const double stick_x = l.at("hud_figure_stick_rest_x");
    const double orbit_x = l.at("hud_figure_orbit_rest_x");
    miss = 0.0;
    for (const HeldLine& line : kHeldLines) {
        if (line.part != part) {
            continue;
        }
        const double size = l.at(line.size_token);
        const double y = l.at(line.y_token);
        const double wide = line.letters * kOverlapAdvance * size;
        const double at_x = l.at(line.x_token);
        double x = at_x;
        const bool drawn = hand_lane_x(lane, line.anchor, wide, y, size, x);
        // the target, from the zones and the column alone
        const double left = at_x - line.anchor * wide;
        const bool left_side = line.anchor < 0.5;
        const double thumb_y = left_side ? lane.stick_y : lane.orbit_y;
        const double thumb_reach = left_side ? lane.reach : lane.cross_reach;
        const bool in_band = y > thumb_y - thumb_reach && y - size < thumb_y + thumb_reach;
        const bool reaches = in_band && (left_side ? left < lane.lo : left + wide > lane.hi);
        double target_left = left;
        bool target_drawn = true;
        if (lane_on && reaches) {
            target_left = left_side ? lane.lo : lane.hi - wide;
            target_drawn = left_side ? target_left + wide <= lane.left_end : target_left >= lane.right_start;
        }
        if (drawn != target_drawn) {
            miss = std::fmax(miss, wide);
            continue;
        }
        if (!drawn) {
            continue;
        }
        const double drawn_left = x - line.anchor * wide;
        miss = std::fmax(miss, std::fabs(drawn_left - target_left));
        // the depth into the thumb's disc, as hud_thumb_clear measures it
        const HudArea box{0, kShowThing, drawn_left, y - kOverlapCap * size, drawn_left + wide, y};
        miss = std::fmax(miss, thumb_reach - box.away(left_side ? stick_x : orbit_x, thumb_y));
    }
    return l.ok;
}

/** Scenario hud_held_clear: params part (1 to 5, see the head) and lane (1 the drawing's lane, 0 none). */
inline place_acc::Trace hud_held_clear(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float part = place_acc::param_of(params, "part");
    const float lane = place_acc::param_of(params, "lane");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(part) || part < 1.0f || part > 5.0f || std::isnan(lane) || place_book().theme.empty() ||
        place_book().table.empty() || !place_token("hud_frame_width", frame_w) ||
        !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        double miss = 0.0;
        if (!held_miss(static_cast<int>(part), lane >= 0.5f, w, frame_w, frame_h, miss)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "held_miss", static_cast<float>(miss));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
