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
 *              The thumb's dead zone, response curve and sprint come from stick_wish of godot_stick_wish.hpp, the one
 *              stick rule, which the scenario stick_steer of tests/test_godot_acceptance.cpp judges without a Godot
 *              process (AC-AVT-ADP-GODOT-0003, under the window criterion AC-AVT-CLIENT-ANDROID-0017).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-12-04
 * @modified    2026-12-11
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_stick_wish.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/input.hpp>

namespace ase::adp::godot {

namespace {

/**
 * THE STICK OF THE DESKTOP. A pressed key moves its axis to the end of the range; the thumb of the phone is shaped
 * by stick_wish (godot_stick_wish.hpp).
 */
constexpr double kSteerAxisFull = 1.0;          // a pressed key moves its stick axis to the end of its range
constexpr double kFigureLevelOn = 1.0;           // sprint and jump: the level of a pressed key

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

    // THE WALK WAITS FOR THE PLAYER CAMERA (AC-AVT-CLIENT-ANDROID-0010): a wish goes to the host only while the camera
    // following the figure this seat leads is the active one - the camera value of the figure is the cam_player of
    // the code port, and the view draws that camera. Under the fixed view no wish with forward, strafe, sprint, rush
    // or jump reaches the host; a stick still owed its release goes out once as zero, so the figure stops.
    const VivariumFigureCodeView& codes = resources_.get_figure_code();
    bool cam_player = false;
    if (codes.known && figure_state_.figure_view_shown_) {
        for (const VivariumFigureView& figure : resources_.get_figures()) {
            if (figure.object_id == controls.led) {
                cam_player = figure.camera == codes.cam_player;
                break;
            }
        }
    }
    if (!cam_player) {
        if (controls.led_self && figure_state_.figure_steered_) {
            const ase::kernel::HostStatus released = resources_.steer_figure(controls.led, 0.0, 0.0, 0.0, 0.0, 0.0);
            figure_state_.figure_steered_ = released != ase::kernel::HostStatusOk;  // owed until the host took it
        }
        return;
    }

    // the stick (07.4): forward and sideways from W A S D; the course they walk along is the course of the
    // active camera, read by ase-pl-avatar from ase-camera. A released stick is sent once more with both axes
    // at 0, so the figure stops
    double forward = axis_key(input, ::godot::KEY_W) - axis_key(input, ::godot::KEY_S);
    double strafe = axis_key(input, ::godot::KEY_D) - axis_key(input, ::godot::KEY_A);  // negative is left (PlayerStaInpMovComponent)
    double sprint = input->is_key_pressed(::godot::KEY_SHIFT) ? kFigureLevelOn : 0.0;
    const double jump = input->is_key_pressed(::godot::KEY_SPACE) ? kFigureLevelOn : 0.0;
    // the rush (PLAN_ASE_VIVARIUM_LANDSCAPE step 3, 6.5 m/s) on PC uses Shift (the standard sprint/rush key);
    // the thumb asks it past run_share (stick_wish)
    double rush = 0.0;
    rush = input->is_key_pressed(::godot::KEY_SHIFT) ? kFigureLevelOn : 0.0;
    if (controls.stick_finger != VivariumFigureControls::NO_FINGER) {
        // the thumb leads over the keys (07.9); up on the screen is forward. Dead zone, response curve and the
        // sprint past walk_share are the one stick rule stick_wish (B0943, AC-AVT-ADP-GODOT-0003)
        const ::godot::Vector2 off = controls.stick_at - controls.stick_origin;
        const StickWish wish = stick_wish(static_cast<double>(off.x), static_cast<double>(off.y),
                                          static_cast<double>(controls.stick_radius), controls.walk_share,
                                          controls.run_share);
        forward = wish.forward;
        strafe = wish.strafe;
        sprint = wish.sprint;
        rush = wish.rush;
    }
    // only a figure its player leads takes the stick; under AI/PC the AI steers it (07.11)
    const bool steering = controls.led_self && (forward != 0.0 || strafe != 0.0 || jump != 0.0);
    // THE RELEASE IS OWED UNTIL THE HOST TOOK IT (T0522). The host keeps the last stick level of a figure until a
    // new one comes; a frame that sent no zero, because the seat did not lead the figure in it or the port refused
    // it, keeps the release owed, so the figure never walks on with the level of a key that is up.
    if (controls.led_self && (steering || figure_state_.figure_steered_)) {
        const ase::kernel::HostStatus steered = resources_.steer_figure(controls.led, forward, strafe, sprint, jump, rush);
        if (steered != ase::kernel::HostStatusOk) {
            note("figure steer figure=" + ::godot::String::num_uint64(controls.led) + " status " +
                 ::godot::String::num_int64(steered));
        }
        if (steering != figure_state_.figure_steered_ && steered == ase::kernel::HostStatusOk) {
            // one line per flank, after the host took it: the window run pairs it with the place lines of the figure
            note("figure steer figure=" + ::godot::String::num_uint64(controls.led) + " held " +
                 (steering ? "1" : "0") + " forward " + ::godot::String::num(forward, 2) + " strafe " +
                 ::godot::String::num(strafe, 2));
        }
        figure_state_.figure_steered_ = steering || steered != ase::kernel::HostStatusOk;
    }
}

}  // namespace ase::adp::godot
