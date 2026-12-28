#pragma once

/**
 * ASE ADAPTER TESTS - THE ANCHOR ZONE AND THE DRAWN PLACE OF EVERY HUD ELEMENT ON THE SCREENS HELD ACROSS
 *
 * @file        test_godot_acceptance_anchor.hpp
 * @design      DSGN_067
 * @brief       Scenario hud_anchor_place: zone, drawn place, tap place and right axis of the HUD elements
 * @description The place criteria AC-AVT-ADP-GODOT-0016 to 0022 judge the token places alone. The lower band of the run
 *              of 2026-12-27 20:53 hung at the top while they stayed green: the drawing moved each token place by
 *              cover.hand once more. This scenario judges the place an element is DRAWN at: its token place on the
 *              surface plus every move the drawing adds, read off the source (the frame the composer hands to the
 *              block, and cover.hand in the block's own file). kAnchors holds one row per element with its zone and
 *              its place on the Pixel 8 (800 x 360 units) of PLAN_ASE_VIVARIUM_LANDSCAPE, element table and K1 to K9.
 *              Rule 1: the element stands in its zone. Rule 2: it stands on its place, from the edge or middle it is
 *              anchored to. Rule 3: every file that answers a finger moves the lower band as the drawing does. Rule 4:
 *              the zoom rail stands on the axis of CORPO between its history sign and the hand band's foot line.
 *              One sample per screen of kPlaceWindows, anchor_miss in units. fault 1 lays the fault of the rule: the
 *              second move of the lower band (rules 1 to 3), the axis of the mockup (rule 4). Pure computation.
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

#include "test_godot_acceptance_place.hpp"

#include <map>

namespace ase::adp::godot::test {

/** The vertical zone of an element: the head, the lower third with the hand band, or the free middle. */
enum class AnchorRow { Top, Middle, Bottom };

/** The horizontal anchor: an axis is the narrow column on the screen's edge, a side its half, Centre the middle. */
enum class AnchorSide { LeftAxis, Left, Centre, Right, RightAxis };

/** One element: its tokens, its place on the Pixel 8, its zone, and where it is drawn. */
struct AnchorElement {
    const char* element;  // the row of the plan's element table
    const char* x_token;
    const char* y_token;
    double x;
    double y;
    AnchorSide side;
    AnchorRow row;
    const char* call;  // the composer's draw call up to the frame it hands over; nullptr: the block lays its own frame
    const char* file;  // the block's drawing file under adapter/ase-adp-godot/src
};

inline constexpr double kAnchorWidth = 800.0;    // the Pixel 8 in units (plan, decision 7)
inline constexpr double kAnchorHeadEnd = 168.0;  // the head band ends at 168 units (plan, Regeln der Querformat-Spalte)
inline constexpr double kAnchorFootFrom = 240.0;  // the lower third: hud_window_max_bottom, no window reaches below it
inline constexpr double kAnchorAxis = 28.0;       // the zone rail: 56 logical pixels, two to a unit (plan E14)
inline constexpr double kAnchorZoomFoot = 46.0;   // U4 and conflict 1: the zoom rail ends at 314 of 360 units
inline constexpr double kAnchorMockupAxis = -2.0;  // the mockup laid the zoom rail at 788 beside CORPO at 790

