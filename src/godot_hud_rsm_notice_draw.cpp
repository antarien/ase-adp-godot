/**
 * ASE GODOT ADAPTER - HUD RSM NOTICE LANE
 *
 * @file        godot_hud_rsm_notice_draw.cpp
 * @brief       Writes and draws the learning notice that stands in the lane of the upper third
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT package EXT.3, step 6, see godot_hud_rsm_notice_draw.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-09
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_rsm_notice_draw.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cmath>

namespace ase::adp::godot {

namespace {

/** The share of `span` that `elapsed` has run, 0 to 1; 1 for a span that is no time. */
double run_share(double elapsed, double span) {
    if (!(span > 0.0)) {
        return 1.0;
    }
    return ase::math::clamp(elapsed / span, 0.0, 1.0);
}

/** Ease-out-back at `share` with the overshoot `back`: 0 at 0, 1 at 1, a little past 1 between. */
double ease_out_back(double share, double back) {
    const double rest = share - 1.0;
    return 1.0 + (back + 1.0) * rest * rest * rest + back * rest * rest;
}

/** `value` as a whole number in text. */
std::string whole(double value) {
    return std::to_string(std::llround(value));
}

/** The key of texts.hud a notice of `kind` is written with. */
const char* notice_key(uint32_t kind) {
    const char* const keys[] = {GODOT_RSM_NOTICE_KEY_CNSL, GODOT_RSM_NOTICE_KEY_FULL, GODOT_RSM_NOTICE_KEY_PEAK,
                                GODOT_RSM_NOTICE_KEY_LVL,  GODOT_RSM_NOTICE_KEY_SSP,  GODOT_RSM_NOTICE_KEY_GAIN,
                                GODOT_RSM_NOTICE_KEY_STREAK};
    return keys[kind];
}

}  // namespace

bool RsmNoticeLane::bind(const UiTheme& theme, const ::godot::Dictionary& root, std::string& failed) {
    double stands_ms = 0.0;
    double gap_ms = 0.0;
    double in_ms = 0.0;
    double out_ms = 0.0;
    double glow_ms = 0.0;
    const char* const measures[] = {"hud_rsm_notice_ms",       "hud_rsm_notice_gap_ms",    "hud_rsm_notice_x",
                                    "hud_rsm_notice_y",        "hud_rsm_notice_size",      "hud_rsm_notice_min_size",
                                    "hud_rsm_notice_max_w",    "hud_rsm_notice_in_ms",     "hud_rsm_notice_out_ms",
                                    "hud_rsm_notice_rise",     "hud_rsm_notice_overshoot", "hud_rsm_notice_glow",
                                    "hud_rsm_notice_glow_ms",  "hud_rsm_notice_glow_pad_x", "hud_rsm_notice_glow_pad_y",
                                    "hud_rsm_notice_anchor"};
    // hud_rsm_notice_anchor (PLAN_ASE_VIVARIUM_LANDSCAPE K7): the binding of text and glow at x, 0 in landscape (the
    // line runs right from the left edge), 0.5 in portrait (centred)
    double* const slots[] = {&stands_ms, &gap_ms, &x_,         &y_,    &size_,   &min_size_, &max_w_, &in_ms,
                             &out_ms,    &rise_,  &overshoot_, &glow_, &glow_ms, &pad_x_,    &pad_y_, &anchor_};
    for (size_t i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        if (!theme.measure(measures[i], *slots[i])) {
            failed = measures[i];
            return false;
        }
    }
    if (!theme.color("OVERLAY_INK", ink_)) {
        failed = "OVERLAY_INK";
        return false;
    }
    if (!title_.bind_title(theme, failed)) {
        return false;
    }
    // hud.bars: the domain tone of every action code, the colour the glow behind a notice of that activity takes
    ::godot::Dictionary hud;
    ::godot::Dictionary bars;
    if (!read_section(root, "hud", hud) || !read_section(hud, "bars", bars)) {
        failed = "hud.bars";
        return false;
    }
    tone_codes_.clear();
    tones_.clear();
    const ::godot::Array keys = bars.keys();
    for (int64_t index = 0; index < keys.size(); ++index) {
        const ::godot::String key = keys[index];
        if (key.begins_with("_")) {
            continue;
        }
        const std::string code = utf8_of(key);
        ::godot::Dictionary entry;
        ::godot::String tone_name;
        ::godot::Color tone;
        if (!key.is_valid_int() || key.to_int() < 0 || !read_section(bars, code.c_str(), entry) ||
            !read_text(entry, "tone", tone_name) || !theme.tone(utf8_of(tone_name), tone)) {
            failed = "hud.bars." + code + ".tone";
            return false;
        }
        tone_codes_.push_back(static_cast<uint32_t>(key.to_int()));
        tones_.push_back(tone);
    }
    stands_ = stands_ms / GODOT_MS_PER_SECOND;
    in_ = in_ms / GODOT_MS_PER_SECOND;
    out_ = out_ms / GODOT_MS_PER_SECOND;
    glow_time_ = glow_ms / GODOT_MS_PER_SECOND;
    queue_.time(stands_, gap_ms / GODOT_MS_PER_SECOND);
    theme_ = &theme;
    written_ = 0;
    return true;
}

