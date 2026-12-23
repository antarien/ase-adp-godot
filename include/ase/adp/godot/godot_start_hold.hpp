#pragma once

/**
 * ASE GODOT ADAPTER - THE STEP THAT HOLDS THE START SCREEN
 *
 * @file        godot_start_hold.hpp
 * @brief       Which step of the initialisation holds the start screen, in the one order of the bar
 * @description The start screen (usecase:100387 view the plant) lifts once the patches are announced, the
 *              brooks carried, the scene built, the sky and the clock known, the figure file loaded, every
 *              unit past its first load, a jump landed and the quiet frames rendered (VivariumView::follow_initialisation). The step still
 *              missing first, in the order of VivariumView::initialisation_progress, holds the screen: the log
 *              names it in held_by=, the bar shows its word from texts.hold_* (B0357). That order stands here
 *              once, so the name, the word and the hold of the screen follow from the same choice and a step
 *              added to the bar cannot stand in one of them and miss in another.
 *
 *              NO GODOT TYPE: the view fills StartHoldReading from its own state each frame
 *              (godot_vivarium_clock.cpp); the order is tested without a Godot process
 *              (tests/test_godot_start_hold.cpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-21
 * @modified    2026-12-11
 * @version     00.00.26.00029 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

constexpr uint8_t GODOT_HOLD_PATCHES = 0;    // the patches of the start configuration are not announced yet
constexpr uint8_t GODOT_HOLD_BROOKS = 1;     // the stream port carries fewer brooks than the start configuration
constexpr uint8_t GODOT_HOLD_GROUND = 2;     // the terrain port or the ground cell port carried no ground yet
constexpr uint8_t GODOT_HOLD_SCENE = 3;      // a part of the scene does not stand yet (terrain, streams, templates, organs, focus)
constexpr uint8_t GODOT_HOLD_SKY_CLOCK = 4;  // the sky port or the clock port carried no record yet
constexpr uint8_t GODOT_HOLD_FIGURE = 5;     // the figure file still loads in the WorkerThreadPool
constexpr uint8_t GODOT_HOLD_PHYSICS = 6;    // a figure of the body port does not stand on ground ase-physics answered yet
constexpr uint8_t GODOT_HOLD_UNITS = 7;      // a loaded unit has not ended its first load and its warm-up yet
constexpr uint8_t GODOT_HOLD_JUMP = 8;       // a jump waits for ase-time's verdict on its request number
constexpr uint8_t GODOT_HOLD_RENDER = 9;     // every part stands; the quiet frames are rendered
constexpr uint8_t GODOT_HOLD_STEPS = 10;     // number of steps, the length of every table indexed by a step
constexpr double GODOT_INIT_GROUND_STEP = 1.0;   // the ground step of the bar, beside the GODOT_INIT_STEPS of host/types.hpp
constexpr double GODOT_INIT_PHYSICS_STEP = 1.0;  // the physics step of the bar, beside the GODOT_INIT_STEPS of host/types.hpp
constexpr double GODOT_INIT_UNITS_STEP = 1.0;    // the units step of the bar, beside the GODOT_INIT_STEPS of host/types.hpp
constexpr uint64_t GODOT_HOLD_STEP_FLOOR_MS = 10;  // wall-clock ms every step stands in the screen before the next one shows (AC-AVT-CLIENT-ANDROID-0007 step_floor_ms, Betreiberansage 10 ms)

/**
 * What the view knows of its initialisation in one frame, each true once its step no longer holds.
 */
struct StartHoldReading {
    bool patches_announced = false;  // the host announced the patches of the start configuration
    bool brooks_carried = false;     // the stream port carries at least the brooks of the start configuration
    bool ground_laid = false;        // the view holds a ground: terrain samples and ground cells of the latest read
    bool scene_built = false;        // all GODOT_INIT_SCENE_PARTS parts of the scene stand
    bool sky_and_clock = false;      // the sky port and the clock port both carried their records
    bool figure_loading = false;     // the figure file still loads (this one holds while true)
    bool figures_standing = false;   // every figure of the body port stands on ground ase-physics answered (HUB_PHYS_STAND_GRND)
    bool units_ready = false;        // every unit of the bundle reported its first load and its warm-up over
    bool jumping = false;            // a jump is running (this one holds while true)
};

/**
 * The step that holds the screen: the first one still missing in the order of the bar, GODOT_HOLD_RENDER once
 * none of the others holds.
 */
[[nodiscard]] uint8_t start_hold_step(const StartHoldReading& reading);

/**
 * The step the screen shows in this frame: it passes every step of a boot in the order of the bar and never jumps
 * over one, also a step whose part already stood before the step before it ended (VM100 avt_window_walk
 * 20261202-085632: brooks=1/1 stood while patches held, so brooks_ms=0 in the time list, AC-AVT-0007). `shown` is
 * the step of the previous frame (GODOT_HOLD_STEPS before the first, which shows GODOT_HOLD_PATCHES), `shown_ms` the
 * wall-clock ms it has stood. A step still missing at or before `shown` is shown at once, a later one only once
 * `shown` stood GODOT_HOLD_STEP_FLOOR_MS, and then only the next step; the jump is passed only while one runs.
 */
[[nodiscard]] uint8_t start_hold_shown(uint8_t shown, uint64_t shown_ms, const StartHoldReading& reading);

/**
 * The name of a step as the log writes it after held_by= and prev=, and as the time list of the start screen names
 * it: "patches", "brooks", "ground", "scene", "sky_clock", "figure", "physics", "units", "jump", "render"; "render" for a
 * value at or above GODOT_HOLD_STEPS.
 */
[[nodiscard]] const char* start_hold_name(uint8_t step);

}  // namespace ase::adp::godot