inline constexpr AnchorElement kAnchors[] = {
    // the head band
    {"E3", "hud_arc_hit_x", "hud_arc_hit_y", 256.0, 18.0, AnchorSide::Left, AnchorRow::Top, "arc_.draw(canvas, ",
     "godot_hud_sky_arc.cpp"},
    {"E7", "hud_band_rate_x", "hud_band_rate_y", 738.0, 12.0, AnchorSide::Right, AnchorRow::Top,
     "band_.draw(canvas, ", "godot_hud_ui_frame_rate.cpp"},
    {"E8", "hud_band_sun_x", "hud_band_sun_y", 20.0, 119.0, AnchorSide::LeftAxis, AnchorRow::Top,
     "band_.draw(canvas, ", "godot_hud_sky_band.cpp"},
    {"E9", "hud_band_hit_x", "hud_band_hit_y", 8.0, 110.0, AnchorSide::LeftAxis, AnchorRow::Top,
     "band_.draw(canvas, ", "godot_hud_sky_band.cpp"},
    {"E10", "hud_band_debug_x", "hud_band_debug_y", 780.0, 12.0, AnchorSide::RightAxis, AnchorRow::Top,
     "band_.draw(canvas, ", "godot_hud_sky_band.cpp"},
    {"E11 DCD", "hud_skill_ring_x", "hud_skill_ring_dcd_y", 780.0, 42.083, AnchorSide::RightAxis, AnchorRow::Top,
     "rings_.draw(canvas, ", "godot_hud_skill_rings_draw.cpp"},
    {"E11 ACD", "hud_skill_ring_x", "hud_skill_ring_acd_y", 780.0, 73.167, AnchorSide::RightAxis, AnchorRow::Top,
     "rings_.draw(canvas, ", "godot_hud_skill_rings_draw.cpp"},
    {"E53", "hud_figure_switch_x", "hud_figure_switch_y", 20.0, 42.083, AnchorSide::LeftAxis, AnchorRow::Top, nullptr,
     "godot_hud_figure_switch.cpp"},
    {"E24", "hud_rsm_notice_x", "hud_rsm_notice_y", 9.0, 15.2, AnchorSide::LeftAxis, AnchorRow::Top, nullptr,
     "godot_hud_rsm_notice_draw.cpp"},
    // the left axis SINAIS and the right axis CORPO on the same heights (K1, K2)
    {"E13 word", "hud_rail_label_x", "hud_rail_label_y", 6.8, 92.25, AnchorSide::LeftAxis, AnchorRow::Top,
     "rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"},
    {"E13 top", "hud_rail_x", "hud_rail_top", 10.0, 104.85, AnchorSide::LeftAxis, AnchorRow::Top,
     "rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"},
    {"E13 first sign", "hud_rail_x", "hud_rail_dot_y", 10.0, 112.669, AnchorSide::LeftAxis, AnchorRow::Top,
     "rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"},
    {"E48", "hud_rail_x", "hud_rail_state_y", 10.0, 142.031, AnchorSide::LeftAxis, AnchorRow::Top,
     "survival_.draw_states(canvas, ", "godot_hud_survival_rail_states.cpp"},
    {"E13 foot", "hud_rail_x", "hud_rail_bottom", 10.0, 250.875, AnchorSide::LeftAxis, AnchorRow::Bottom,
     "rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"},
    {"E13 history", "hud_rail_x", "hud_rail_system_y", 10.0, 259.875, AnchorSide::LeftAxis, AnchorRow::Bottom,
     "rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"},
    {"E15 word", "hud_survival_rail_label_x", "hud_survival_rail_label_y", 793.2, 92.25, AnchorSide::RightAxis,
     AnchorRow::Top, "survival_.draw_body(canvas, ", "godot_hud_survival_body_rail_draw.cpp"},
    {"E15 top", "hud_survival_rail_x", "hud_survival_rail_top", 790.0, 104.85, AnchorSide::RightAxis, AnchorRow::Top,
     "survival_.draw_body(canvas, ", "godot_hud_survival_body_rail_draw.cpp"},
    {"E15 first row", "hud_survival_rail_x", "hud_survival_rail_row_y", 790.0, 112.669, AnchorSide::RightAxis,
     AnchorRow::Top, "survival_.draw_body(canvas, ", "godot_hud_survival_body_rail_draw.cpp"},
    {"E15 foot", "hud_survival_rail_x", "hud_survival_rail_bottom", 790.0, 250.875, AnchorSide::RightAxis,
     AnchorRow::Bottom, "survival_.draw_body(canvas, ", "godot_hud_survival_body_rail_draw.cpp"},
    // the free middle: the rings on the screen's middle, the bag windows right of it (K9)
    {"E21", "hud_year_x", "hud_year_y", 400.0, 149.1, AnchorSide::Centre, AnchorRow::Middle, "sheet_.draw(canvas, ",
     "godot_hud_year_ring.cpp"},
    {"E23", "hud_sys_x", "hud_sys_y", 400.0, 219.6, AnchorSide::Centre, AnchorRow::Middle, "system_.draw(canvas, ",
     "godot_hud_system_ring.cpp"},
    {"E27", "hud_pouch_x", "hud_pouch_y", 564.0, 100.0, AnchorSide::Right, AnchorRow::Middle, "window_.draw(canvas, ",
     "godot_hud_bag_window.cpp"},
    {"E28", "hud_bag_x", "hud_bag_y", 564.0, 100.0, AnchorSide::Right, AnchorRow::Middle, "window_.draw(canvas, ",
     "godot_hud_bag_window.cpp"},
    // the thumb zones in the lower corners (decision 9), judged at their resting ring and cross
    {"E19", "hud_figure_stick_rest_x", "hud_figure_stick_rest_y", 90.0, 265.1, AnchorSide::Left, AnchorRow::Bottom,
     nullptr, "godot_vivarium_figure_controls.cpp"},
    {"E20", "hud_figure_orbit_rest_x", "hud_figure_orbit_rest_y", 710.0, 265.1, AnchorSide::Right, AnchorRow::Bottom,
     nullptr, "godot_vivarium_figure_controls.cpp"},
    // the hand band and the readings over it
    {"E29", "hud_band_bars_x", "hud_band_bars_base", 27.0, 348.0, AnchorSide::LeftAxis, AnchorRow::Bottom,
     "bars_.draw(canvas, ", "godot_hud_activity_bars_draw.cpp"},
    {"E54", "hud_bars_x", "hud_bars_base", 451.0, 292.0, AnchorSide::Right, AnchorRow::Bottom, "bars_.draw(canvas, ",
     "godot_hud_activity_bars_draw.cpp"},
    {"E31", "hud_band_switch_x", "hud_band_switch_y", 378.0, 264.842, AnchorSide::Centre, AnchorRow::Bottom,
     "bars_.draw(canvas, ", "godot_hud_activity_bars_draw.cpp"},
    {"E30", "hud_hand_x", "hud_hand_divider_y", 400.0, 272.0, AnchorSide::Centre, AnchorRow::Bottom,
     "hand_.draw(canvas, ", "godot_hud_hand_slot.cpp"},
    {"E32", "hud_hand_x", "hud_hand_y", 400.0, 312.0, AnchorSide::Centre, AnchorRow::Bottom, "hand_.draw(canvas, ",
     "godot_hud_hand_slot.cpp"},
    {"E55", "hud_hand_x", "hud_hand_hint_y", 400.0, 257.842, AnchorSide::Centre, AnchorRow::Bottom,
     "hand_.draw(canvas, ", "godot_hud_hand_slot.cpp"},
    {"E36", "hud_hand_reading_x", "hud_hand_reading_label_y", 776.0, 262.211, AnchorSide::RightAxis, AnchorRow::Bottom,
     "hand_.draw(canvas, ", "godot_hud_hand_slot.cpp"},
    {"E37", "hud_hand_put_away_x", "hud_hand_put_away_y", 758.0, 312.0, AnchorSide::Right, AnchorRow::Bottom,
     "hand_.draw(canvas, ", "godot_hud_hand_slot.cpp"},
    {"E59", "hud_hand_rain_glyph_x", "hud_hand_rain_glyph_y", 28.0, 257.211, AnchorSide::LeftAxis, AnchorRow::Bottom,
     "hand_.draw(canvas, ", "godot_hud_hand_mode.cpp"},
    {"E33 left", "hud_belt_1_x", "hud_belt_1_y", 355.2, 319.0, AnchorSide::Centre, AnchorRow::Bottom,
     "belt_.draw(canvas, ", "godot_hud_belt_holster.cpp"},
    {"E33 right", "hud_belt_2_x", "hud_belt_2_y", 444.8, 319.0, AnchorSide::Centre, AnchorRow::Bottom,
     "belt_.draw(canvas, ", "godot_hud_belt_holster.cpp"},
    {"E33 arc", "hud_hand_x", "hud_belt_arc_y", 400.0, 341.0, AnchorSide::Centre, AnchorRow::Bottom,
     "belt_.draw(canvas, ", "godot_hud_belt_holster.cpp"},
    {"E34", "hud_bag_icon_x", "hud_bag_icon_y", 46.0, 316.0, AnchorSide::Left, AnchorRow::Bottom,
     "bag_icon_.draw(canvas, ", "godot_hud_bag_icon.cpp"},
    {"E40", "hud_hand_x", "hud_hand_toast_y", 400.0, 264.316, AnchorSide::Centre, AnchorRow::Bottom,
     "toast_.draw(canvas, ", "godot_hud_toast.cpp"},
    {"E61", "hud_survival_food_centre_x", "hud_survival_food_centre_y", 46.0, 316.0, AnchorSide::Left,
     AnchorRow::Bottom, "survival_.draw_context(canvas, ", "godot_hud_survival_spoil_ring.cpp"},
    {"E41 handle", "hud_debug_handle_x", "hud_debug_handle_y", 3.0, 349.0, AnchorSide::LeftAxis, AnchorRow::Bottom,
     "debug_.draw(canvas, ", "godot_hud_debug_layer.cpp"},
};

