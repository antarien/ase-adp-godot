/**
 * ASE GODOT ADAPTER - HUD UI INK
 *
 * @file        godot_hud_ui_ink.cpp
 * @brief       hud_text_ink - the union of the glyph bitmaps of one shaped line, for the debug view's marks
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0, test case T02, register D2725. The line is shaped once by the
 *              primary text server with the font's own faces at the given size; every glyph's bitmap stands at its
 *              pen position plus its shaped offset plus the face's glyph offset, as wide and high as the face's glyph
 *              size. A glyph without a bitmap (a space) adds nothing. The shaped text is freed before the return.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    D2725
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_ink.hpp>

#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace ase::adp::godot {

bool hud_text_ink(const ::godot::Ref<::godot::Font>& font, const ::godot::String& text, int32_t font_size,
                  const ::godot::Vector2& start, ::godot::Rect2& ink, float& advance) {
    advance = 0.0f;
    if (!font.is_valid() || font_size <= 0) {
        return false;
    }
    const ::godot::Ref<::godot::TextServer> server = ::godot::TextServerManager::get_singleton()->get_primary_interface();
    const ::godot::RID shaped = server->create_shaped_text();
    server->shaped_text_add_string(shaped, text, font->get_rids(), font_size, ::godot::Dictionary(), "");
    server->shaped_text_shape(shaped);
    advance = static_cast<float>(server->shaped_text_get_size(shaped).x);
    const ::godot::TypedArray<::godot::Dictionary> glyphs = server->shaped_text_get_glyphs(shaped);
    bool inked = false;
    float pen = 0.0f;
    for (int64_t index = 0; index < glyphs.size(); ++index) {
        const ::godot::Dictionary glyph = glyphs[index];
        const ::godot::RID face = glyph["font_rid"];
        const int64_t id = static_cast<int64_t>(glyph["index"]);
        const ::godot::Vector2i size(static_cast<int32_t>(static_cast<int64_t>(glyph["font_size"])), 0);
        const ::godot::Vector2 offset = glyph["offset"];
        const ::godot::Vector2 extent = server->font_get_glyph_size(face, size, id);
        if (extent.x > 0.0f && extent.y > 0.0f) {  // a space carries no bitmap
            const ::godot::Rect2 drawn(
                start + ::godot::Vector2(pen, 0.0f) + offset + server->font_get_glyph_offset(face, size, id), extent);
            ink = inked ? ink.merge(drawn) : drawn;
            inked = true;
        }
        pen += static_cast<float>(static_cast<double>(glyph["advance"]));
    }
    server->free_rid(shaped);
    return inked;
}

}  // namespace ase::adp::godot
