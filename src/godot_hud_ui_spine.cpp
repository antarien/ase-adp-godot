/**
 * ASE GODOT ADAPTER - HUD UI SPINE
 *
 * @file        godot_hud_ui_spine.cpp
 * @brief       Lays down and draws the rows of the focus spine as the mockup's focus() does
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, see godot_hud_ui_spine.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-09
 * @modified    2026-11-29
 * @version     00.00.39.00039 [core]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_spine.hpp>
#include <ase/adp/godot/godot_hud_spine_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace ase::adp::godot {

namespace {

/** `color` with its alpha multiplied by `opacity`. */
::godot::Color faded(const ::godot::Color& color, double opacity) {
    ::godot::Color out = color;
    out.a = static_cast<float>(static_cast<double>(color.a) * opacity);
    return out;
}

/** r[1].match(/\d/): the value carries a digit, so the mockup sets it in the data face. */
bool carries_digit(const std::string& value) {
    for (const char letter : value) {
        if (letter >= '0' && letter <= '9') {
            return true;
        }
    }
    return false;
}

/** Reads the token `name` into `out`; false with `name` in `failed`. */
bool read_token(const UiTheme& theme, const char* name, double& out, std::string& failed) {
    if (!theme.measure(name, out)) {
        failed = name;
        return false;
    }
    return true;
}

/** Reads the colour `name` into `out`; false with `name` in `failed`. */
bool read_color(const UiTheme& theme, const char* name, ::godot::Color& out, std::string& failed) {
    if (!theme.color(name, out)) {
        failed = name;
        return false;
    }
    return true;
}

}  // namespace

bool UiSpine::bind(const UiTheme& theme, std::string& failed) {
    if (!line_.bind(theme, failed) || !fade_.bind(theme, "hud_anim_fade", failed)) {
        return false;
    }
    if (!read_color(theme, "OVERLAY_INK", ink_, failed) || !read_color(theme, "OVERLAY_INK_SOFT", soft_, failed) ||
        !read_color(theme, "OVERLAY_INK_FAINT", faint_, failed) || !read_color(theme, "DEBUG_INK", debug_, failed)) {
        return false;
    }
    if (!read_token(theme, "hud_focus_row_y", row_y_, failed) ||
        !read_token(theme, "hud_focus_row_step", row_step_, failed) ||
        !read_token(theme, "hud_focus_row_stagger", stagger_, failed) ||
        !read_token(theme, "hud_focus_row_dot_radius", dot_radius_, failed) ||
        !read_token(theme, "hud_focus_row_dot_dy", dot_dy_, failed) ||
        !read_token(theme, "hud_focus_row_dot_delay", dot_delay_, failed) ||
        !read_token(theme, "hud_focus_row_tick_from", tick_from_, failed) ||
        !read_token(theme, "hud_focus_row_tick_to", tick_to_, failed) ||
        !read_token(theme, "hud_focus_title_dx", text_dx_, failed) ||
        !read_token(theme, "hud_focus_row_label_size", label_size_, failed) ||
        !read_token(theme, "hud_focus_row_label_delay", label_delay_, failed) ||
        !read_token(theme, "hud_focus_row_value_x", value_x_, failed) ||
        !read_token(theme, "hud_focus_row_value_gap", value_gap_, failed) ||
        !read_token(theme, "hud_survival_rail_track_left", rail_left_, failed) ||
        !read_token(theme, "hud_focus_rail_clear", rail_clear_, failed) ||
        !read_token(theme, "hud_focus_bar_share", bar_share_, failed) ||
        !read_token(theme, "hud_focus_pearl_gap", pearl_gap_, failed) ||
        !read_token(theme, "hud_focus_pearl_piece", pearl_piece_, failed) ||
        !read_token(theme, "hud_focus_row_value_size", value_size_, failed) ||
        !read_token(theme, "hud_focus_row_value_strong_size", value_strong_size_, failed) ||
        !read_token(theme, "hud_focus_row_value_delay", value_delay_, failed) ||
        !read_token(theme, "hud_focus_bar_dy", bar_dy_, failed) ||
        !read_token(theme, "hud_focus_bar_h", bar_h_, failed) ||
        !read_token(theme, "hud_focus_bar_strong_h", bar_strong_h_, failed) ||
        !read_token(theme, "hud_focus_pip_count", pip_count_, failed) ||
        !read_token(theme, "hud_focus_pip_step", pip_step_, failed) ||
        !read_token(theme, "hud_focus_pip_w", pip_w_, failed) ||
        !read_token(theme, "hud_focus_pip_h", pip_h_, failed) ||
        !read_token(theme, "hud_focus_pip_dy", pip_dy_, failed) ||
        !read_token(theme, "hud_focus_debug_dy", debug_dy_, failed) ||
        !read_token(theme, "hud_focus_debug_size", debug_size_, failed)) {
        return false;
    }
    theme_ = &theme;
    rows_.clear();
    lines_.clear();
    return true;
}

