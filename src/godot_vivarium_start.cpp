/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW START SCREEN
 *
 * @file        godot_vivarium_start.cpp
 * @brief       VivariumView - the start screen: the choice how the world starts, then title, spinner, bar, versions
 * @description THE SCREEN HOLDS THE WORLD UNTIL THE KEEPER CHOSE (operator order of 2026-11-19): while
 *              start_mode_ is GODOT_START_MODE_NONE no host runs, and the screen shows the entry menu
 *              (VivariumEntryMenu, PLAN_ASE_VIVARIUM_PREP_LOADER AP 13). Its start button calls begin_host
 *              with the chosen mode, and boot_host hands OFFLINE_INITIAL to the host as
 *              VivariumStartConfig::start_fresh. A launch that takes no taps (self test, measurement, asset
 *              showcase) shows no menu and boots at once: offline, the last kept state.
 *
 *              THE SCREEN SHOWS THE LOAD, IT NEVER MAKES IT: the bar runs towards initialisation_progress()
 *              (godot_vivarium_clock.cpp), read from the same state follow_initialisation lifts the
 *              screen on, so it stands full in the frame the screen lifts. Its loading state is drawn in
 *              godot_vivarium_load.cpp.
 *
 *              THE VERSIONS COME FROM THE BUILD, NEVER FROM A HAND: the build of the product first, then one
 *              line per part, the game above and the adapter under it, "<name> <version>" with the status as a
 *              badge beside it (draw_version_lines, godot_vivarium_load.cpp).
 *              The build line "<product> v<MM.mm.pp.BBBBB>" is the version of the published folder
 *              builds/avt/<platform>/ (operator order 2026-12-01: the number of the build the keeper runs
 *              stood nowhere on the screen); its status is the second line of build/product.version, the
 *              scanner's rule over the summed commits (operator order 2026-12-01: the line carried no
 *              status while the two under it did). scripts/stage_native.py writes product name, build
 *              version and status from the project file and build/product.version, name, version and status of each part from
 *              its VERSION file, into build.identity at build time, and the view reads them from there; a
 *              line whose values are missing stays empty.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-14
 * @modified    2026-12-11
 * @version     00.00.23.00027 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_start_hold.hpp>
#include <ase/adp/godot/godot_vivarium_entry_menu.hpp>
#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_vivarium_start_mode.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/color.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

void VivariumView::begin_host(uint8_t mode) {
    start_mode_ = mode;
    note(::godot::String("start mode ") + ::godot::String::num_int64(static_cast<int64_t>(mode)));
    boot_host(true);
}

bool VivariumView::start_input(const ::godot::Ref<::godot::InputEvent>& local) {
    // ONE PATH PER PHYSICAL TAP, as on the care view: a touch as ScreenTouch, a mouse as MouseButton.
    const ::godot::Ref<::godot::InputEventScreenTouch> touch = local;
    const ::godot::Ref<::godot::InputEventMouseButton> mouse = local;
    ::godot::Vector2 at;
    if (touch.is_valid() && touch->is_pressed()) {
        at = touch->get_position();
    } else if (mouse.is_valid() && mouse->is_pressed() && mouse->get_button_index() == ::godot::MOUSE_BUTTON_LEFT) {
        at = mouse->get_position();
    } else {
        return false;
    }
    node_->get_viewport()->set_input_as_handled();
    // The buttons stand in pixels of the layout under the frame the last start screen drew them with.
    const uint8_t mode = entry_.choice().tap(entry_.frame().affine_inverse().xform(at));
    // EVERY TAP OF THE START SCREEN IS NAMED, a miss as well (mode 0): a run that taps the start chip tells a tap
    // that never arrived from one that landed beside the chip by this line, at the logical place it arrived.
    note(::godot::String("start tap x=") + ::godot::String::num(at.x, 1) + " y=" + ::godot::String::num(at.y, 1) +
         " mode=" + ::godot::String::num_int64(static_cast<int64_t>(mode)));
    if (mode != GODOT_START_MODE_NONE) {
        begin_host(mode);
    }
    node_->queue_redraw();
    return true;
}

void VivariumView::draw_start_screen(const ::godot::Rect2& visible) {
    // Opaque over the whole surface and over the 3D scene behind the canvas: either the entry menu with the choice
    // how the world starts (no host runs yet) or the loading state (draw_load_screen), and the version lines. The
    // view redraws every frame (process), and the spinner turns with the wall clock, so the screen moves while the
    // host loads.
    use_canvas();
    node_->draw_rect(visible, ::godot::Color::hex(colours_.background));
    const bool choosing = start_mode_ == GODOT_START_MODE_NONE;
    const float stretch = canvas_stretch();
    std::string failed;
    if (!entry_.place(visible.size * stretch, stretch, choosing, failed)) {
        fail_config(("entry menu " + failed).c_str());
        return;
    }
    if (!choosing && backdrop_.is_valid()) {
        const GodotLoadRect picture = start_backdrop_place(visible.size.x, visible.size.y,
                                                           static_cast<float>(backdrop_->get_width()),
                                                           static_cast<float>(backdrop_->get_height()));
        const ::godot::Rect2 place(visible.position.x + picture.left, visible.position.y + picture.top, picture.width,
                                   picture.height);
        node_->draw_texture_rect(backdrop_, place, false);
        entry_.draw_loading(*node_, place);
    }

    if (choosing) {
        draw_entry_menu();
    } else {
        draw_load_screen();  // title, spinner, line, bar, client steps and one tile per unit (godot_vivarium_load.cpp)
    }
    draw_version_lines();
}

float VivariumView::canvas_stretch() const {
    const float stretch = node_->get_viewport()->get_final_transform().get_scale().x;
    return stretch > 0.0f ? stretch : 1.0f;
}

void VivariumView::draw_entry_menu() {
    entry_.draw_picture(*node_);
    use_canvas();
    UiPen pen(*node_, hud_state_.hud_discs_, hud_state_.hud_rims_);  // the HUD's kept circles and rims (B1754)
    entry_.draw(pen, texts_.title);
    use_canvas();
    announce_entry_menu();
}

void VivariumView::announce_entry_menu() {
    // The start button on the canvas, in the logical pixels a tap arrives in (start_input carries it back under the
    // frame of the menu): named once per new place, so a run that starts the world by tapping it, as the keeper does,
    // reads where it stands instead of guessing it (usecase:100387).
    ::godot::Vector2 at;
    double across = 0.0;
    if (!entry_.choice().take_begin_place(entry_.frame(), at, across)) {
        return;
    }
    const auto name_place = [this](const char* button, const ::godot::Vector2& centre, double radius) {
        note(::godot::String("start choice ") + button + " x=" + ::godot::String::num(centre.x, 1) + " y=" +
             ::godot::String::num(centre.y, 1) + " r=" + ::godot::String::num(radius, 1));
    };
    name_place("begin", at, across);
    // OFFLINE and NOVO move only with the start button, so their places are named beside each new place of it: a run
    // that starts OFFLINE NOVO taps both first, as the keeper does (ST04 of the task inventory)
    const double scale = static_cast<double>(entry_.frame().get_scale().x);
    if (entry_.choice().offline_place(at, across)) {
        name_place("offline", entry_.frame().xform(at), across * scale);
    }
    if (entry_.choice().initial_place(at, across)) {
        name_place("initial", entry_.frame().xform(at), across * scale);
    }
}

}  // namespace ase::adp::godot
