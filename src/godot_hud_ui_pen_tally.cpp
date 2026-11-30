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
 * @register    T0418, B1114
 * @created     2026-11-28
 * @modified    2026-11-30
 * @version     00.00.03.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_ink.hpp>

#include <ase/math/math.hpp>

#include <cstddef>
#include <cstdint>

namespace ase::adp::godot {

void UiPen::tally_open() {
    tallying_ = true;
    tallied_ = false;
    tally_ = ::godot::Rect2();
    marks_.clear();
    frames_.clear();
    sizes_.clear();
    numerals_.clear();
    outlines_.clear();
}

bool UiPen::tally_close(::godot::Rect2& whole, std::vector<::godot::Rect2>& marks,
                        std::vector<::godot::Transform2D>& frames, std::vector<float>& sizes,
                        std::vector<float>& numerals, std::vector<::godot::PackedVector2Array>& outlines) {
    // Screen pixels back into the canvas's units through the inverse of screen(), the space of `debug place` lines.
    const ::godot::Transform2D canvas = canvas_.get_screen_transform().affine_inverse();
    whole = canvas.xform(tally_).abs();
    marks.clear();
    for (const ::godot::Rect2& one : marks_) {
        marks.push_back(canvas.xform(one).abs());
    }
    // A frame goes back the same way: the canvas's inverse after the frame, so it lays the unit square in the
    // canvas's units, turned as the line was drawn (B1114).
    frames.clear();
    for (const ::godot::Transform2D& one : frames_) {
        frames.push_back(canvas * one);
    }
    // A font size goes back by the canvas's scale on the vertical axis, the axis a line's height stands on (T04).
    const float size_scale = ase::math::abs(canvas.get_scale().y);
    sizes.clear();
    for (const float one : sizes_) {
        sizes.push_back(one * size_scale);
    }
    // A digit's height goes back the same way as the size it was drawn at (T04, plan line 405).
    numerals.clear();
    for (const float one : numerals_) {
        numerals.push_back(one * size_scale);
    }
    // An outline goes back point by point through the same inverse; a rectangle's mark keeps its empty outline (T02).
    outlines.clear();
    for (const ::godot::PackedVector2Array& one : outlines_) {
        ::godot::PackedVector2Array back;
        const int64_t count = one.size();
        back.resize(count);
        for (int64_t index = 0; index < count; ++index) {
            back.set(index, canvas.xform(one[index]));
        }
        outlines.push_back(back);
    }
    const bool found = tallying_ && tallied_;
    tallying_ = false;
    tallied_ = false;
    marks_.clear();
    frames_.clear();
    sizes_.clear();
    numerals_.clear();
    outlines_.clear();
    return found;
}

void UiPen::mark(const ::godot::Rect2& drawn) {
    if (!tallying_) {
        return;
    }
    const ::godot::Rect2 upright = drawn.abs();
    const ::godot::Rect2 screen_rect = device_.xform(upright).abs();
    if (!hushed_) {
        marks_.push_back(screen_rect);
        // THE MARK AS DRAWN (B1114): device_ carries the turn of a turned line, and the rectangle on the screen's
        // axes above holds the empty corners of the turned ink. The frame keeps the turn: its axes are the mark's
        // sides through device_, its origin the mark's first corner.
        frames_.push_back(::godot::Transform2D(device_.basis_xform(::godot::Vector2(upright.size.x, 0.0f)),
                                               device_.basis_xform(::godot::Vector2(0.0f, upright.size.y)),
                                               device_.xform(upright.position)));
        sizes_.push_back(0.0f);  // a shape or an icon: no font size; mark_text sets the size of a line
        numerals_.push_back(0.0f);
        outlines_.push_back(::godot::PackedVector2Array());  // a rectangle's ink; mark_outline sets a polygon's
    }
    gather(screen_rect);
}

void UiPen::mark_outline(const ::godot::PackedVector2Array& points) {
    const int64_t count = points.size();
    if (!tallying_ || count == 0) {
        return;
    }
    // THE MARK IS THE POLYGON (EXT_2 T02): the rectangle around the points is the mark as mark() lays it, so the
    // whole and every judge that reads rectangles stay as they were; the polygon in screen pixels is its outline.
    const ::godot::Vector2* from = points.ptr();
    ::godot::Rect2 around(from[0], ::godot::Vector2());
    for (int64_t index = 1; index < count; ++index) {
        around = around.expand(from[index]);
    }
    const size_t before = marks_.size();
    mark(around);
    if (marks_.size() > before) {
        outlines_.back() = moved(points);
    }
}

void UiPen::mark_text(const ::godot::Rect2& drawn, float size, const ::godot::Ref<::godot::Font>& face,
                      char32_t digit) {
    if (!tallying_) {
        return;
    }
    const size_t before = marks_.size();
    mark(drawn);
    if (marks_.size() > before) {
        // THE SIZE AS DRAWN (EXT_2 T04): the font size in the units of the transform set last, carried into screen
        // pixels by device_'s vertical scale, the axis a line's height stands on.
        const float vertical = ase::math::abs(device_.get_scale().y);
        sizes_.back() = size * vertical;
        // THE DIGIT AS DRAWN (plan line 405): the smallest number is measured by the height of its digits, never by
        // its font size; the faces of the HUD draw a digit at different shares of one size, so a number in one face
        // at a larger size can stand lower than the frames per second in theirs. The ink of the line's digit in its
        // face at the size drawn, carried into screen pixels as the size is.
        ::godot::Rect2 ink;
        float advance = 0.0f;
        if (digit != 0 && face.is_valid() && size > 0.0f &&
            hud_text_ink(face, ::godot::String::chr(digit), static_cast<int32_t>(size), ::godot::Vector2(), ink,
                         advance)) {
            numerals_.back() = ink.size.y * vertical;
        }
    }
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
    ::godot::Rect2 ink;
    float advance = 0.0f;
    if (!hud_text_ink(font, text, font_size, at, ink, advance)) {
        return;  // a line of no ink lays no mark, which would still cut a neighbour
    }
    const float box = width > advance ? width : advance;
    const float shift = alignment == ::godot::HORIZONTAL_ALIGNMENT_CENTER  ? (box - advance) * 0.5f
                        : alignment == ::godot::HORIZONTAL_ALIGNMENT_RIGHT ? box - advance
                                                                           : 0.0f;
    char32_t digit = 0;
    for (int64_t at_char = 0; at_char < text.length() && digit == 0; ++at_char) {
        digit = text[at_char] >= U'0' && text[at_char] <= U'9' ? text[at_char] : 0;
    }
    mark_text(::godot::Rect2(ink.position + ::godot::Vector2(shift, 0.0f), ink.size), static_cast<float>(font_size),
              font, digit);
}

}  // namespace ase::adp::godot
