#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY MENU
 *
 * @file        godot_vivarium_entry_menu.hpp
 * @brief       VivariumEntryMenu: the entry menu on the canvas, in one of its pictures
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13. Before the world starts the keeper stands in front of one of
 *              three pictures, a player, a wolf or a camp fire, and five hexagonal buttons choose how it starts.
 *              The places, sizes and colour names come from SHA (avt_entry_menu.json, colors.json), the pictures
 *              from SHA too (res://loader/). Everything is drawn in the pixels of the layout, under the frame that
 *              lays it on the screen: centred, never larger than it is, never cut.
 *
 *              THE PICTURE is drawn from VivariumEntryPick once per start, at the first frame of the menu: a start
 *              that shows none leaves the series as it is.
 *
 *              THE LAYOUT OUTLIVES THE MENU: the loading screen takes its badges and version lines from it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_faces.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_look.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>
#include <ase/adp/godot/godot_start_effect.hpp>
#include <ase/adp/godot/godot_vivarium_entry_layout.hpp>
#include <ase/adp/godot/godot_vivarium_entry_pick.hpp>
#include <ase/adp/godot/godot_vivarium_start_choice.hpp>

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The entry menu of the client. */
class VivariumEntryMenu {
public:
    /**
     * Reads the section start_screen of the configuration and the layout file it names, and binds the colours, the
     * buttons and the faces; false with the missing name in `failed`.
     */
    bool bind(const ::godot::Dictionary& root, const UiTheme& theme, std::string& failed);

    /**
     * Lays the menu on a screen of `size` pixels whose canvas counts `stretch` pixels per unit. `open` draws the
     * picture of this start, once; false with the missing name in `failed`.
     */
    bool place(const ::godot::Vector2& size, float stretch, bool open, std::string& failed);

    /** Draws the picture of the menu and lays the fire over it, the canvas at its own units. */
    void draw_picture(::godot::CanvasItem& canvas);

    /** Lays the sun and the fire over the picture of the loading screen, where `place` draws it on the canvas. */
    void draw_loading(::godot::CanvasItem& canvas, const ::godot::Rect2& place);

    /** Takes the fire and the sun off the canvas; the view calls it at the start of each frame. */
    void clear_effects();

    /** Draws everything over the picture but the version lines; `title` is drawn in capitals. */
    void draw(UiPen& pen, const ::godot::String& title);

    /** Draws the version lines at the place the layout gives them. */
    void draw_versions(UiPen& pen, const std::vector<UiVersionLine>& lines);

    /** The face of the badges; null before bind. */
    [[nodiscard]] ::godot::Ref<::godot::Font> badge_face() { return faces_.face(layout_.badge.weight); }

    /** The layout the menu stands in. */
    [[nodiscard]] const EntryLayout& layout() const { return layout_; }

    /** The layout's pixels onto the canvas. */
    [[nodiscard]] const ::godot::Transform2D& frame() const { return frame_; }

    /** The switches of the menu. */
    [[nodiscard]] VivariumStartChoice& choice() { return choice_; }

private:
    /** The colour `name` of SHA with the alpha `alpha`, 0 to 255. */
    [[nodiscard]] uint32_t tone(const std::string& name, uint32_t alpha) const;

    EntryTable                      table_;     // the layout file
    EntryLayout                     layout_;
    std::map<std::string, uint32_t> tones_;     // every colour the layouts name, 0xRRGGBBAA
    std::map<std::string, UiHexTones> states_;  // the colours of a button by its state
    UiFaces                         faces_;
    VivariumStartChoice             choice_;
    VivariumEntryPick               pick_;
    UiVersionLines                  versions_;
    /** Lays the fire that burns at `flame` in `picture` over it, in pixels of the picture under `frame`. */
    void lay_fire(::godot::CanvasItem& canvas, const ::godot::Transform2D& frame,
                  const ::godot::Ref<::godot::Texture2D>& picture, const EntryFlame& flame);

    StartEffect                     fire_;
    StartEffect                     rays_;
    EntryLoading                    loading_;
    ::godot::Ref<::godot::Texture2D> loading_fire_;  // the picture of the loading screen with its fire
    ::godot::Ref<::godot::Texture2D> picture_fire_;  // the picture of the menu with its fire, null without one
    ::godot::Ref<::godot::Texture2D> picture_;       // the picture of the menu as it is drawn, without its fire
    ::godot::Transform2D            frame_;
    std::string                     pictures_;  // directory of the pictures, start_screen.pictures
    std::string                     settings_;  // file the series of the pictures is carried in, start_screen.settings
    std::string                     variant_;   // the picture of this start, the first one until the menu opens
    uint32_t                        seed_ = 0u;
    bool                            opened_ = false;  // the picture of this start is drawn
};

}  // namespace ase::adp::godot
