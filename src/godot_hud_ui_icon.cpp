/**
 * ASE GODOT ADAPTER - HUD UI ICON
 *
 * @file        godot_hud_ui_icon.cpp
 * @brief       Binds an ICON_* of ui_icons.json to the Nerd Font and draws it centred as the mockup's G does
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, see godot_hud_ui_icon.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-09
 * @modified    2026-11-30
 * @version     00.00.22.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_icon.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_ink.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

int64_t hud_raster(const ::godot::Transform2D& device, double size) {
    const double pixel = static_cast<double>(ase::math::abs(device.get_scale().x));
    // The smallest whole screen pixel size not below `size`: the glyph is drawn 1:1 at it, never scaled onto `size`,
    // and never smaller than its token (EXT_2 T04: the nearest size drew 3b's 5.6 units at 11 of 11.2 pixels).
    const int64_t raster = static_cast<int64_t>(ase::math::ceil(static_cast<float>(size * pixel)));
    return ase::math::max(raster, GODOT_TEXT_RASTER_MIN);
}

bool UiIcon::bind(const UiTheme& theme, const std::string& name, std::string& failed) {
    font_ = ::godot::Ref<::godot::FontFile>();
    glyph_ = ::godot::String();
    name_ = name;
    measured_size_ = 0;  // a new glyph is shaped again at its first size
    measured_width_ = 0.0f;
    const ::godot::Ref<::godot::FontFile>& face = theme.faces().data;
    if (!read_icon(theme.icons(), ::godot::String::utf8(name.c_str()), face, glyph_, offset_css_)) {
        glyph_ = ::godot::String();
        failed = "icon." + name;
        return false;
    }
    font_ = face;
    web_px_ = theme.icon_web_px();
    // The face's own proportions: read at a size so large that the text server's whole-pixel rounding vanishes.
    const double design = static_cast<double>(GODOT_TEXT_DESIGN_PX);
    ascent_share_ = static_cast<double>(font_->get_ascent(GODOT_TEXT_DESIGN_PX)) / design;
    descent_share_ = static_cast<double>(font_->get_descent(GODOT_TEXT_DESIGN_PX)) / design;
    return true;
}

void UiIcon::draw(UiPen& canvas, const ::godot::Vector2& centre, double size, const ::godot::Color& color,
                  double opacity) const {
    if (!bound()) {
        return;
    }
    const int32_t font_size = static_cast<int32_t>(size);
    // text-anchor middle: the advance centred; dominant-baseline central: the middle of the face's designed ascent
    // and descent on the centre, so the baseline lies half that span below it, never from the rounded metrics.
    const float width = width_at(font_size);
    const float baseline =
        centre.y + static_cast<float>((ascent_share_ - descent_share_) * static_cast<double>(font_size)) * GODOT_HALF;
    const float share = static_cast<float>(size / web_px_);
    ::godot::Color drawn = color;
    drawn.a = static_cast<float>(static_cast<double>(color.a) * opacity);
    // The pen start on a whole pixel of the space drawn in, so the glyph's raster meets the screen pixels. The font
    // draws on the pen's canvas item under the transform the pen holds, at its size with oversampling 1: the pen's
    // own draw_string would multiply the size by the transform's scale and raster it a second time.
    const ::godot::Vector2 start(ase::math::round(centre.x - width * GODOT_HALF + offset_css_.x * share),
                                 ase::math::round(baseline + offset_css_.y * share));
    // The glyph's drawn rectangle for the debug view's tally (EXT_2 U.0, T02, D2725): the ink of its bitmap from the
    // pen start, in the units of the transform the pen holds; the face's ascent and descent would mark the line box.
    ::godot::Rect2 ink;
    float advance = 0.0f;
    if (hud_text_ink(font_, glyph_, font_size, start, ink, advance)) {
        canvas.mark(ink);
    }
    const ::godot::RID item = canvas.get_canvas_item();
    font_->draw_string(item, start,
                       glyph_, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size, canvas.tinted(drawn),
                       ::godot::TextServer::JUSTIFICATION_KASHIDA | ::godot::TextServer::JUSTIFICATION_WORD_BOUND,
                       ::godot::TextServer::DIRECTION_AUTO, ::godot::TextServer::ORIENTATION_HORIZONTAL,
                       GODOT_TEXT_OVERSAMPLING);
}

void UiIcon::draw(UiPen& canvas, const ::godot::Transform2D& frame, const ::godot::Vector2& centre,
                  double size, const ::godot::Color& color, double opacity) const {
    if (!bound() || size <= 0.0) {
        return;
    }
    // Rastered at the whole screen pixel size and drawn 1:1 with its pen start on a whole screen pixel: a scaled
    // raster glyph is resampled and blurs. The canvas takes screen⁻¹ first, so the stretch onto the window
    // (canvas_items) cancels and a raster pixel is a screen pixel. The transform moves by the whole pixels of
    // the centre and the draw takes the fraction, so the pen start is rounded once from the true centre: a
    // centre rounded first and a half advance rounded after it miss it by up to a pixel.
    const ::godot::Transform2D screen = canvas.screen();
    const ::godot::Transform2D device = screen * frame;
    const int64_t raster = hud_raster(device, size);
    const ::godot::Vector2 at = device.xform(centre);
    const ::godot::Vector2 whole(ase::math::round(at.x), ase::math::round(at.y));
    canvas.draw_set_transform_matrix(screen.affine_inverse() * ::godot::Transform2D(0.0f, whole));
    draw(canvas, at - whole, static_cast<double>(raster), color, opacity);
    canvas.draw_set_transform_matrix(frame);
}

double UiIcon::advance(double size) const {
    if (!bound()) {
        return 0.0;
    }
    return static_cast<double>(width_at(static_cast<int32_t>(size)));
}

float UiIcon::width_at(int32_t font_size) const {
    // The text server shapes the glyph on every get_string_size; an icon keeps its size from frame to frame, so the
    // advance is shaped once per size (P0692).
    if (font_size != measured_size_) {
        measured_width_ = font_->get_string_size(glyph_, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size).x;
        measured_size_ = font_size;
    }
    return measured_width_;
}

}  // namespace ase::adp::godot
