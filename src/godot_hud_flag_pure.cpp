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
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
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

bool flag_segment_meets(double x0, double y0, double x1, double y1, double left, double top, double right,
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
                return false;  // parallel to this edge and on or outside it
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
    return enter < leave;
}

void flag_keep_clear(double ax, double ay, double run, double top_dy, double depth, double keep_left, double keep_top,
                     double keep_right, double keep_bottom, double room_left, double room_top, double room_right,
                     double room_bottom, double& dir, double& ey, double& column) {
    if (keep_right <= keep_left || keep_bottom <= keep_top) {
        return;  // keep has no area
    }
    // whether the flag at height `at` towards `side` meets keep: its card, its bar and (with `leader`) its slant
    const auto meets = [&](double at, double side, bool leader) {
        const double bend = flag_bend(ax, ay, at, side);
        const double from = flag_fit(bend, side, run, room_left, room_right);
        const double end = from + side * run;
        const double low = ase::math::min(from, end);
        const double high = ase::math::max(from, end);
        const bool card = high > keep_left && low < keep_right && at + depth > keep_top && at + top_dy < keep_bottom;
        return card || flag_segment_meets(bend, at, end, at, keep_left, keep_top, keep_right, keep_bottom) ||
               (leader && flag_segment_meets(ax, ay, bend, at, keep_left, keep_top, keep_right, keep_bottom));
    };
    const double up = keep_top - depth;      // the bar's height that puts the card's foot on keep's top edge
    const double down = keep_bottom - top_dy;  // the bar's height that puts the card's head on keep's foot
    const bool up_first = ey - up <= down - ey;
    const double heights[3] = {ey, up_first ? up : down, up_first ? down : up};
    const bool anchor_in = ax > keep_left && ax < keep_right && ay > keep_top && ay < keep_bottom;
    for (const double at : heights) {
        if (at + top_dy < room_top || at + depth > room_bottom) {
            continue;  // this height leaves the region
        }
        for (const double side : {dir, -dir}) {
            if (!meets(at, side, !anchor_in)) {
                dir = side;
                ey = at;
                column = flag_fit(flag_bend(ax, ay, at, side), side, run, room_left, room_right);
                return;
            }
        }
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
