#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI HEX BUTTON
 *
 * @file        godot_hud_ui_hex_button.hpp
 * @brief       UiHexButton: a hexagonal button in one of the states active, inactive and primary
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.A and line 13.4. The button of every choice: a
 *              hexagon with a frame, a fine hexagon inside it, a glyph over a word and a halo where its state names
 *              one. It stands on the hexagon of UiHexChip (ui_hex_corner) and draws its glyph through UiIcon as the
 *              chip does; what it adds is the state, which names four colours instead of the chip's one tone. Places,
 *              measures and colours come from the caller. The hexagon is the tap target (ui_hex_holds), judged
 *              without a window (AC-AVT-ADP-GODOT-0033).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_hex_look.hpp>
#include <ase/adp/godot/godot_hud_ui_icon_class.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>

namespace ase::adp::godot {

/** One button: a glyph over a word. */
class UiHexButton {
public:
    /** Binds the glyph `icon` (an ICON_* name) and the word `label`; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, const std::string& icon, const std::string& label, std::string& failed);

    /** Draws the button at `place` under `frame`, its word in `face`. */
    void draw(UiPen& pen, const ::godot::Transform2D& frame, const ::godot::Ref<::godot::Font>& face,
              const UiHexPlace& place, const UiHexTones& tones, const UiHexLook& look);

    /** Draws the hexagon of a button alone, without its glyph and its word. */
    static void draw_frame(UiPen& pen, const ::godot::Transform2D& frame, const UiHexPlace& place,
                           const UiHexTones& tones, const UiHexLook& look);

private:
    UiIcon      icon_;
    std::string label_;
};

}  // namespace ase::adp::godot
