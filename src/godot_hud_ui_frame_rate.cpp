/**
 * ASE GODOT ADAPTER - HUD UI FRAME RATE
 *
 * @file        godot_hud_ui_frame_rate.cpp
 * @brief       Binds, lays and changes the small number of the frames per second
 * @description Operator order 2026-11-24, see godot_hud_ui_frame_rate.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-24
 * @modified    2026-12-21
 * @version     00.00.02.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_frame_rate.hpp>
#include <ase/adp/godot/godot_hud_arc_pure.hpp>
#include <ase/adp/godot/godot_hud_place_formula.hpp>
#include <ase/adp/godot/godot_hud_ui_ink.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/string.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

/** A length of mockup units as whole canvas pixels, at least one. */
int32_t pixels(double units, float scale) {
    return ase::math::max(static_cast<int32_t>(ase::math::round(static_cast<float>(units) * scale)), 1);
}

}  // namespace

bool UiFrameRate::bind(const UiTheme& theme, double frame_budget_ms, std::string& failed) {
    double window_ms = 0.0;
    double frame_w = 0.0;
    double rate_x = 0.0;
    double rate_y = 0.0;
    double clear = 0.0;
    const struct {
        const char* token;
        double*     out;
    } measures[] = {
        // the right edge is the drawn surface (GODOT_HUD_SURFACE_WIDTH, place_hud_tokens), never hud_frame_width: that
        // stays the 360 units of the short side, and on a landscape surface the number's place lies beyond it
        {"hud_band_rate_window_ms", &window_ms},  {GODOT_HUD_SURFACE_WIDTH, &frame_w},  {"hud_band_rate_x", &rate_x},
        {"hud_band_rate_y", &rate_y},     {"hud_band_rate_size", &size_},      {"hud_band_rate_clear", &clear},
        {"hud_text_shadow_width", &outline_},
    };
    for (const auto& entry : measures) {
        if (!theme.measure(entry.token, *entry.out) || !(*entry.out > 0.0)) {
            failed = entry.token;
            return false;
        }
    }
    const struct {
        const char*     name;
        ::godot::Color* out;
    } colors[] = {{"OVERLAY_INK", &ink_}, {"DOMAIN_ALERT", &alert_}, {"OVERLAY_SHADOW", &shadow_}};
    for (const auto& entry : colors) {
        if (!theme.color(entry.name, *entry.out)) {
            failed = entry.name;
            return false;
        }
    }
    face_ = theme.faces().data;
    if (face_.is_null()) {
        failed = "hud face of the numbers";
        return false;
    }
    if (!(rate_x < frame_w)) {
        failed = "hud_band_rate_x";  // the number's place starts beyond the frame's edge
        return false;
    }
    // a line of twice the type's size, centred on hud_band_rate_y: the outline of no digit is cut; the sky arc ends
    // its rings on the same room, so both take it from the one formula arc_rate_keep
    const ArcKeep own = arc_rate_keep(rate_x, rate_y, size_, 0.0, frame_w);
    const ArcKeep kept = arc_rate_keep(rate_x, rate_y, size_, clear, frame_w);
    gap_ = ::godot::Rect2(static_cast<float>(own.left), static_cast<float>(own.top),
                          static_cast<float>(own.right - own.left), static_cast<float>(own.bottom - own.top));
    keep_ = ::godot::Rect2(static_cast<float>(kept.left), static_cast<float>(kept.top),
                           static_cast<float>(kept.right - kept.left), static_cast<float>(kept.bottom - kept.top));
    // the number is counted over a window of its own (operator order 2026-11-30: the number jumped over the 250 ms of
    // hud_refresh_ms), so it reads calm; a stall longer than the window is still a window of its own
    if (!rate_.configure(window_ms / GODOT_MS_PER_SECOND, frame_budget_ms)) {
        failed = "view.frame_budget_ms";
        return false;
    }
    return true;
}

bool UiFrameRate::frame(::godot::Node& parent, double elapsed_s, const ::godot::Vector2& origin, float scale) {
    const bool read = rate_.frame(elapsed_s);
    if (!rate_.known() || !(scale > 0.0f)) {
        if (label_ != nullptr) {
            label_->set_visible(false);
        }
        return read && rate_.crossed();
    }
    const bool laid = label_ == nullptr;
    lay(parent);
    place(origin, scale);
    if (laid || (read && rate_.changed())) {
        label_->set_text(::godot::String::num_int64(rate_.shown()));
    }
    if (laid || (read && rate_.crossed())) {
        label_->add_theme_color_override("font_color", rate_.under() ? alert_ : ink_);
    }
    label_->set_visible(true);
    return read && rate_.crossed();
}

void UiFrameRate::rest() {
    rate_.restart();
    if (label_ != nullptr) {
        label_->set_visible(false);
    }
}

void UiFrameRate::lay(::godot::Node& parent) {
    if (label_ != nullptr) {
        return;
    }
    label_ = memnew(::godot::Label);
    label_->set_name("FrameRate");
    label_->set_mouse_filter(::godot::Control::MOUSE_FILTER_IGNORE);
    label_->set_horizontal_alignment(::godot::HORIZONTAL_ALIGNMENT_CENTER);
    label_->set_vertical_alignment(::godot::VERTICAL_ALIGNMENT_CENTER);
    label_->add_theme_font_override("font", face_);
    label_->add_theme_color_override("font_outline_color", shadow_);
    parent.add_child(label_);
}

void UiFrameRate::place(const ::godot::Vector2& origin, float scale) {
    if (scale == scale_ && origin == origin_) {
        return;
    }
    if (scale != scale_) {
        label_->add_theme_font_size_override("font_size", pixels(size_, scale));
        label_->add_theme_constant_override("outline_size", pixels(outline_, scale));
    }
    label_->set_position(origin + gap_.position * scale);
    label_->set_size(gap_.size * scale);
    origin_ = origin;
    scale_ = scale;
}

bool UiFrameRate::drawn(float& size, float& digit) const {
    if (label_ == nullptr || !label_->is_visible() || !(scale_ > 0.0f) || face_.is_null()) {
        return false;
    }
    // The label draws its text in the face at the size place() set, in the units of the canvas it hangs on: the
    // height of a digit is the ink of the first digit it shows, measured as the pen measures a line's digit (T04).
    const ::godot::String text = label_->get_text();
    char32_t shown = 0;
    for (int64_t at_char = 0; at_char < text.length() && shown == 0; ++at_char) {
        shown = text[at_char] >= U'0' && text[at_char] <= U'9' ? text[at_char] : 0;
    }
    const int32_t font_size = pixels(size_, scale_);
    ::godot::Rect2 ink;
    float advance = 0.0f;
    if (shown == 0 || !hud_text_ink(face_, ::godot::String::chr(shown), font_size, ::godot::Vector2(), ink, advance)) {
        return false;
    }
    size = static_cast<float>(font_size);
    digit = ink.size.y;
    return true;
}

}  // namespace ase::adp::godot