// The files that answer a finger on the lower band: the tap, the told places, the areas no world sign covers, the
// put-away swipe, the frame's drag, and the drop places of the bridge.
inline constexpr const char* kAnchorTapFiles[] = {
    "godot_hud_compose_hit.cpp", "godot_hud_compose_place.cpp", "godot_hud_compose_place_taken.cpp",
    "godot_hud_compose_gesture.cpp", "godot_hud_compose.cpp", "godot_hud_drag_layer.cpp",
    "godot_vivarium_hud_place.cpp"};

/** The code of a source file of the adapter without its comments; empty when it cannot be read. */
inline const std::string& anchor_code(const std::string& file) {
    static std::map<std::string, std::string> read;
    const auto known = read.find(file);
    if (known != read.end()) {
        return known->second;
    }
    const std::string text =
        ase::fileio::read_text(ase::fileio::path_join(std::string(ASE_ADP_GODOT_ACCEPTANCE_DIR), "../src/" + file));
    std::string code;
    std::size_t at = 0u;
    while (at < text.size()) {
        if (text.compare(at, 2u, "//") == 0) {
            at = text.find('\n', at);
        } else if (text.compare(at, 2u, "/*") == 0) {
            at = text.find("*/", at);
            at = at == std::string::npos ? at : at + 2u;
        } else {
            code.push_back(text[at]);
            ++at;
        }
        if (at == std::string::npos) {
            break;
        }
    }
    return read.emplace(file, code).first->second;
}

