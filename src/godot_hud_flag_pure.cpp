/**
 * ASE GODOT ADAPTER - THE BAR OF A FLAG, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_flag_pure.cpp
 * @brief       flag_run: the bar of a flag as long as its widest measured line plus the inner margin, held between the
 *              least and the greatest bar of SHA
 * @description Anhang A rule R2.2 of PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2: widest line + 2 × margin, at least the
 *              least bar, at most the greatest. The flags measure their lines on the face they draw with and hand the
 *              widest here; this file holds no Godot type, so the host test calls it directly.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-28
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_flag_pure.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

double flag_run(double widest, double pad, double run_min, double run_max) {
    const double content = ase::math::max(widest, 0.0) + pad + pad;
    return ase::math::clamp(content, run_min, ase::math::max(run_min, run_max));
}

double flag_text_max(double pad, double run_max) {
    return ase::math::max(run_max - pad - pad, 0.0);
}

void flag_box(double column, double dir, double run, double pad, double& left, double& right) {
    const double from = dir > 0.0 ? column : column - run;
    left = from + pad;
    right = ase::math::max(from + run - pad, left);
}

double flag_side(double x, double left, double right) {
    return right - x >= x - left ? 1.0 : -1.0;
}

double flag_fit(double column, double dir, double run, double left, double right) {
    if (dir > 0.0) {
        return ase::math::max(ase::math::min(column, right - run), left);
    }
    return ase::math::min(ase::math::max(column, left + run), right);
}

double flag_segment_inside(double x0, double y0, double x1, double y1, double left, double top, double right,
                           double bottom) {
    const double dx = x1 - x0;
    const double dy = y1 - y0;
    const double p[4] = {-dx, dx, -dy, dy};
    const double q[4] = {x0 - left, right - x0, y0 - top, bottom - y0};
    double enter = 0.0;
    double leave = 1.0;
    for (int side = 0; side < 4; ++side) {
        if (p[side] == 0.0) {
            if (q[side] <= 0.0) {
                return 0.0;  // parallel to this edge and on or outside it
            }
            continue;
        }
        const double at = q[side] / p[side];
        if (p[side] < 0.0) {
            enter = ase::math::max(enter, at);
        } else {
            leave = ase::math::min(leave, at);
        }
    }
    const double share = leave - enter;  // the share of the segment inside; its square times the squared length
    return enter < leave ? share * share * (dx * dx + dy * dy) : 0.0;
}

bool flag_segment_meets(double x0, double y0, double x1, double y1, double left, double top, double right,
                        double bottom) {
    return flag_segment_inside(x0, y0, x1, y1, left, top, right, bottom) > 0.0;
}

void flag_keep_clear(double ax, double ay, double run, double top_dy, double depth, double keep_left, double keep_top,
                     double keep_right, double keep_bottom, double room_left, double room_top, double room_right,
                     double room_bottom, double& dir, double& ey, double& column) {
    const std::vector<double> keeps = {keep_left, keep_top, keep_right, keep_bottom};
    flag_keep_clear_all(ax, ay, run, top_dy, depth, keeps, room_left, room_top, room_right, room_bottom, dir, ey,
                        column);
}

void flag_keep_clear_all(double ax, double ay, double run, double top_dy, double depth, const std::vector<double>& keeps,
                         double room_left, double room_top, double room_right, double room_bottom, double& dir,
                         double& ey, double& column) {
    // the places with area, four values each; the bar's heights to try: the flag's own, then above and below each
    std::vector<double> areas;
    std::vector<double> heights = {ey};
    for (std::size_t at = 0; at + 3 < keeps.size(); at += 4) {
        if (keeps[at + 2] <= keeps[at] || keeps[at + 3] <= keeps[at + 1]) {
            continue;  // this place has no area
        }
        areas.insert(areas.end(), keeps.begin() + static_cast<std::ptrdiff_t>(at),
                     keeps.begin() + static_cast<std::ptrdiff_t>(at + 4));
        heights.push_back(keeps[at + 1] - depth);   // the bar's height that puts the card's foot on the place's top
        heights.push_back(keeps[at + 3] - top_dy);  // the bar's height that puts the card's head on the place's foot
    }
    if (areas.empty()) {
        return;  // no place has area
    }
    // nearest to the flag's own height first; a stable order keeps above before below at the same distance
    for (std::size_t next = 2; next < heights.size(); ++next) {
        const double height = heights[next];
        std::size_t slot = next;
        while (slot > 1 && ase::math::abs(heights[slot - 1] - ey) > ase::math::abs(height - ey)) {
            heights[slot] = heights[slot - 1];
            --slot;
        }
        heights[slot] = height;
    }
    // whether the card and the bar of the flag at height `at` towards `side` meet one of the places
    const auto meets = [&](double at, double side) {
        const double bend = flag_bend(ax, ay, at, side);
        const double from = flag_fit(bend, side, run, room_left, room_right);
        const double end = from + side * run;
        const double low = ase::math::min(from, end);
        const double high = ase::math::max(from, end);
        for (std::size_t place = 0; place < areas.size(); place += 4) {
            const double keep_left = areas[place];
            const double keep_top = areas[place + 1];
            const double keep_right = areas[place + 2];
            const double keep_bottom = areas[place + 3];
            // the heights compare against the same bounds the tried heights are, so a card set on an edge stays off
            const bool card =
                high > keep_left && low < keep_right && at > keep_top - depth && at < keep_bottom - top_dy;
            if (card || flag_segment_meets(bend, at, end, at, keep_left, keep_top, keep_right, keep_bottom)) {
                return true;
            }
        }
        return false;
    };
    // how long the leader's slant from the anchor to the bend at height `at` towards `side` runs inside the places
    const auto slant = [&](double at, double side) {
        const double bend = flag_bend(ax, ay, at, side);
        double through = 0.0;
        for (std::size_t place = 0; place < areas.size(); place += 4) {
            through += flag_segment_inside(ax, ay, bend, at, areas[place], areas[place + 1], areas[place + 2],
                                           areas[place + 3]);
        }
        return through;
    };
    const double sides[2] = {dir, -dir};
    // the first place in order whose card, bar and slant all miss the places; else, for an anchor from which every
    // slant crosses one (inside it, or beneath it where no card fits below the anchor), the place whose card and bar
    // miss them and whose slants run the shortest way through them
    bool found = false;
    double best_ey = ey;
    double best_dir = dir;
    double best_slant = 0.0;
    for (const double at : heights) {
        if (at + top_dy < room_top || at + depth > room_bottom) {
            continue;  // this height leaves the region
        }
        for (const double side : sides) {
            if (meets(at, side)) {
                continue;
            }
            const double through = slant(at, side);
            if (through <= 0.0) {
                dir = side;
                ey = at;
                column = flag_fit(flag_bend(ax, ay, at, side), side, run, room_left, room_right);
                return;
            }
            if (!found || through < best_slant) {
                found = true;
                best_ey = at;
                best_dir = side;
                best_slant = through;
            }
        }
    }
    if (found) {
        dir = best_dir;
        ey = best_ey;
        column = flag_fit(flag_bend(ax, ay, best_ey, best_dir), best_dir, run, room_left, room_right);
    }
}

double flag_lift(double top, double bottom, double room_top, double room_bottom) {
    if (top < room_top) {
        return room_top - top;
    }
    if (bottom > room_bottom) {
        return ase::math::max(room_bottom - bottom, room_top - top);
    }
    return 0.0;
}

double flag_squeeze(double top, double room_top) {
    return ase::math::max(room_top - top, 0.0);
}

double flag_bend(double ax, double ay, double ey, double dir) {
    return ax + dir * ase::math::abs(ey - ay);
}

std::vector<std::size_t> flag_breaks(const std::vector<double>& word_w, double space_w, double text_max) {
    std::vector<std::size_t> starts;
    double line = 0.0;
    for (std::size_t word = 0; word < word_w.size(); ++word) {
        const double wide = ase::math::max(word_w[word], 0.0);
        // a line opens with the first word, and anew wherever the next word with its space would run past the max
        if (starts.empty() || line + space_w + wide > text_max) {
            starts.push_back(word);
            line = wide;
            continue;
        }
        line += space_w + wide;
    }
    return starts;
}

}  // namespace ase::adp::godot
