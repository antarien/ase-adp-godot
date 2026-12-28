#pragma once

/**
 * ASE ADAPTER TESTS - THE DRAWN PLACE OF ONE HUD ELEMENT AGAINST ITS EXACT TARGET ON THE SCREENS HELD ACROSS
 *
 * @file        test_godot_acceptance_uxd.hpp
 * @design      DSGN_067
 * @brief       Scenarios hud_element_place (one element of the series UXD) and hud_tap_place (tap on the drawn place)
 * @description The place criteria AC-AVT-ADP-GODOT-0016 to 0022 judge relations between token places. The lower band of
 *              the run of 2026-12-27 20:53 hung at the top while they stayed green: the drawing moved each token place
 *              by cover.hand once more. hud_element_place judges the place an element is DRAWN at: its token place on
 *              the surface plus every move the drawing adds, read off the source (the frame the composer hands to the
 *              block, and cover.hand in the block's own file), against the targets of kUxdRows. Params: element (the
 *              number of the criterion), moves (further moves by cover.hand, the fault of that run) and shift (units
 *              the element is laid aside). place_miss is the largest distance of its parts to their targets; under a
 *              fault it is the SMALLEST one of the parts the fault reaches, so a counter breaks only when every part
 *              notices. hud_tap_place: the place one element of the lower band answers a tap at, with every move the way
 *              of the tap adds, against its target of kUxdTaps. One sample per screen of kPlaceWindows, in units. Pure
 *              computation.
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
#include "test_godot_acceptance_uxd_rows.hpp"

#include <map>

namespace ase::adp::godot::test {

inline constexpr double kUxdWidth = 800.0;    // the Pixel 8 in units (plan, decision 7)
inline constexpr double kUxdHeight = 360.0;   // the short side in units, the height of every screen held across
inline constexpr double kUxdZoomFoot = 314.0;  // U4 and conflict 1: the zoom rail ends 46 units over the lower edge
inline constexpr double kUxdBars = 51.0;      // E29: the bars of the row on the Pixel 8 between the two thumb places
inline constexpr double kUxdBarsEdge = 131.0;  // E29: the row's distance to each side edge on a touch surface (plan row E29)

/** The code of a source file of the adapter without its comments; empty when it cannot be read. */
inline const std::string& uxd_code(const char* file) {
    static std::map<std::string, std::string> read;
    const auto known = read.find(file);
    if (known != read.end()) {
        return known->second;
    }
    const std::string text = ase::fileio::read_text(
        ase::fileio::path_join(std::string(ASE_ADP_GODOT_ACCEPTANCE_DIR), "../src/" + std::string(file)));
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

/** Whether the code moves a place by cover.hand. */
inline bool uxd_moves(const std::string& code) {
    return code.find("cover.hand") != std::string::npos || code.find("cover_.hand") != std::string::npos ||
           code.find("reach.hand") != std::string::npos;
}

/** The moves by cover.hand a frame expression of the composer carries; false for one this reading does not know. */
inline bool uxd_frame(const std::string& compose, std::string frame, int& moves) {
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
    moves = uxd_moves(compose.substr(body, compose.find("\n}", body) - body)) ? 1 : 0;
    return true;
}

/** How often the drawing moves a part by cover.hand beside its token; false when the source does not show it. */
inline bool uxd_draw_moves(const UxdDraw& draw, int& moves) {
    const std::string& block = uxd_code(draw.file);
    if (block.empty()) {
        return false;
    }
    moves = 0;
    if (draw.call != nullptr) {
        const std::string& compose = uxd_code("godot_hud_compose_draw.cpp");
        const std::string call(draw.call);
        const std::size_t at = compose.find(call);
        if (at == std::string::npos) {
            return false;
        }
        const std::size_t from = at + call.size();
        if (!uxd_frame(compose, compose.substr(from, compose.find(',', from) - from), moves)) {
            return false;
        }
    }
    moves += uxd_moves(block) ? 1 : 0;
    return true;
}

/** The judgement of one element on one screen: its fault and the miss of the parts judged so far. */
struct UxdJudge {
    const HudPlaceSurface& s;
    double frame_w;
    double frame_h;
    int moves;
    double shift;
    int parts = 0;
    double miss = 0.0;
    bool ok = true;

    bool faulty() const { return moves != 0 || shift != 0.0; }
    double at(const char* token) {
        double q = 0.0;
        ok = place_at(token, s, frame_w, frame_h, q) && ok;
        return q;
    }
    /** One part of the element stands `off` units from its target. */
    void part(double off) {
        miss = parts == 0 ? off : faulty() ? std::fmin(miss, off) : std::fmax(miss, off);
        ++parts;
    }
    /** The target x on this screen: a wider surface moves the right edge whole and the middle half. */
    double target(double x, UxdSide side) const {
        const double grown = s.width - kUxdWidth;
        return x + (side == UxdSide::Right ? grown : side == UxdSide::Centre ? 0.5 * grown : 0.0);
    }
    void row(const UxdRow& r) {
        const bool place = r.side != UxdSide::Size;
        int drawn = 0;
        if (place && !uxd_draw_moves(r.draw, drawn)) {
            ok = false;
            return;
        }
        if (moves != 0 && (!place || r.y_token == nullptr)) {
            return;  // a further move changes the heights alone
        }
        double off = 0.0;
        if (r.x_token != nullptr) {
            off = std::fabs(at(r.x_token) + shift - target(r.x, r.side));
        }
        if (r.y_token != nullptr) {
            const double lower = place ? static_cast<double>(drawn + moves) * s.hand : 0.0;
            off = std::fmax(off, std::fabs(at(r.y_token) + shift + lower - r.y));
        }
        part(off);
    }
};

/** The numbers after `key` in the text from `from` on, up to count; false when one is missing. */
inline bool uxd_numbers(const std::string& text, const std::string& key, std::size_t from, double* out, int count) {
    const std::size_t at = from == std::string::npos ? from : text.find(key, from);
    if (at == std::string::npos) {
        return false;
    }
    const char* cursor = text.c_str() + at + key.size();
    for (int k = 0; k < count; ++k) {
        while (*cursor == ' ' || *cursor == ',' || *cursor == '[') {
            ++cursor;
        }
        char* end = nullptr;
        out[k] = std::strtod(cursor, &end);
        if (end == cursor) {
            return false;
        }
        cursor = end;
    }
    return true;
}

/** E14 and E44: the zones and the logical surface of the start configuration against their targets. */
inline void uxd_start(UxdJudge& j, int element) {
    static const std::string start = ase::fileio::read_text(ase::fileio::path_join(
        std::string(ASE_ADP_GODOT_ACCEPTANCE_DIR), "../../../clients/avt-client-android/config/vivarium_start.json"));
    if (element == 44) {
        const std::size_t at = start.find("\"logical_size\"");
        double got[2] = {};
        j.ok = uxd_numbers(start, "\"width\":", at, &got[0], 1) && uxd_numbers(start, "\"height\":", at, &got[1], 1);
        const double unit = kUxdSurface[1] / kUxdHeight;
        for (int k = 0; k < 2; ++k) {
            j.part(std::fabs((got[k] - kUxdSurface[k]) / unit + j.shift));
        }
        return;
    }
    const std::size_t zones = start.find("\"zones\"");
    for (const UxdZone& zone : kUxdZones) {
        double box[4] = {};
        j.ok = uxd_numbers(start, "\"" + std::string(zone.name) + "\":", zones, box, 4) && j.ok;
        for (int k = 0; k < 4; ++k) {
            j.part(std::fabs(0.5 * (box[k] - zone.box[k]) + j.shift));  // two logical pixels to a unit
        }
    }
}

/** The middle of a belt slot, 0 to 9 from the left; answers the slots its side of the belt needs to reach it. */
inline double uxd_slot(UxdJudge& j, int slot, double& x, double& y) {
    const double step = 2.0 * j.at("hud_belt_holster_half") + j.at("hud_belt_slot_gap");
    x = slot < 5 ? j.at("hud_belt_1_x") - step * (4 - slot) : j.at("hud_belt_2_x") + step * (slot - 5);
    y = j.at(slot < 5 ? "hud_belt_1_y" : "hud_belt_2_y");
    return slot < 5 ? 5 - slot : slot - 4;
}

/** The parts of an element that no single token holds. */
inline void uxd_computed(UxdJudge& j, int element) {
    const HudPlaceSurface& s = j.s;
    if (element == 1) {
        j.part(std::fabs(s.height + j.shift - kUxdHeight));  // the short side spans 360 units
    } else if (element == 14 || element == 44) {
        uxd_start(j, element);
    } else if (element == 17 && j.moves == 0) {
        j.part(std::fabs(j.at("hud_figure_zoom_top") + j.at("hud_figure_zoom_length") + j.shift - kUxdZoomFoot));
    } else if (element == 29 && j.moves == 0) {
        const double left = j.at("hud_band_bars_x");
        const double wide = j.at("hud_band_bars_w");
        uint32_t count = 0u;
        double gap = 0.0;
        j.ok = activity_bars_row(s.width, left, wide, j.at("hud_band_bars_gap"), count, gap) && j.ok;
        const double end = left + static_cast<double>(count) * (wide + gap) - gap;
        j.part(std::fabs(end + j.shift - (s.width - kUxdBarsEdge)));  // the last bar ends as far from the right as the first
        if (std::fabs(s.width - kUxdWidth) < 0.001 && !j.faulty()) {
            j.part(std::fabs(static_cast<double>(count) - kUxdBars));
        }
    } else if (element == 104) {
        // K4: the head line, the two rings and the word CORPO stand in equal gaps
        const double reach = j.at("hud_skill_ring_r") + 0.5 * j.at("hud_skill_ring_line");
        const double head = j.at("hud_band_rate_y") + j.at("hud_band_debug_radius");
        const double dcd = j.at("hud_skill_ring_dcd_y") + j.shift;
        const double acd = j.at("hud_skill_ring_acd_y");
        const double first = dcd - reach - head;
        const double second = acd - dcd - 2.0 * reach;
        const double third = j.at("hud_survival_rail_label_y") - acd - reach;
        j.part(std::fmax(std::fabs(first - second), std::fmax(std::fabs(second - third), std::fabs(first - third))));
    } else if (element >= 331 && element <= 340) {
        // K8: five slots on each side of the hand, each one its own place
        const int slot = element - 331;
        double x = 0.0;
        double y = 0.0;
        const double reached = uxd_slot(j, slot, x, y);  // a belt of fewer slots does not draw this one
        int drawn = 0;
        j.ok = uxd_draw_moves(kBelt, drawn) && j.ok;
        const double off = std::fmax(std::fabs(x + j.shift - j.target(kUxdSlots[slot], UxdSide::Centre)),
                                     std::fabs(y + j.shift + static_cast<double>(drawn + j.moves) * s.hand - kUxdSlotY));
        j.part(0.5 * j.at("hud_belt_count") < reached ? s.width : off);
    }
}

/** Scenario hud_element_place: params element, moves and shift; one sample place_miss per screen. */
inline place_acc::Trace hud_element_place(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float element = place_acc::param_of(params, "element");
    const float moves = place_acc::param_of(params, "moves");
    const float shift = place_acc::param_of(params, "shift");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(element) || std::isnan(moves) || std::isnan(shift) || place_book().theme.empty() ||
        place_book().table.empty() || !place_token("hud_frame_width", frame_w) ||
        !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        HudPlaceSurface s;
        if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
            return place_acc::Trace{};
        }
        UxdJudge judge{s, frame_w, frame_h, static_cast<int>(moves), static_cast<double>(shift)};
        for (const UxdRow& row : kUxdRows) {
            if (row.element == static_cast<int>(element)) {
                judge.row(row);
            }
        }
        uxd_computed(judge, static_cast<int>(element));
        if (!judge.ok || judge.parts == 0) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "place_miss", static_cast<float>(judge.miss));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

