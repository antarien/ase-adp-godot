#pragma once

/**
 * ASE GODOT ADAPTER - THE BAR OF THE START SCREEN
 *
 * @file        godot_start_bar.hpp
 * @brief       How far the one bar of the start screen stands: never back, never by leaps, full only as it lifts
 * @description The bar shows measured work (PLAN_ASE_VIVARIUM_PREP_LOADER V6). Its goal is the sum of the phases of every unit
 *              and of the client's own steps over a total that stands from the first frame on, so a unit that
 *              loads beside others can only raise it. What the screen draws follows that goal at a bounded pace:
 *
 *                - it never falls, whatever order the units report in,
 *                - it rises by at most GODOT_BAR_FRAME_MAX in one frame,
 *                - it stays at GODOT_BAR_HELD_MAX at most while one condition of the lift is missing,
 *                - it runs full once every condition stands, and the screen lifts in the frame it is full.
 *
 *              No Godot type: the acceptance program drives it without a window (AC-AVT-ADP-GODOT-0028).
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

#include <cstdint>

namespace ase::adp::godot {

constexpr double GODOT_BAR_PER_SECOND = 1.5;   // share of the bar it can fill in one second: the whole bar in 0.67 s
constexpr double GODOT_BAR_FRAME_MAX = 0.04;   // share it rises by in one frame at most, also after a frame that took long
constexpr double GODOT_BAR_HELD_MAX = 0.99;    // share it stands at at most while a condition of the lift is missing

/** The bar as the screen draws it, kept between two frames; a new boot begins with a fresh one. */
struct GodotStartBar {
    double   shown = 0.0;       // the share drawn, 0 to 1
    uint64_t stepped_ms = 0u;   // wall-clock ms of the previous step, 0 before the first
    bool     after_jump = false;  // the screen of a time jump: the units stand already, the client steps carry the bar
};

/** The goal of the bar: `units` phases reported as a sum of shares, `steps` client steps as a sum of shares. */
[[nodiscard]] double start_bar_goal(double units, uint32_t unit_count, double steps, uint32_t step_count);

/** Carries the bar one frame on towards `goal`; `complete` is true once every condition of the lift stands. */
void start_bar_step(GodotStartBar& bar, double goal, bool complete, uint64_t now_ms);

/** True in the frame the bar is full, which is the frame the screen lifts. */
[[nodiscard]] bool start_bar_full(const GodotStartBar& bar);

/** The whole percent of the bar, rounded down: 100 stands only once the bar is full. */
[[nodiscard]] uint32_t start_bar_percent(const GodotStartBar& bar);

}  // namespace ase::adp::godot
