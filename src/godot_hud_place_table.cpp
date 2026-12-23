/**
 * ASE GODOT ADAPTER - HUD PLACE TABLE
 *
 * @file        godot_hud_place_table.cpp
 * @brief       place_hud_tokens: every HUD token placed on the drawn surface by its formula and the touch shift
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE decision 8, step 4, see godot_hud_place_table.hpp. UiTheme::load
 *              calls it right after it read the token section, before any block reads a measure, so every block
 *              reads its place on this surface and none of them computes one.
 *
 *              THE SURFACE COMES FROM THE WINDOW. The short side of the window spans hud_frame_width units
 *              (hud_unit_ = short side / hud_frame_width, godot_vivarium_hud_config.cpp), the long side as many as
 *              the aspect gives. A window held across gives S.size.x the long side, one held upright S.size.y.
 *              A DISPLAY WITHOUT A WINDOW (the headless display server answers 0 x 0, register B4294) still draws
 *              into the root viewport, whose visible rect is the surface VivariumView::surface lays the frame on
 *              (godot_vivarium_draw.cpp); the places are taken on that surface, never refused as a configuration
 *              fault, so the start screen of a headless run names its start chip.
 *
 *              TOUCH COMES FROM THE DISPLAY SERVER. DisplayServer::is_touchscreen_available answers whether the
 *              thumb sticks are drawn (decision 9); only then do the elements beside their lower corners move
 *              (conflict 6), on the PC every element keeps the place its formula gives.
 *
 *              The window size is an int of Godot and is turned into double before the formula of
 *              godot_hud_place_formula.hpp takes it, as the unit of the HUD is a real number of pixels per unit.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-09
 * @modified    2026-12-21
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_place_table.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/hud/window/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/rect2i.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

// A row of the table: a list of GODOT_HUD_PLACE_COEFFICIENTS numbers, else false.
bool read_row(const ::godot::Variant& value, ::godot::Array& out) {
    if (value.get_type() != ::godot::Variant::ARRAY) {
        return false;
    }
    out = static_cast<::godot::Array>(value);
    if (out.size() != GODOT_HUD_PLACE_COEFFICIENTS) {
        return false;
    }
    for (int64_t k = 0; k < out.size(); ++k) {
        const ::godot::Variant::Type type = out[k].get_type();
        if (type != ::godot::Variant::FLOAT && type != ::godot::Variant::INT) {
            return false;
        }
    }
    return true;
}

// The portrait value of a token of the token section with its entry, the entry shared with the section.
bool read_token(const ::godot::Dictionary& tokens, const char* name, ::godot::Dictionary& entry, double& value) {
    return read_section(tokens, name, entry) && read_number(entry, "value", value);
}

}  // namespace

bool place_hud_tokens(const ::godot::Dictionary& places, ::godot::Dictionary& tokens, std::string& failed) {
    // STEP 1: the surface S in units, from its short side, and whether it is a touch surface. S is the safe part of
    // the window, the same part fill_hud lays the frame on (cover.surface, VivariumView::surface) and place_view
    // takes the unit from (godot_view_layout.cpp:43): on a handset the display's safe area without the camera
    // cut-out and the gesture bar, on the desktop the whole window, whose safe area would be the screen's.
    ::godot::DisplayServer* display = ::godot::DisplayServer::get_singleton();
    ::godot::Vector2i whole = display != nullptr ? display->window_get_size() : ::godot::Vector2i();
    // a display without a window (headless, 0 x 0) draws into the root viewport: its visible rect is the surface
    const auto* tree = ::godot::Object::cast_to<::godot::SceneTree>(::godot::Engine::get_singleton()->get_main_loop());
    if ((whole.x <= 0 || whole.y <= 0) && tree != nullptr && tree->get_root() != nullptr) {
        const ::godot::Rect2 visible = tree->get_root()->get_visible_rect();
        whole = ::godot::Vector2i(static_cast<int32_t>(visible.size.x), static_cast<int32_t>(visible.size.y));
    }
    const bool handset = ::godot::OS::get_singleton()->has_feature(GODOT_FEATURE_MOBILE);
    const ::godot::Rect2i safe = handset && display != nullptr ? display->get_display_safe_area()
                                                               : ::godot::Rect2i(::godot::Vector2i(), whole);
    const ::godot::Vector2i window(ase::math::min(whole.x, safe.size.x), ase::math::min(whole.y, safe.size.y));
    ::godot::Dictionary frame_width_entry;
    ::godot::Dictionary frame_height_entry;
    double frame_width = 0.0;
    double frame_height = 0.0;
    if (!read_token(tokens, "hud_frame_width", frame_width_entry, frame_width) || !(frame_width > 0.0) ||
        !read_token(tokens, "hud_frame_height", frame_height_entry, frame_height) || !(frame_height > 0.0) ||
        window.x <= 0 || window.y <= 0) {
        failed = "hud.place: hud_frame_width, hud_frame_height and the window size";
        return false;
    }
    HudPlaceSurface surface;
    if (!hud_place_surface(static_cast<double>(window.x), static_cast<double>(window.y), frame_width, frame_height,
                           display != nullptr && display->is_touchscreen_available(), surface)) {
        failed = "hud.place: hud_frame_width, hud_frame_height and the window size";
        return false;
    }

    // STEP 2: every token of the table answers its formula from now on; the entry is the one of the token
    // section, so UiTheme::measure reads the placed value.
    const ::godot::Array names = places.keys();
    for (int64_t index = 0; index < names.size(); ++index) {
        const ::godot::String name = names[index];
        ::godot::Array c;
        ::godot::Dictionary entry;
        double p = 0.0;
        if (!read_row(places.get(name, ::godot::Variant()), c) ||
            !read_token(tokens, name.utf8().get_data(), entry, p)) {
            failed = "hud.place: " + utf8_of(name);
            return false;
        }
        double row[GODOT_HUD_PLACE_COEFFICIENTS] = {};
        for (int64_t k = 0; k < GODOT_HUD_PLACE_COEFFICIENTS; ++k) {
            row[k] = static_cast<double>(c[k]);
        }
        entry["value"] = hud_place_value(p, row, surface, frame_width, frame_height);
    }

    // STEP 3: the frame width of this surface, surface width / unit (decisions 7 and 8), for the band row of the
    // activity bars; an entry of the frame's kind, hud_frame_width keeps the 360 units of the short side.
    ::godot::Dictionary surface_width_entry = frame_width_entry.duplicate();
    surface_width_entry["value"] = surface.width;
    tokens[GODOT_HUD_SURFACE_WIDTH] = surface_width_entry;
    return true;
}

}  // namespace ase::adp::godot