/** How often the way of a tap to a block moves it by cover.hand; false when the source does not show it. */
inline bool uxd_tap_moves(const std::string& call, const char* block, int& moves) {
    const std::string& compose = uxd_code("godot_hud_compose_hit.cpp");
    const std::size_t at = compose.find(call);
    const std::string& answer = uxd_code(block);
    if (at == std::string::npos || answer.empty()) {
        return false;
    }
    const std::size_t from = at + call.size();
    std::string asked = compose.substr(from, compose.find_first_of(",);", from) - from);
    const std::size_t bound = compose.find(" " + asked + " = ");
    if (asked != "point" && bound != std::string::npos) {
        const std::size_t value = bound + asked.size() + 4u;
        asked = compose.substr(value, compose.find(';', value) - value);
    }
    if (asked != "point" && !uxd_moves(asked)) {
        return false;
    }
    // every other file that tells or takes a place of the lower band has to lay it where the tap asks
    moves = (uxd_moves(asked) ? 1 : 0) + (uxd_moves(answer) ? 1 : 0);
    for (const char* file : kUxdTapFiles) {
        const std::string& code = uxd_code(file);
        if (code.empty()) {
            return false;
        }
        moves = moves == 0 && uxd_moves(code) ? 1 : moves;
    }
    return true;
}

