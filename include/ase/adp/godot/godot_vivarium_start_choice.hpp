#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM START CHOICE
 *
 * @file        godot_vivarium_start_choice.hpp
 * @brief       VivariumStartChoice - the two switches and the start button of the entry menu
 * @description The entry menu holds the world until the keeper chose how it starts (operator order of
 *              2026-11-19). Five hexagonal buttons carry the choice, each a UiHexButton at the place the layout of
 *              SHA gives it (godot_vivarium_entry_layout.hpp, PLAN_ASE_VIVARIUM_PREP_LOADER AP 13.4), words and
 *              glyphs from SHA (start.*, start_glyph.*).
 *
 *              THE FORM. Online and offline are one switch, a new world and the last state the other; the chosen
 *              button of each stands active, the other one inactive. The start button stands primary. Where the
 *              switches stand first is what the layout says of the buttons.
 *
 *              THE TOUCH. A button holds a tap inside its hexagon. tap() switches and answers
 *              GODOT_START_MODE_NONE, or answers the chosen mode when the start button is tapped. Before the first
 *              draw nothing is placed and every tap misses.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-19
 * @modified    2026-12-11
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_hex_button.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_look.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_vivarium_entry_layout.hpp>
#include <ase/adp/godot/godot_vivarium_start_switches.hpp>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <map>
#include <string>

namespace ase::adp::godot {

/** The choice of the entry menu: online or offline, a new world or the last state. */
class VivariumStartChoice {
public:
    /** Binds glyphs and words of the five buttons from the theme; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Sets the switches as the menu opens: offline, the last state. */
    void rest();

    /** The switches as they stand. */
    [[nodiscard]] const VivariumStartSwitches& switches() const { return switches_; }

    /** Draws the buttons of `layout` under `frame`, words in `face`, each in the colours `tones` has for its state. */
    void draw(UiPen& pen, const ::godot::Transform2D& frame, const ::godot::Ref<::godot::Font>& face,
              const EntryLayout& layout, const std::map<std::string, UiHexTones>& tones);

    /** A tap at `point` (pixels of the layout): switches and answers NONE, or answers the mode the start button starts. */
    uint8_t tap(const ::godot::Vector2& point);

    /** The mode the switches stand on now. */
    uint8_t chosen() const;

    /**
     * The place of the start button on the canvas, once after a draw put it anywhere new (usecase:100387): true
     * with its centre and radius in the logical pixels a tap arrives in, carried out of the layout by `frame`,
     * false while it stands where it was announced. The view names it in its log, so a run that taps like the
     * keeper finds the button on the screen as drawn. The place is compared ON THE CANVAS, never in the layout: a
     * window that settles after its first frame moves the frame and leaves the place in the layout where it was,
     * and a place announced only in those units stays at the first frame's canvas place (run treegen_stages_1124e,
     * stage 3: named at x=1157.5 on a surface 720 wide, tapped there, no world started).
     */
    bool take_begin_place(const ::godot::Transform2D& frame, ::godot::Vector2& centre, double& radius);

    /**
     * The place of the button NOVO as the last draw put it (usecase:100387): true with its centre and radius in
     * pixels of the layout, false before a draw and while online is chosen. The view names it beside each new place of the start button, and
     * a run that starts OFFLINE NOVO taps it before the start button.
     */
    bool initial_place(::godot::Vector2& centre, double& radius) const;

    /** The place of the button OFFLINE, as initial_place: such a run taps it first. */
    bool offline_place(::godot::Vector2& centre, double& radius) const;

private:
    /** Whether the button `name` holds a tap at `point`. */
    [[nodiscard]] bool holds(const std::string& name, const UiPoint& point) const;

    /** The place of the button `name` of the last draw; false before one. */
    bool place_of(const std::string& name, ::godot::Vector2& centre, double& radius) const;

    std::map<std::string, UiHexButton> buttons_;  // start.<name> and start_glyph.<name>, by name
    std::map<std::string, UiHexPlace>  places_;   // the places of the last draw, which tap() matches against
    VivariumStartSwitches switches_;    // which button of each row is chosen
    ::godot::Vector2 begin_announced_;  // the canvas centre of the start button take_begin_place last answered
    double begin_announced_radius_ = 0.0;  // its canvas radius
    bool begin_announced_once_ = false;  // take_begin_place answered at least once
};

}  // namespace ase::adp::godot