/** Whether the code of the file moves a place by cover.hand. */
inline bool anchor_moves(const std::string& code) {
    return code.find("cover.hand") != std::string::npos || code.find("cover_.hand") != std::string::npos ||
           code.find("reach.hand") != std::string::npos;
}

/** The moves by cover.hand a frame expression of the composer carries; false for one this reading does not know. */
inline bool anchor_frame(const std::string& compose, std::string frame, int& moves) {
    // a local name stands for what it is bound to ("hand = frame;", "hand = hand_frame(frame);")
    const std::size_t bound = compose.find(" " + frame + " = ");
    if (frame != "frame" && bound != std::string::npos) {
        const std::size_t from = bound + frame.size() + 4u;
        frame = compose.substr(from, compose.find(';', from) - from);
    }
    if (frame == "frame") {
        moves = 0;
        return true;
    }
    const std::size_t open = frame.find("_frame(frame)");
    if (open == std::string::npos) {
        return false;
    }
    const std::size_t body = compose.find("VivariumHud::" + frame.substr(0u, open) + "_frame(");
    if (body == std::string::npos) {
        return false;
    }
    moves = anchor_moves(compose.substr(body, compose.find("\n}", body) - body)) ? 1 : 0;
    return true;
}

/** How often the drawing moves the element by cover.hand beside its token; false when the source does not show it. */
inline bool anchor_draw_moves(const AnchorElement& e, int& moves) {
    const std::string& block = anchor_code(e.file);
    if (block.empty()) {
        return false;
    }
    moves = 0;
    if (e.call != nullptr) {
        const std::string& compose = anchor_code("godot_hud_compose_draw.cpp");
        const std::string call(e.call);
        const std::size_t at = compose.find(call);
        if (at == std::string::npos) {
            return false;
        }
        const std::size_t from = at + call.size();
        if (!anchor_frame(compose, compose.substr(from, compose.find(',', from) - from), moves)) {
            return false;
        }
    }
    moves += anchor_moves(block) ? 1 : 0;
    return true;
}

/** The distance of v outside from .. to, 0 inside. */
inline double anchor_outside(double v, double from, double to) {
    return std::fmax(0.0, std::fmax(from - v, v - to));
}