bool UiSpine::set(const std::vector<UiSpineRow>& rows, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.spine.unbound";
        return false;
    }
    // A row that is new binds its four blocks once; a row that stays keeps its shaped text.
    while (lines_.size() < rows.size()) {
        UiSpineLine line;
        if (!line.label.bind_label(*theme_, failed) || !line.number.bind_data(*theme_, failed) ||
            !line.word.bind_label(*theme_, failed) || !line.source.bind_data(*theme_, failed)) {
            return false;
        }
        lines_.push_back(line);
    }
    lines_.resize(rows.size());
    for (size_t index = 0; index < rows.size(); ++index) {
        UiSpineLine& line = lines_[index];
        line.digits = carries_digit(rows[index].value);
        UiTextBlock& value = line.digits ? line.number : line.word;
        if (!line.label.set(rows[index].label, failed) || !value.set(rows[index].value, failed) ||
            !line.source.set(rows[index].source, failed)) {
            return false;
        }
    }
    rows_ = rows;
    return true;
}

double UiSpine::need(const UiPen& canvas, const ::godot::Transform2D& frame) {
    // B1001: the values end at spine_value_end under the rail; what lies between that end and the rail's content
    // counts to the row, so a column placed at rail_left - need keeps every label left of its value.
    const double room = rail_left() - spine_value_end(value_x_, true, rail_left());
    double widest = 0.0;
    for (size_t index = 0; index < rows_.size(); ++index) {
        UiSpineLine& line = lines_[index];
        const double label_w = line.label.width(canvas, frame, label_size_);
        const double value_w = line.digits ? line.number.width(canvas, frame, value_size_)
                                           : line.word.width(canvas, frame, value_strong_size_);
        widest = ase::math::max(widest, text_dx_ + label_w + value_gap_ + value_w + room);
    }
    return widest;
}

