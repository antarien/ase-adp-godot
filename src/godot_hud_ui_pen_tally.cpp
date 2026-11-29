/**
 * ASE GODOT ADAPTER - HUD UI PEN TALLY
 *
 * @file        godot_hud_ui_pen_tally.cpp
 * @brief       UiPen - the rectangle every shape, line and icon of one layer covers, gathered while a tally is open
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0 and test case T02: the debug view's mode all shows every
 *              layer at once and judges whether a static element cuts another. A touch target's place says where a
 *              finger lands, never where the layer drew; so the pen, the one drawer of the HUD, gathers what it drew.
 *
 *              ONE TALLY PER LAYER. VivariumHud::draw opens a tally before a layer and closes it after; between both
 *              every shape the pen lays grows the whole by its screen rectangle (a stroke by half its width), and
 *              every text or icon is a mark of its own. The glyph drawers that pass the pen by (UiTextBlock, UiIcon,
 *              UiStroke) report their rectangle with mark() or cover() in the units of the transform they set, which
 *              the pen carries into screen pixels through device_. tally_close hands both in the canvas's units,
 *              the space of the `debug place` lines (godot_vivarium_hud_place.cpp), so a drawn rectangle and a touch
 *              rectangle stand in one space.
 *
 *              NOTHING IS GATHERED OUTSIDE A TALLY. A frame without the debug view pays one test per shape.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    T0418
 * @created     2026-11-28
 * @modified    2026-11-28
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace ase::adp::godot {

void UiPen::tally_open() {
    tallying_ = true;
    tallied_ = false;
    tally_ = ::godot::Rect2();
    marks_.clear();
}

bool UiPen::tally_close(::godot::Rect2& whole, std::vector<::godot::Rect2>& marks) {
    // Screen pixels back into the canvas's units through the inverse of screen(), the space of `debug place` lines.
    const ::godot::Transform2D canvas = canvas_.get_screen_transform().affine_inverse();
    whole = canvas.xform(tally_).abs();
    marks.clear();
    for (const ::godot::Rect2& one : marks_) {
        marks.push_back(canvas.xform(one).abs());
    }
    const bool found = tallying_ && tallied_;
    tallying_ = false;
    tallied_ = false;
    marks_.clear();
    return found;
}

void UiPen::mark(const ::godot::Rect2& drawn) {
    if (!tallying_) {
        return;
    }
    const ::godot::Rect2 screen_rect = device_.xform(drawn.abs()).abs();
    if (!hushed_) {
        marks_.push_back(screen_rect);
    }
    gather(screen_rect);
}

void UiPen::cover(const ::godot::PackedVector2Array& points) {
    if (!tallying_) {
        return;
    }
    gather(moved(points), 0.0f);
}

void UiPen::gather(const ::godot::PackedVector2Array& screen_points, float pad) {
    const int64_t count = screen_points.size();
    if (!tallying_ || count == 0) {
        return;
    }
    const ::godot::Vector2* from = screen_points.ptr();
    ::godot::Rect2 run(from[0], ::godot::Vector2());
    for (int64_t index = 1; index < count; ++index) {
        run = run.expand(from[index]);
    }
    gather(run.grow(pad));
}

void UiPen::gather(const ::godot::Rect2& screen_rect) {
    if (!tallying_) {
        return;
    }
    tally_ = tallied_ ? tally_.merge(screen_rect.abs()) : screen_rect.abs();
    tallied_ = true;
}

void UiPen::mark_line(const ::godot::Ref<::godot::Font>& font, const ::godot::Vector2& at,
                      const ::godot::String& text, ::godot::HorizontalAlignment alignment, float width,
                      int32_t font_size) {
    if (!tallying_ || !font.is_valid() || font_size <= 0) {
        return;
    }
    // THE MARK IS THE INK (D2725, test case T02): the union of the glyphs' bitmaps, each glyph's offset and size from
    // the text server at the given size, placed where draw_string lays it from its start on the baseline; an aligned
    // line moves inside its box as Godot moves it. The face's ascent and the line's advance would mark the line's
    // box, and two lines of a card whose boxes touch while their ink stands apart would count as crossing.
    const ::godot::Ref<::godot::TextServer> server = ::godot::TextServerManager::get_singleton()->get_primary_interface();
    const ::godot::RID shaped = server->create_shaped_text();
    server->shaped_text_add_string(shaped, text, font->get_rids(), font_size, ::godot::Dictionary(), "");
    server->shaped_text_shape(shaped);
    const float advance = static_cast<float>(server->shaped_text_get_size(shaped).x);
    const float box = width > advance ? width : advance;
    const float shift = alignment == ::godot::HORIZONTAL_ALIGNMENT_CENTER  ? (box - advance) * 0.5f
                        : alignment == ::godot::HORIZONTAL_ALIGNMENT_RIGHT ? box - advance
                                                                           : 0.0f;
    const ::godot::TypedArray<::godot::Dictionary> glyphs = server->shaped_text_get_glyphs(shaped);
    ::godot::Rect2 ink;
    bool inked = false;
    float pen = shift;
    for (int64_t index = 0; index < glyphs.size(); ++index) {
        const ::godot::Dictionary glyph = glyphs[index];
        const ::godot::RID face = glyph["font_rid"];
        const int64_t id = static_cast<int64_t>(glyph["index"]);
        const ::godot::Vector2i size(static_cast<int32_t>(static_cast<int64_t>(glyph["font_size"])), 0);
        const ::godot::Vector2 offset = glyph["offset"];
        const ::godot::Vector2 extent = server->font_get_glyph_size(face, size, id);
        if (extent.x > 0.0f && extent.y > 0.0f) {  // a space carries no ink
            const ::godot::Rect2 drawn(
                at + ::godot::Vector2(pen, 0.0f) + offset + server->font_get_glyph_offset(face, size, id), extent);
            ink = inked ? ink.merge(drawn) : drawn;
            inked = true;
        }
        pen += static_cast<float>(static_cast<double>(glyph["advance"]));
    }
    server->free_rid(shaped);
    if (inked) {
        mark(ink);
    }
}

}  // namespace ase::adp::godot