/** The largest miss of the rule on the window w; false without a token or a drawing the source shows. */
inline bool anchor_rule_miss(int rule, bool fault, const PlaceWindow& w, double frame_w, double frame_h, double& miss) {
    HudPlaceSurface s;
    if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
        return false;
    }
    miss = 0.0;
    if (rule == 3) {
        int drawn = 0;
        for (const AnchorElement& e : kAnchors) {
            if (std::string(e.element) == "E33 left" && !anchor_draw_moves(e, drawn)) {
                return false;
            }
        }
        for (const char* file : kAnchorTapFiles) {
            const std::string& code = anchor_code(file);
            if (code.empty()) {
                return false;
            }
            const int taps = (anchor_moves(code) ? 1 : 0) + (fault ? 1 : 0);
            miss = std::fmax(miss, std::fabs(static_cast<double>(taps - drawn) * s.hand));
        }
        return true;
    }
    if (rule == 4) {
        double x = 0.0, top = 0.0, length = 0.0, axis = 0.0, history = 0.0, sign = 0.0;
        if (!place_at("hud_figure_zoom_x", s, frame_w, frame_h, x) ||
            !place_at("hud_figure_zoom_top", s, frame_w, frame_h, top) ||
            !place_at("hud_figure_zoom_length", s, frame_w, frame_h, length) ||
            !place_at("hud_survival_rail_x", s, frame_w, frame_h, axis) ||
            !place_at("hud_rail_system_y", s, frame_w, frame_h, history) ||
            !place_at("hud_rail_system_size", s, frame_w, frame_h, sign)) {
            return false;
        }
        miss = std::fabs((fault ? axis + kAnchorMockupAxis : x) - axis);
        miss = std::fmax(miss, std::fabs(top + length - (s.height - kAnchorZoomFoot)));
        miss = std::fmax(miss, history + 0.5 * sign - top);  // it begins under CORPO's history sign
        return length > 0.0;
    }
    if (rule != 1 && rule != 2) {
        return false;
    }
    for (const AnchorElement& e : kAnchors) {
        double x = 0.0;
        double y = 0.0;
        int moves = 0;
        if (!place_at(e.x_token, s, frame_w, frame_h, x) || !place_at(e.y_token, s, frame_w, frame_h, y) ||
            !anchor_draw_moves(e, moves)) {
            return false;
        }
        moves += fault && e.row == AnchorRow::Bottom ? 1 : 0;
        y += static_cast<double>(moves) * s.hand;
        const bool right = e.side == AnchorSide::Right || e.side == AnchorSide::RightAxis;
        const bool centre = e.side == AnchorSide::Centre;
        if (rule == 2) {
            const double grown = s.width - kAnchorWidth;  // a wider surface moves the right edge whole, the middle half
            miss = std::fmax(miss, std::fabs(x - (e.x + (right && e.x_token != std::string("hud_bars_x") ? grown
                                                         : centre || right                               ? 0.5 * grown
                                                                                                         : 0.0))));
            miss = std::fmax(miss, std::fabs(y - e.y));  // across, the short side is the height: 360 units everywhere
            continue;
        }
        const double half = 0.5 * s.width;
        const double third = s.width / 3.0;
        switch (e.side) {
            case AnchorSide::LeftAxis:
                miss = std::fmax(miss, anchor_outside(x, 0.0, kAnchorAxis));
                break;
            case AnchorSide::Left:
                miss = std::fmax(miss, anchor_outside(x, 0.0, half));
                break;
            case AnchorSide::Centre:
                miss = std::fmax(miss, anchor_outside(x, third, 2.0 * third));
                break;
            case AnchorSide::Right:
                miss = std::fmax(miss, anchor_outside(x, half, s.width));
                break;
            case AnchorSide::RightAxis:
                miss = std::fmax(miss, anchor_outside(x, s.width - kAnchorAxis, s.width));
                break;
        }
        switch (e.row) {
            case AnchorRow::Top:
                miss = std::fmax(miss, anchor_outside(y, 0.0, kAnchorHeadEnd));
                break;
            case AnchorRow::Middle:
                miss = std::fmax(miss, anchor_outside(y, 0.0, kAnchorFootFrom));
                break;
            case AnchorRow::Bottom:
                miss = std::fmax(miss, anchor_outside(y, kAnchorFootFrom, s.height));
                break;
        }
    }
    return true;
}

/** Scenario hud_anchor_place: params rule (1 to 4) and fault (0 the tree as it stands, 1 the counter). */
inline place_acc::Trace hud_anchor_place(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float rule = place_acc::param_of(params, "rule");
    const float fault = place_acc::param_of(params, "fault");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(rule) || std::isnan(fault) || place_book().theme.empty() || place_book().table.empty() ||
        !place_token("hud_frame_width", frame_w) || !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        double miss = 0.0;
        if (!anchor_rule_miss(static_cast<int>(rule), fault >= 0.5f, w, frame_w, frame_h, miss)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "anchor_miss", static_cast<float>(miss));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
