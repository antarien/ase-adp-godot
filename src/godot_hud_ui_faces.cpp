/**
 * ASE GODOT ADAPTER - HUD UI FACES
 *
 * @file        godot_hud_ui_faces.cpp
 * @brief       Makes the weights of a variable font
 * @description Described in godot_hud_ui_faces.hpp. A weight is the axis wght of the font (OpenType, design variations).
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

#include <ase/adp/godot/godot_hud_ui_faces.hpp>

#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

constexpr const char* FACE_AXIS = "wght";  // the axis of the weight in a variable font

}  // anonymous namespace

void UiFaces::bind(const ::godot::Ref<::godot::FontFile>& font) {
    font_ = font;
    made_.clear();
}

::godot::Ref<::godot::Font> UiFaces::face(uint32_t weight, int32_t spacing) {
    if (font_.is_null()) {
        return {};
    }
    ::godot::Ref<::godot::FontVariation>& made = made_[{weight, spacing}];
    if (made.is_null()) {
        made.instantiate();
        made->set_base_font(font_);
        ::godot::Dictionary axes;
        const ::godot::Ref<::godot::TextServer> server =
            ::godot::TextServerManager::get_singleton()->get_primary_interface();
        if (server.is_valid()) {
            axes[server->name_to_tag(FACE_AXIS)] = static_cast<int64_t>(weight);
        }
        made->set_variation_opentype(axes);
        made->set_spacing(::godot::TextServer::SPACING_GLYPH, spacing);
    }
    return made;
}

}  // namespace ase::adp::godot