bool RsmNoticeLane::duration(double seconds, std::string& out, std::string& failed) const {
    std::string min;
    std::string sec;
    rsm_minutes_seconds(seconds, min, sec);
    std::vector<HudRun> runs;
    if (!theme_->words(GODOT_RSM_NOTICE_KEY_TIME, runs)) {
        failed = std::string("texts.hud.") + GODOT_RSM_NOTICE_KEY_TIME;
        return false;
    }
    return fill_words(runs, {HudPortValue{"min", min}, HudPortValue{"sec", sec}}, failed) &&
           word_text(runs, out, failed);
}

bool RsmNoticeLane::action_word(uint32_t action, std::string& out, std::string& failed) const {
    return plain_word(*theme_, GODOT_RSM_ACTION_WORD + std::to_string(action), out, failed);
}

bool RsmNoticeLane::write(const RsmNotice& notice, std::string& failed) {
    // equal notices of one activity say how many they are; a savepoint names no activity and stands alone
    const bool merged = notice.count > 1u && notice.kind != GODOT_RSM_NOTICE_SSP;
    const bool named = notice.kind != GODOT_RSM_NOTICE_SSP;
    std::vector<HudPortValue> values;
    if (named) {
        std::string action;
        if (!action_word(notice.action, action, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"action", action});
    }
    if (merged) {
        values.push_back(HudPortValue{"count", std::to_string(notice.count)});
    } else if (notice.kind == GODOT_RSM_NOTICE_CNSL) {
        std::string time;
        if (!duration(notice.value, time, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"time", time});
    } else if (notice.kind == GODOT_RSM_NOTICE_PEAK) {
        std::string window;
        if (!duration(notice.window, window, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"count", whole(notice.value)});
        values.push_back(HudPortValue{"window", window});
    } else if (notice.kind == GODOT_RSM_NOTICE_GAIN) {
        // the minutes ase-skill filed, written as a duration: "Nachlernphase +1:00" (B1354)
        std::string gain;
        if (!duration(notice.value * static_cast<double>(GODOT_RSM_SECONDS_PER_MINUTE), gain, failed)) {
            return false;
        }
        values.push_back(HudPortValue{"gain", gain});
    } else if (notice.kind == GODOT_RSM_NOTICE_STREAK) {
        values.push_back(HudPortValue{"days", whole(notice.value)});  // the days in a row ase-skill counted (D2783)
    } else if (notice.kind == GODOT_RSM_NOTICE_LVL || notice.kind == GODOT_RSM_NOTICE_SSP) {
        values.push_back(HudPortValue{"level", whole(notice.value)});
    }
    const char* key = merged ? GODOT_RSM_NOTICE_KEY_MERGED : notice_key(notice.kind);
    std::vector<HudRun> runs;
    if (!theme_->words(key, runs)) {
        failed = std::string("texts.hud.") + key;
        return false;
    }
    if (!fill_words(runs, values, failed) || !title_.set(runs, failed)) {
        return false;
    }
    // the glow takes the domain tone of the activity (hud.bars); a notice of the being itself glows in the HUD white
    glow_tone_ = ink_;
    for (size_t i = 0; named && i < tone_codes_.size(); ++i) {
        glow_tone_ = tone_codes_[i] == notice.action ? tones_[i] : glow_tone_;
    }
    written_ = notice.serial;
    return true;
}

