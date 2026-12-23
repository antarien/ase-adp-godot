#pragma once

/**
 * ASE GODOT ADAPTER - THE WALK WISH OF THE THUMB ON THE STICK
 *
 * @file        godot_stick_wish.hpp
 * @brief       stick_wish - the deflection of the thumb on the touch stick as forward, strafe, sprint and rush of the figure
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.9 and B0943: the reach of the thumb counts in units of the full
 *              walk (walk_share of the stick radius). Below GODOT_STICK_DEAD_ZONE it asks no walk; above it the live
 *              rest is stretched back to 0..1 and raised to GODOT_STICK_CURVE, so a small deflection asks a slow walk
 *              and the direction of the thumb stands. Past walk_share the sprint rises without a step to the full run
 *              at run_share: every pace between walk and run (PlayerCtrlMovSystem STEP 5). Past run_share the rush rises
 *              without a step to the full rush at the whole stick (PLAN_ASE_VIVARIUM_LANDSCAPE step 3: rush 6 to 7 m/s as
 *              a gait of its own, AC-AVT-PLAYER-0004: the whole stick asks sprint 1 and rush 1); with run_share at the
 *              whole stick there is no room above the run and the rush stays 0.
 *
 *              NO GODOT TYPE: VivariumView::steer_figure_input (godot_vivarium_figure_steer.cpp) hands the offset of
 *              the thumb from the stick origin in screen pixels, up on the screen is negative y; the rule is judged
 *              without a Godot process by the scenario stick_steer of tests/test_godot_acceptance.cpp
 *              (AC-AVT-ADP-GODOT-0003, the unit criterion under the window criterion AC-AVT-CLIENT-ANDROID-0017).
 *
 *              WHY THE CONSTANTS STAND HERE AND NOT IN types.hpp: types.hpp is the constant SSOT of the adapter
 *              and nearly every unit of the adapter includes it, so a line there compiles the whole adapter again
 *              (skill ase-tier-wipe, the way without a wipe). The three numbers belong to this one rule alone, read
 *              by the steer unit and the acceptance program, the two includers of this header, as the boot order
 *              stands in godot_start_hold.hpp beside its own steps.
 *
 *              The pow of the response curve works in float, as ase::math::pow does: the live reach lies in 0..1 and
 *              float keeps far more than the walk speed a step of the thumb can tell; the shaped reach comes back as
 *              double.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-12-05
 * @modified    2026-12-10
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/math/math.hpp>

namespace ase::adp::godot {

constexpr double GODOT_STICK_FULL = 1.0;        // the end of a stick axis and the level of the full run
constexpr double GODOT_STICK_DEAD_ZONE = 0.15;  // reach of the thumb (share of the full walk) below which it asks no walk
constexpr double GODOT_STICK_CURVE = 2.0;       // exponent of the response curve over the live reach of the thumb

/** The walk wish one deflection of the thumb asks: forward and strafe in units of the full walk, sprint and rush 0..1. */
struct StickWish {
    double forward = 0.0;  // positive is ahead along the course of the active camera
    double strafe = 0.0;   // negative is left (PlayerStaInpMovComponent)
    double sprint = 0.0;   // 0 the walk, 1 the full run
    double rush = 0.0;     // 0 the run, 1 the full rush (the whole stick past run_share)
};

/**
 * The wish of the thumb held at (off_x, off_y) screen pixels from the stick origin on a stick of `radius` pixels,
 * whose full walk lies at walk_share and whose full run at run_share of the radius.
 */
inline StickWish stick_wish(double off_x, double off_y, double radius, double walk_share, double run_share) {
    StickWish wish;
    const double length =
        static_cast<double>(ase::math::sqrt(static_cast<float>(off_x * off_x + off_y * off_y)));
    const double share = length / radius;
    const double reach = ase::math::min(GODOT_STICK_FULL, share / walk_share);
    const double live =
        ase::math::max(0.0, (reach - GODOT_STICK_DEAD_ZONE) / (GODOT_STICK_FULL - GODOT_STICK_DEAD_ZONE));
    const double shaped =
        static_cast<double>(ase::math::pow(static_cast<float>(live), static_cast<float>(GODOT_STICK_CURVE)));
    const double gain = length > 0.0 ? shaped / length : 0.0;
    wish.forward = -off_y * gain;
    wish.strafe = off_x * gain;
    const double run_span = run_share - walk_share;
    wish.sprint = run_span > 0.0 ? ase::math::clamp((share - walk_share) / run_span, 0.0, GODOT_STICK_FULL)
                                 : (share >= run_share ? GODOT_STICK_FULL : 0.0);
    const double rush_span = GODOT_STICK_FULL - run_share;
    wish.rush = rush_span > 0.0 ? ase::math::clamp((share - run_share) / rush_span, 0.0, GODOT_STICK_FULL) : 0.0;
    return wish;
}

}  // namespace ase::adp::godot