/** The distance of the tap place of an element to its target on this screen; false when the element takes no tap. */
inline bool uxd_tap_miss(UxdJudge& j, int element, double& miss) {
    double x = 0.0;
    double y = 0.0;
    double want_x = 0.0;
    double want_y = 0.0;
    int taps = 0;
    if (element >= 331 && element <= 340) {
        const int slot = element - 331;
        const double reached = uxd_slot(j, slot, x, y);
        want_x = j.target(kUxdSlots[slot], UxdSide::Centre);
        want_y = kUxdSlotY;
        if (!uxd_tap_moves(kUxdBeltTap, kUxdBeltTapFile, taps)) {
            return false;
        }
        if (0.5 * j.at("hud_belt_count") < reached) {
            miss = j.s.width;  // a slot the belt does not lay takes no tap
            return j.ok;
        }
    } else {
        const UxdTap* tap = nullptr;
        for (const UxdTap& known : kUxdTaps) {
            tap = known.element == element ? &known : tap;
        }
        if (tap == nullptr || !uxd_tap_moves(tap->call, tap->file, taps)) {
            return false;
        }
        x = j.at(tap->x_token);
        y = j.at(tap->y_token);
        want_x = j.target(tap->x, tap->side);
        want_y = tap->y;
    }
    miss = std::fmax(std::fabs(x - want_x), std::fabs(y + static_cast<double>(taps + j.moves) * j.s.hand - want_y));
    return j.ok;
}

/** Scenario hud_tap_place: params element and moves (further moves of its tap by cover.hand); tap_miss per screen. */
inline place_acc::Trace hud_tap_place(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float element = place_acc::param_of(params, "element");
    const float moves = place_acc::param_of(params, "moves");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(element) || std::isnan(moves) || !place_token("hud_frame_width", frame_w) ||
        !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        HudPlaceSurface s;
        if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s)) {
            return place_acc::Trace{};
        }
        UxdJudge judge{s, frame_w, frame_h, static_cast<int>(moves), 0.0};
        double miss = 0.0;
        if (!uxd_tap_miss(judge, static_cast<int>(element), miss)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "tap_miss", static_cast<float>(miss));
        if (place_acc::stopped(trace)) {
            break;
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
