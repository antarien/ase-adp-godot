/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW FIGURE STEERING
 *
 * @file        godot_vivarium_figure_steer.cpp
 * @brief       VivariumView::steer_figure_input - W A S D, Shift, Space and the phone's stick to the stick port, before the host step
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.4 and 07.9: the stick of the figure this seat leads goes to the host
 *              port of ase-pl-avatar (GodotHostResourceManager::steer_figure) in every frame BEFORE the host advances,
 *              so a press of W reaches ase-player in the host step of the same frame and the frame drawn after it
 *              shows the first step. Sent after the step, in follow_figure, a press waited one whole frame: the window
 *              run of build v00.134.47.06747 on vm100 saw the first move 32.5 ms after W went down and the first stand
 *              33.1 ms after it went up, against the 30 ms of AC-AVT-CLIENT-ANDROID-0003 (register T0304).
 *
 *              It stands apart from godot_vivarium_figure.cpp because its reason to change is the moment the stick is
 *              read and what shapes it: the key levels, the dead zone and the response curve of the thumb. follow_figure
 *              runs after the host step and changes with what a frame draws. The figure it steers is the one the
 *              controls name (VivariumFigureControls::led, led_self), set by follow_figure from the body port of the
 *              frame before; a figure its player does not lead takes no stick, the AI steers it (07.11).
 *
 *              The pow of the response curve works in float, as ase::math::pow does: the live reach lies in 0..1 and
 *              float keeps far more than the walk speed a step of the thumb can tell; the shaped reach comes back as double.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/input.hpp>

namespace ase::adp::godot {

namespace {

/**
 * THE STICK OF THE DESKTOP AND THE PHONE. A pressed key moves its axis to the end of the range; the thumb's reach
 * counts in units of the full walk, shaped by the dead zone and the response curve (B0943).
 */
constexpr double kSteerAxisFull = 1.0;          // a pressed key moves its stick axis to the end of its range
constexpr double kFigureLevelOn = 1.0;           // sprint and jump: the level of a pressed key
constexpr double kFigureStickDeadZone = 0.15;    // reach of the thumb (share of the full walk) below which it asks no walk
constexpr double kFigureStickCurve = 2.0;        // exponent of the response curve over the live reach of the thumb

/** The level of one stick key: kSteerAxisFull while it is held, else 0. */
double axis_key(const ::godot::Input* input, ::godot::Key key) {
    return input->is_key_pressed(key) ? kSteerAxisFull : 0.0;
}

}  // namespace

void VivariumView::steer_figure_input() {
    const ::godot::Input* input = ::godot::Input::get_singleton();
    const VivariumFigureControls& controls = figure_state_.figure_controls_;
    // no scene, no input or no figure of this seat yet: nothing to steer, and no released stick is owed
    if (scene_state_.scene_ == nullptr || input == nullptr || controls.led == 0) {
        return;
    }

    // the stick (07.4): forward and sideways from W A S D; the course they walk along is the course of the
    // active camera, read by ase-pl-avatar from ase-camera. A released stick is sent once more with both axes
    // at 0, so the figure stops
    double forward = axis_key(input, ::godot::KEY_W) - axis_key(input, ::godot::KEY_S);
    double strafe = axis_key(input, ::godot::KEY_D) - axis_key(input, ::godot::KEY_A);  // negative is left (PlayerStaInpMovComponent)
    double sprint = input->is_key_pressed(::godot::KEY_SHIFT) ? kFigureLevelOn : 0.0;
    const double jump = input->is_key_pressed(::godot::KEY_SPACE) ? kFigureLevelOn : 0.0;
    if (controls.stick_finger != VivariumFigureControls::NO_FINGER) {
        // the thumb leads over the keys (07.9); up on the screen is forward. Its reach counts in units of the
        // full walk (walk_share of the radius). Below kFigureStickDeadZone it asks no walk; above it the live
        // rest is stretched back to 0..1 and raised to kFigureStickCurve, so a small deflection asks a slow
        // walk and the direction of the thumb stands (B0943). Past walk_share the sprint rises without a step
        // to the full run at run_share: every pace between walk and run (PlayerCtrlMovSystem STEP 5)
        const ::godot::Vector2 off = controls.stick_at - controls.stick_origin;
        const double length = static_cast<double>(off.length());
        const double share = length / controls.stick_radius;
        const double reach = ase::math::min(kSteerAxisFull, share / controls.walk_share);
        const double live = ase::math::max(0.0, (reach - kFigureStickDeadZone) / (kSteerAxisFull - kFigureStickDeadZone));
        const double shaped = static_cast<double>(
            ase::math::pow(static_cast<float>(live), static_cast<float>(kFigureStickCurve)));
        const double gain = length > 0.0 ? shaped / length : 0.0;
        forward = -static_cast<double>(off.y) * gain;
        strafe = static_cast<double>(off.x) * gain;
        const double run_span = controls.run_share - controls.walk_share;
        sprint = run_span > 0.0
                     ? ase::math::clamp((share - controls.walk_share) / run_span, 0.0, kFigureLevelOn)
                     : (share >= controls.run_share ? kFigureLevelOn : 0.0);
    }
    // only a figure its player leads takes the stick; under AI/PC the AI steers it (07.11)
    const bool steering = controls.led_self && (forward != 0.0 || strafe != 0.0 || jump != 0.0);
    if (controls.led_self && (steering || figure_state_.figure_steered_)) {
        const ase::kernel::HostStatus steered = resources_.steer_figure(controls.led, forward, strafe, sprint, jump);
        if (steered != ase::kernel::HostStatusOk) {
            note("figure steer figure=" + ::godot::String::num_uint64(controls.led) + " status " +
                 ::godot::String::num_int64(steered));
        }
    }
    figure_state_.figure_steered_ = steering;
}

}  // namespace ase::adp::godot
