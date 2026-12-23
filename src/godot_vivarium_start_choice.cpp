/**
 * ASE GODOT ADAPTER - VIVARIUM START CHOICE
 *
 * @file        godot_vivarium_start_choice.cpp
 * @brief       VivariumStartChoice - draws the buttons of the entry menu and answers a tap
 * @description Described in godot_vivarium_start_choice.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_box.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_vivarium_start_choice.hpp>
#include <ase/adp/godot/godot_vivarium_start_mode.hpp>

#include <cstdint>
#include <map>
#include <string>

namespace ase::adp::godot {

namespace {

// the two states of a switched button, as the layout names them
constexpr const char* CHOICE_ACTIVE = "active";
constexpr const char* CHOICE_INACTIVE = "inactive";

}  // anonymous namespace

bool VivariumStartChoice::bind(const UiTheme& theme, std::string& failed) {
    places_.clear();
    for (const char* name :
         {GODOT_START_ONLINE, GODOT_START_OFFLINE, GODOT_START_INITIAL, GODOT_START_RESUME, GODOT_START_BEGIN}) {
        const std::string stem = name;
        std::string label;
        std::string icon;
        if (!plain_word(theme, "start." + stem, label, failed) ||
            !word_icon(theme, "start_glyph." + stem, icon, failed) ||
            !buttons_[stem].bind(theme, icon, label, failed)) {
            return false;
        }
    }
    return true;
}

void VivariumStartChoice::rest() {
    switches_ = VivariumStartSwitches{};
}

void VivariumStartChoice::draw(UiPen& pen, const ::godot::Transform2D& frame,
                               const ::godot::Ref<::godot::Font>& face, const EntryLayout& layout,
                               const std::map<std::string, UiHexTones>& tones) {
    places_.clear();  // a button not drawn now takes no tap
    for (const EntryButton& button : layout.buttons) {
        if (!switches_.shows(button.name)) {
            continue;
        }
        const std::string rest = switches_.lit(button.name) ? CHOICE_ACTIVE : CHOICE_INACTIVE;
        const auto tone = tones.find(button.name == GODOT_START_BEGIN ? button.state : rest);
        if (tone == tones.end()) {
            continue;
        }
        buttons_[button.name].draw(pen, frame, face, button.place, tone->second, layout.button);
        places_[button.name] = button.place;
    }
}

uint8_t VivariumStartChoice::tap(const ::godot::Vector2& point) {
    const UiPoint at{point.x, point.y};
    for (const char* name :
         {GODOT_START_ONLINE, GODOT_START_OFFLINE, GODOT_START_INITIAL, GODOT_START_RESUME, GODOT_START_BEGIN}) {
        if (holds(name, at)) {
            return switches_.tap(name);
        }
    }
    return GODOT_START_MODE_NONE;
}

bool VivariumStartChoice::holds(const std::string& name, const UiPoint& point) const {
    const auto place = places_.find(name);
    return place != places_.end() && ui_hex_holds(place->second.centre, place->second.radius, point);
}

bool VivariumStartChoice::place_of(const std::string& name, ::godot::Vector2& centre, double& radius) const {
    const auto place = places_.find(name);
    if (place == places_.end()) {
        return false;
    }
    centre = ::godot::Vector2(place->second.centre.x, place->second.centre.y);
    radius = static_cast<double>(place->second.radius);
    return true;
}

bool VivariumStartChoice::take_begin_place(const ::godot::Transform2D& frame, ::godot::Vector2& centre,
                                           double& radius) {
    ::godot::Vector2 at;
    double across = 0.0;
    if (!place_of(GODOT_START_BEGIN, at, across)) {
        return false;
    }
    // the frame scales uniformly (VivariumEntryMenu::place), so one axis carries the radius
    at = frame.xform(at);
    across *= static_cast<double>(frame.get_scale().x);
    if (begin_announced_once_ && begin_announced_ == at && begin_announced_radius_ == across) {
        return false;
    }
    begin_announced_once_ = true;
    begin_announced_ = at;
    begin_announced_radius_ = across;
    centre = at;
    radius = across;
    return true;
}

bool VivariumStartChoice::initial_place(::godot::Vector2& centre, double& radius) const {
    return place_of(GODOT_START_INITIAL, centre, radius);
}

bool VivariumStartChoice::offline_place(::godot::Vector2& centre, double& radius) const {
    return place_of(GODOT_START_OFFLINE, centre, radius);
}

uint8_t VivariumStartChoice::chosen() const {
    return switches_.chosen();
}

}  // namespace ase::adp::godot
