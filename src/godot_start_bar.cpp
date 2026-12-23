/**
 * ASE GODOT ADAPTER - THE BAR OF THE START SCREEN
 *
 * @file        godot_start_bar.cpp
 * @brief       The goal of the bar and the bounded pace at which the drawn share follows it
 * @description Described in godot_start_bar.hpp. VivariumView::follow_initialisation steps the bar once per frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_start_bar.hpp>
#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

constexpr double MS_PER_SECOND = 1000.0;  // milliseconds of one second
constexpr double BAR_PERCENT = 100.0;     // the full bar in percent

}  // anonymous namespace

double start_bar_goal(double units, uint32_t unit_count, double steps, uint32_t step_count) {
    const double total = static_cast<double>(unit_count) + static_cast<double>(step_count);
    return total > 0.0 ? ase::math::clamp((units + steps) / total, 0.0, 1.0) : 0.0;
}

void start_bar_step(GodotStartBar& bar, double goal, bool complete, uint64_t now_ms) {
    const uint64_t past_ms = bar.stepped_ms == 0u || now_ms < bar.stepped_ms ? 0u : now_ms - bar.stepped_ms;
    bar.stepped_ms = now_ms;
    const double pace = ase::math::min(static_cast<double>(past_ms) / MS_PER_SECOND * GODOT_BAR_PER_SECOND, GODOT_BAR_FRAME_MAX);
    const double target = complete ? 1.0 : ase::math::min(goal, GODOT_BAR_HELD_MAX);
    bar.shown = ase::math::max(bar.shown, ase::math::min(target, bar.shown + pace));
}

bool start_bar_full(const GodotStartBar& bar) {
    return bar.shown >= 1.0;
}

uint32_t start_bar_percent(const GodotStartBar& bar) {
    return start_bar_full(bar) ? static_cast<uint32_t>(BAR_PERCENT)
                               : static_cast<uint32_t>(bar.shown * BAR_PERCENT);
}

}  // namespace ase::adp::godot