bool RsmNoticeLane::draw(UiPen& canvas, const ::godot::Transform2D& frame, const RsmNoticeFrame& now,
                         std::string& began, std::string& failed) {
    began.clear();
    drawn_ = ::godot::Rect2();
    if (theme_ == nullptr) {
        failed = "hud.rsm_notice.unbound";
        return false;
    }
    queue_.step(now.now, now.held);
    RsmNotice notice;
    if (!queue_.showing(notice)) {
        return true;  // the rest state: nothing of the lane stands (EXT_2 R1)
    }
    if (notice.serial != written_) {
        if (!write(notice, failed)) {
            return false;
        }
        began = "hud rsm notice kind=" + std::to_string(notice.kind) + " action=" + std::to_string(notice.action) +
                " count=" + std::to_string(notice.count) + " value=" + whole(notice.value) +
                " waiting=" + std::to_string(queue_.waiting());
    }
    if (now.held) {
        return true;  // a menu is in use: the notice runs out unseen
    }
    // THE MOTION: in from above with the overshoot, out upward at the end of its time, the glow fading after the entry
    const double elapsed = now.now - notice.since;
    double lift = 0.0;
    double opacity = 1.0;
    double glow = 0.0;
    if (!now.still) {
        const double in_share = run_share(elapsed, in_);
        lift = rise_ * (1.0 - ease_out_back(in_share, overshoot_));
        opacity = in_share;
        const double out_share = run_share(elapsed - (stands_ - out_), out_);
        lift += rise_ * out_share;
        opacity *= 1.0 - out_share;
        glow = glow_ * (1.0 - run_share(elapsed, glow_time_)) * opacity;
    }
    // a line wider than the free width shrinks to fit, never under the smallest size
    double size = size_;
    double wide = title_.width(canvas, frame, size_);
    if (wide > max_w_ && wide > 0.0) {
        size = ase::math::max(min_size_, size_ * max_w_ / wide);
        wide = wide * size / size_;
    }
    const double base = y_ - lift;
    const double left = x_ - wide * anchor_ - pad_x_;
    const double right = x_ + wide * (1.0 - anchor_) + pad_x_;
    const double top = base - size - pad_y_;
    const double bottom = base + pad_y_;
    if (glow > 0.0) {
        // three quads: the glow rises over the pad at each end and stands full behind the text
        ::godot::Color full = glow_tone_;
        full.a = static_cast<float>(glow);
        ::godot::Color clear = glow_tone_;
        clear.a = 0.0f;
        const double xs[] = {left, left + pad_x_, right - pad_x_, right};
        canvas.draw_set_transform_matrix(frame);
        for (size_t i = 0; i + 1 < sizeof(xs) / sizeof(xs[0]); ++i) {
            const ::godot::Color& from = i == 0 ? clear : full;
            const ::godot::Color& to = i == 2 ? clear : full;
            ::godot::PackedVector2Array points;
            points.push_back(::godot::Vector2(static_cast<float>(xs[i]), static_cast<float>(top)));
            points.push_back(::godot::Vector2(static_cast<float>(xs[i + 1]), static_cast<float>(top)));
            points.push_back(::godot::Vector2(static_cast<float>(xs[i + 1]), static_cast<float>(bottom)));
            points.push_back(::godot::Vector2(static_cast<float>(xs[i]), static_cast<float>(bottom)));
            ::godot::PackedColorArray colors;
            colors.push_back(from);
            colors.push_back(to);
            colors.push_back(to);
            colors.push_back(from);
            canvas.draw_polygon(points, colors);
        }
        canvas.draw_set_transform_matrix(::godot::Transform2D());
    }
    UiTextPlace text;
    text.at = ::godot::Vector2(static_cast<float>(x_), static_cast<float>(base));
    text.size = size;
    text.anchor = anchor_;
    text.color = ink_;
    text.opacity = opacity;
    text.still = true;  // the lane moves the line itself; the block draws it where it stands this frame
    title_.draw(canvas, frame, text);
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    drawn_ = ::godot::Rect2(static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left),
                            static_cast<float>(bottom - top));
    return true;
}

bool RsmNoticeLane::place(::godot::Rect2& out) const {
    if (!drawn_.has_area()) {
        return false;
    }
    out = drawn_;
    return true;
}

}  // namespace ase::adp::godot
