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
