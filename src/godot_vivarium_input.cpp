/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW INPUT
 *
 * @file        godot_vivarium_input.cpp
 * @brief       VivariumView - one press per physical tap, the order of the fields it hits, the selection
 * @description PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.4 and PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1: the tap of
 *              the Plant Keeper. A tap is matched against the rectangles as the last drawn frame placed
 *              them (placed, godot_vivarium_draw.cpp), so it lands where the button was seen. A selection
 *              is a frame, no change to the simulation. Regar leads to godot_vivarium_water.cpp, Nivelar
 *              to godot_vivarium_level.cpp, the cutting mode to godot_vivarium_prune.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100386 - select a patch
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-18
 * @modified    2026-12-07
 * @version     00.00.21.00028 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_magnify_gesture.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <cstddef>
#include <cstdint>

namespace ase::adp::godot {

namespace {

/**
 * The place of a press of the first finger or of the left mouse button in `local`, or false for any other event: a
 * release, a drag, a second finger, a wheel. The tap line names only presses, one line per physical tap.
 */
bool press_at(const ::godot::Ref<::godot::InputEvent>& local, ::godot::Vector2& at) {
    const ::godot::Ref<::godot::InputEventScreenTouch> touch = local;
    if (touch.is_valid()) {
        if (!touch->is_pressed() || touch->get_index() != 0) {
            return false;
        }
        at = touch->get_position();
        return true;
    }
    const ::godot::Ref<::godot::InputEventMouseButton> mouse = local;
    if (mouse.is_valid() && mouse->is_pressed() && mouse->get_button_index() == ::godot::MOUSE_BUTTON_LEFT) {
        at = mouse->get_position();
        return true;
    }
    return false;
}

/** "x,y" of a tap, whole pixels. */
::godot::String tap_place(const ::godot::Vector2& at) {
    return ::godot::String::num(at.x, 0) + "," + ::godot::String::num(at.y, 0);
}

}  // namespace

void VivariumView::unhandled_input(const ::godot::Ref<::godot::InputEvent>& event) {
    if (in_editor() || !node_->is_visible_in_tree()) {
        return;
    }
    // THE KEY OF cam.mode IS COUNTED FROM ITS EVENT (B1536): follow_figure polled is_key_pressed(KEY_C) once per
    // frame, and only on a frame whose host step returned Ok, so a press shorter than that frame was lost. The
    // window run of build 1203k (2026-12-03 14:10 to 14:31) wrote no "figure switch" line in four host sessions while
    // the suite pressed C for one frame each. Every press arrives here as its event, whatever the frame does;
    // follow_figure switches once per press it finds counted, and only while a figure of this seat stands.
    // IT IS COUNTED ALSO BEHIND THE START SCREEN, once the start is chosen: the host runs and follow_figure leads the
    // figure there already. The window run of build 1203ze (2026-12-03 21:01) pressed C at 21:01:09, when the figure
    // stood behind the screen, and the screen lifted at 21:01:47; the press fell into the return below and the run
    // wrote no "figure swtc" line at all. Before the choice no host runs and no figure stands, so nothing is counted.
    // A press counted while the figure node stands but this seat leads no figure yet waits in the count until it
    // does (follow_figure keeps it); the window run of build 20261204-040105 lost such a press and switched nothing.
    const ::godot::Ref<::godot::InputEventKey> key = event;
    if (key.is_valid() && key->is_pressed() && !key->is_echo() &&
        (key->get_keycode() == ::godot::KEY_C || key->get_physical_keycode() == ::godot::KEY_C) &&
        (initialised_ || start_mode_ != GODOT_START_MODE_NONE)) {
        ++figure_state_.figure_switch_asked_;
        // THE PRESS IS NAMED WHERE IT ARRIVES (B1594): the window run of build 20261204-074813 wrote no "figure switch"
        // line in its whole log, and nothing told a press that never reached this view from one counted and left
        // waiting for a led figure. One line per press: "asked" without a later "figure switch" is a waiting press,
        // no "asked" at all is an event that never arrived.
        note(::godot::String("figure switch asked presses=") +
             ::godot::String::num_uint64(figure_state_.figure_switch_asked_) + " led " +
             (figure_state_.figure_controls_.led_known ? "yes" : "no"));
        send_figure_switch();  // at once while the host runs and a figure of this seat stands, not on the next Ok frame (B1972)
        return;
    }
    // Under the start screen only the choice how the world starts is tapped (start_input); once chosen, nothing
    // is tapped while the world is initialised (follow_initialisation).
    if (!initialised_ && failure_text_.is_empty()) {
        if (configured_ && start_mode_ == GODOT_START_MODE_NONE) {
            start_input(node_->make_input_local(event));
            return;
        }
        // A TAP AFTER THE CHOICE AND BEFORE THE WORLD STANDS IS DROPPED, AND SAYS SO (blind spot of the figure run
        // figure-20261207-075449: the play chip tapped at 360,1160 wrote no line at all, and nothing told a dropped
        // tap from one the figure or the HUD took without a mode edge).
        ::godot::Vector2 at;
        if (start_mode_ != GODOT_START_MODE_NONE && press_at(node_->make_input_local(event), at)) {
            note("tap at " + tap_place(at) + " taker=none (start chosen, world not initialised)");
        }
        return;
    }
    // ONE PATH PER PHYSICAL TAP: touch arrives as ScreenTouch, a mouse as MouseButton - the
    // project switches Godot's touch-to-mouse emulation off, so an Android tap waters once.
    // make_input_local maps through the inverse canvas transform onto the visible surface; tap()
    // matches that point against the layout as the last frame placed it.
    const ::godot::Ref<::godot::InputEvent> local = node_->make_input_local(event);
    const ::godot::Ref<::godot::InputEventScreenTouch> touch = local;
    const ::godot::Ref<::godot::InputEventMouseButton> mouse = local;
    const ::godot::Ref<::godot::InputEventMagnifyGesture> pinch = local;
    // THE CAMERA ZOOMS: the mouse wheel on the desktop, two fingers on the device - towards the birch and
    // back to the whole ground (patch_focus_zoom)
    if (mouse.is_valid() && mouse->is_pressed() &&
        (mouse->get_button_index() == ::godot::MOUSE_BUTTON_WHEEL_UP ||
         mouse->get_button_index() == ::godot::MOUSE_BUTTON_WHEEL_DOWN)) {
        node_->get_viewport()->set_input_as_handled();
        zoom(mouse->get_button_index() == ::godot::MOUSE_BUTTON_WHEEL_UP ? 1 : -1);
        return;
    }
    if (pinch.is_valid()) {
        node_->get_viewport()->set_input_as_handled();
        zoom(pinch->get_factor() > 1.0f ? 1 : -1);
        return;
    }
    // THE CARE VIEW'S HUD TAKES THE TOUCHES: press, drag and release go through it (godot_vivarium_hud_input.cpp);
    // the old buttons answer only on the error panel, where Reiniciar stands. The figure's stick, orbit drag and
    // cam.mode take their touches first (godot_vivarium_figure_controls.cpp, 07.9).
    // THE TAKER OF EVERY PRESS IS NAMED (figure-20261207-075449): figure, HUD or the view's own buttons, one line
    // per physical tap, so a tap without a "hud mode=" edge shows who took it.
    ::godot::Vector2 pressed;
    const bool press = press_at(local, pressed);
    if (figure_input(local)) {
        if (press) {
            note("tap at " + tap_place(pressed) + " taker=figure");
        }
        node_->get_viewport()->set_input_as_handled();
        // THE RELEASE THE FIGURE TOOK ENDS THE HUD'S PRESS TOO: a press figure_input left to the HUD (hud_input set
        // hud_down_) can end on the figure's reach, whose tap figure_input keeps; without its release the HUD's press
        // stayed down and its long press opened the tool place (run 20261129-205415-hudrest: a tap on the fire in the
        // player camera, hud mode=rack 440 ms later). The first finger and the mouse are the HUD's; the frame carries
        // the end to VivariumHud::tick.
        const bool first_up = touch.is_valid() && touch->get_index() == 0 && !touch->is_pressed();
        const bool mouse_up = mouse.is_valid() && mouse->get_button_index() == ::godot::MOUSE_BUTTON_LEFT &&
                              !mouse->is_pressed();
        if ((first_up || mouse_up) && hud_state_.hud_down_) {
            hud_state_.hud_down_ = false;
            hud_state_.hud_now_.press_taken = true;
        }
        return;
    }
    if (hud_live()) {
        if (press) {
            note("tap at " + tap_place(pressed) + " taker=hud");
        }
        hud_input(local);
        return;
    }
    if (press) {
        note("tap at " + tap_place(pressed) + " taker=view");
    }
    ::godot::Vector2 at;
    if (touch.is_valid()) {
        if (!touch->is_pressed()) {
            return;
        }
        at = touch->get_position();
    } else if (mouse.is_valid() && mouse->get_button_index() == ::godot::MOUSE_BUTTON_LEFT) {
        if (!mouse->is_pressed()) {
            return;
        }
        at = mouse->get_position();
    } else {
        return;
    }
    node_->get_viewport()->set_input_as_handled();
    tap(at);
}

void VivariumView::tap(const ::godot::Vector2& at) {
    // Without a placement - no configuration, a surface without room - nothing was drawn to tap.
    if (!(placement_.scale > 0.0f)) {
        return;
    }
    if (placed(layout_.reset_rect).has_point(at)) {
        restart();
        return;
    }
    if (!configured_ || !failure_text_.is_empty()) {
        return;  // on the error panel only Reiniciar answers
    }
    if (debug_tap(at)) {
        return;  // a debug button (launched with modes.debug.argument only) answered the tap
    }
    if (placed(layout_.water_rect).has_point(at)) {
        (void)water(start_.irrigate_amount_mm, false);  // the button Regar: one press, its fixed amount, no can
        return;
    }
    if (placed(layout_.level_rect).has_point(at)) {
        level();
        return;
    }
    if (placed(layout_.prune_rect).has_point(at)) {
        toggle_pruning();
        return;
    }
    if (placed(layout_.bed_rect).has_point(at)) {
        toggle_bedding();
        return;
    }
    if (placed(layout_.flatten_rect).has_point(at)) {
        toggle_flattening();
        return;
    }
    if (scene_state_.pruning_) {
        prune(at);  // in the cutting mode a tap in the scene cuts and selects no place
        return;
    }
    if (scene_state_.bedding_) {
        bed(at);  // in the bed mode a tap in the scene marks an end of the bed and selects no place
        return;
    }
    if (scene_state_.flattening_) {
        // In the flatten mode a tap in the scene stabs the corner of the levelling raster nearest the ground under it
        // and selects no place (T.29 point 1): one stab lowers that corner, the earth goes into the bag of the figure.
        float x = 0.0f;
        float z = 0.0f;
        float nearest_px = -1.0f;
        if (pick_ground(at, x, z, nearest_px)) {
            (void)stroke_vertex(x, z, false);
        } else {
            note("stroke_vertex at " + ::godot::String::num(at.x, 0) + "," + ::godot::String::num(at.y, 0) +
                 " result=none nearest_px=" + ::godot::String::num(nearest_px, 1));
        }
        return;
    }
    for (std::size_t place = 0; place < layout_.place_rects.size(); ++place) {
        if (placed(layout_.place_rects[place]).has_point(at)) {
            select(static_cast<uint32_t>(place));
            return;
        }
    }
}

void VivariumView::zoom(int32_t steps) {
    // The camera is aimed anew in the next frame (follow_scene), at the new zoom.
    scene_state_.zoom_ = patch_focus_zoom(scene_state_.zoom_, steps);
    scene_state_.scene_focus_ = GODOT_NO_PLACE;
    note("zoom " + ::godot::String::num(scene_state_.zoom_, 3));
}

void VivariumView::select(uint32_t place) {
    // A selection frame, no change to the simulation.
    selected_place_ = place;
    note("select " + measure(place) + " result=" + (resources_.get_patch_at(place) != nullptr ? "ok" : "empty"));
    node_->queue_redraw();
}

}  // namespace ase::adp::godot