void UiSpine::draw(UiPen& canvas, const ::godot::Transform2D& frame, double column_x, double lift, double elapsed,
                   bool still, bool debug, bool rail) {
    // Dots, ticks, bars and pips draw in the mockup's units: under the frame, as every text block leaves it.
    canvas.draw_set_transform_matrix(frame);
    const double text_x = column_x + text_dx_;
    // B0937: while the body rail draws beside the card, the values and the bars yield the rail's content and the room
    // the card keeps from it (EXT_2 row 12).
    const double value_end = spine_value_end(value_x_, rail, rail_left());
    // EXT_2 row 12: the row's line runs over hud_focus_bar_share of the way from the label to the value.
    const double bar_w = spine_bar_width(value_end, text_x) * bar_share_;
    drawn_.clear();
    for (size_t index = 0; index < rows_.size(); ++index) {
        const UiSpineRow& row = rows_[index];
        UiSpineLine& line = lines_[index];
        const double step = static_cast<double>(index);
        const double y = row_y_ - lift + step * row_step_;
        const double stagger = step * stagger_;
        const float dot_at = static_cast<float>(dot_y(index, lift));

        // The dot fades in; the tick grows from its left end, as L without a delay does, and stops the dot's cut
        // before its centre (EXT_2 row 12: no line runs through a dot, hud_focus_row_tick_to lies there).
        const double dot_shown = fade_.progress(elapsed, dot_delay_ + stagger, still);
        canvas.draw_circle(::godot::Vector2(static_cast<float>(column_x), dot_at), static_cast<float>(dot_radius_),
                           faded(row.own_dot ? row.dot : row.tone, dot_shown));
        ::godot::PackedVector2Array tick;
        tick.push_back(::godot::Vector2(static_cast<float>(column_x + tick_from_), dot_at));
        tick.push_back(::godot::Vector2(static_cast<float>(column_x + tick_to_), dot_at));
        line_.draw(canvas, tick, faint_, line_.width(), line_.drawn(elapsed, 0.0, still));

        UiTextPlace label;
        label.at = ::godot::Vector2(static_cast<float>(text_x), static_cast<float>(y));
        label.size = label_size_;
        label.anchor = GODOT_TEXT_ANCHOR_START;
        label.color = soft_;
        label.opacity = 1.0;
        label.fade = true;
        // 29.11. (Jan): the card writes as the other cards of the HUD write (survival rest, fire, bag): without the
        // outline, which washed the small words out; the value's place starts from this one and keeps it
        label.bare = true;
        label.delay = label_delay_ + stagger;
        label.elapsed = elapsed;
        label.still = still;
        line.label.draw(canvas, frame, label);

        // 29.11. (Jan, F1329): the value stands on the flag, start-anchored value_gap_ after the label, as words
        // stand on a flag, never end-anchored off it at the column's far end
        UiTextBlock& shown = line.digits ? line.number : line.word;
        UiTextPlace value = label;
        value.size = line.digits ? value_size_ : value_strong_size_;
        const double value_x = text_x + line.label.width(canvas, frame, label_size_) + value_gap_;
        const double value_w = shown.width(canvas, frame, value.size);
        value.at = ::godot::Vector2(static_cast<float>(value_x), static_cast<float>(y));
        value.anchor = GODOT_TEXT_ANCHOR_START;
        // 29.11. (Jan): a value in the alert tone (red) blurred on the sky and was hardly read; it stands in the ink,
        // and the alert stays with the row's dot and the fill of its bar, both in row.tone
        value.color = ink_;
        value.delay = value_delay_ + stagger;
        shown.draw(canvas, frame, value);
        double row_end = value_x + value_w;

        if (row.bar) {
            const float bar_y = static_cast<float>(y + bar_dy_);
            canvas.draw_rect(::godot::Rect2(static_cast<float>(text_x), bar_y, static_cast<float>(bar_w),
                                            static_cast<float>(bar_h_)),
                             faint_);
            const double filled = bar_w * ase::math::clamp(row.share, 0.0, 1.0);
            canvas.draw_rect(::godot::Rect2(static_cast<float>(text_x), bar_y, static_cast<float>(filled),
                                            static_cast<float>(bar_strong_h_)),
                             row.tone);
        }
        if (row.pips) {
            const int32_t count = static_cast<int32_t>(pip_count_);
            for (int32_t pip = 0; pip < count; ++pip) {
                const double pip_x = text_x + static_cast<double>(pip) * pip_step_;
                canvas.draw_rect(::godot::Rect2(static_cast<float>(pip_x), static_cast<float>(y + pip_dy_),
                                                static_cast<float>(pip_w_), static_cast<float>(pip_h_)),
                                 pip < row.pips_lit ? row.tone : faint_);
            }
        }
        if (debug && !row.source.empty()) {
            UiTextPlace source;
            source.at = ::godot::Vector2(static_cast<float>(text_x), static_cast<float>(y + debug_dy_));
            source.size = debug_size_;
            source.anchor = GODOT_TEXT_ANCHOR_START;
            row_end = ase::math::max(row_end, text_x + line.source.width(canvas, frame, debug_size_));
            source.color = debug_;
            source.opacity = 1.0;
            source.bare = true;  // as the label: no outline under the smallest words of the card
            source.elapsed = elapsed;
            source.still = still;
            line.source.draw(canvas, frame, source);
        }
        // the row keeps its box: from the dot's left edge to the end of its value, bar or source, from the top of its
        // taller text down to the lowest of dot, bar, pips and debug source
        if (row.bar) {
            row_end = ase::math::max(row_end, text_x + bar_w);
        }
        const double tall = ase::math::max(label_size_, line.digits ? value_size_ : value_strong_size_);
        ::godot::Rect2 box(static_cast<float>(column_x - dot_radius_), static_cast<float>(y - tall),
                           static_cast<float>(row_end - (column_x - dot_radius_)), static_cast<float>(tall));
        box = box.expand(::godot::Vector2(static_cast<float>(column_x), dot_at + static_cast<float>(dot_radius_)));
        if (row.bar) {
            box = box.expand(::godot::Vector2(static_cast<float>(text_x),
                                              static_cast<float>(y + bar_dy_ + ase::math::max(bar_h_, bar_strong_h_))));
        }
        if (row.pips) {
            box = box.expand(::godot::Vector2(static_cast<float>(text_x), static_cast<float>(y + pip_dy_ + pip_h_)));
        }
        if (debug && !row.source.empty()) {
            box = box.expand(::godot::Vector2(static_cast<float>(text_x), static_cast<float>(y + debug_dy_)));
        }
        drawn_.push_back(box);
    }
}

void UiSpine::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& row : drawn_) {
        if (row.has_area()) {
            out.push_back(row);
        }
    }
}

}  // namespace ase::adp::godot
