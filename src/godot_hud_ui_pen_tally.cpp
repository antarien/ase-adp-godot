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
    // The line's advance from its start on the baseline and the face's ascent above it, in the shapes' units at the
    // given size; an aligned line moves inside its box as Godot moves it.
    const ::godot::Vector2 extent = font->get_string_size(text, alignment, width, font_size);
    const float ascent = static_cast<float>(font->get_ascent(font_size));
    const float box = width > extent.x ? width : extent.x;
    const float shift = alignment == ::godot::HORIZONTAL_ALIGNMENT_CENTER  ? (box - extent.x) * 0.5f
                        : alignment == ::godot::HORIZONTAL_ALIGNMENT_RIGHT ? box - extent.x
                                                                           : 0.0f;
    mark(::godot::Rect2(at + ::godot::Vector2(shift, -ascent), extent));
}

}  // namespace ase::adp::godot
