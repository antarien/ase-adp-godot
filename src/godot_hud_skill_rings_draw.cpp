/**
 * ASE GODOT ADAPTER - HUD SKILL RINGS
 *
 * @file        godot_hud_skill_rings_draw.cpp
 * @brief       Draws the two skill rings DCD and ACD of the game HUD in the free corner right of the sky arc
 * @description MIG_ASE_SKILL_RSM step B5 and PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5, usecase:101305 show skill progress,
 *              see godot_hud_skill_rings_draw.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-03
 * @version     00.00.03.00004 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_skill_rings_draw.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_shade_rule.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cmath>
#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/** The point (x, y) in mockup units. */
::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

/** True where `share` is a share of a turn: a number from 0 to 1. */
bool is_share(double share) {
    return std::isfinite(share) && share >= 0.0 && share <= 1.0;
}

}  // namespace

bool SkillRings::bind(const UiTheme& theme, std::string& failed) {
    if (!ring_.bind(theme, failed)) {
        return false;
    }
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_skill_ring_x", &x_},
             {"hud_skill_ring_dcd_y", &dcd_y_},
             {"hud_skill_ring_acd_y", &acd_y_},
             {"hud_skill_ring_r", &r_},
             {"hud_skill_ring_line", &line_},
             {"hud_skill_ring_word_dx", &word_dx_},
             {"hud_skill_ring_word_dy", &word_dy_},
             {"hud_skill_ring_word_size", &word_size_},
             {"hud_skill_ring_pct_dy", &pct_dy_},
             {"hud_skill_ring_pct_size", &pct_size_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    if (!(r_ > 0.0) || !(line_ > 0.0)) {
        failed = "hud_skill_ring_r, hud_skill_ring_line: a ring needs a radius and a line above 0";
        return false;
    }
    for (const std::pair<const char*, ::godot::Color*>& tone : std::initializer_list<std::pair<const char*, ::godot::Color*>>{
             {"OVERLAY_INK_FAINT", &track_}, {"DOMAIN_TIME", &time_}, {"OVERLAY_INK", &ink_}}) {
        if (!theme.color(tone.first, *tone.second)) {
            failed = tone.first;
            return false;
        }
    }
    // THE LOOK OF A RING: hud_rsm_ring.gdshader with the uniforms of its tokens. A shader that does not load leaves
    // the shade not ready (load_plant_shader logs it), and the rings are drawn flat through UiRing.
    double tail = 0.0;
    double glow = 0.0;
    double glow_len = 0.0;
    double inner_shade = 0.0;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_rsm_ring_tail", &tail},
             {"hud_rsm_ring_glow", &glow},
             {"hud_rsm_ring_glow_len", &glow_len},
             {"hud_rsm_ring_inner_shade", &inner_shade},
             {"hud_rsm_ring_segments", &segments_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    if (!(segments_ >= 1.0)) {
        failed = "hud_rsm_ring_segments: a strip needs at least one quad per turn";
        return false;
    }
    material_.unref();
    const ::godot::Ref<::godot::Shader> shader = load_plant_shader(GODOT_RSM_RING_SHADER_FILE);
    if (shader.is_valid()) {
        material_.instantiate();
        material_->set_shader(shader);
        material_->set_shader_parameter("ring_tail", tail);
        material_->set_shader_parameter("ring_glow", glow);
        material_->set_shader_parameter("ring_glow_len", glow_len);
        material_->set_shader_parameter("ring_inner_shade", inner_shade);
    }
    if (!theme.words("skill_ring.percent", percent_)) {
        failed = "skill_ring.percent";
        return false;
    }
    words_.assign(GODOT_RSM_RINGS, UiTextBlock());
    values_.assign(GODOT_RSM_RINGS, UiTextBlock());
    held_.assign(GODOT_RSM_RINGS, 0.0);
    drawn_.assign(GODOT_RSM_RINGS, ::godot::Rect2());
    const char* keys[GODOT_RSM_RINGS] = {"skill_ring.dcd", "skill_ring.acd"};
    for (uint32_t which = 0; which < GODOT_RSM_RINGS; ++which) {
        std::vector<HudRun> runs;
        if (!theme.words(keys[which], runs)) {
            failed = keys[which];
            return false;
        }
        if (!words_[which].bind_label(theme, failed) || !words_[which].set(runs, failed) ||
            !values_[which].bind_data(theme, failed)) {
            return false;
        }
    }
    theme_ = &theme;
    return true;
}

double SkillRings::shown(uint32_t which) const {
    return which < held_.size() ? held_[which] : 0.0;
}

bool SkillRings::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkillRingsFrame& now, double elapsed,
                      bool still, std::string& failed) {
    if (theme_ == nullptr) {
        failed = "hud.skill_rings.unbound";
        return false;
    }
    // THE RINGS STAND ALWAYS (operator 2026-11-25): a frame whose port names an entry sets both shares, a frame
    // without one keeps those drawn last; before the first learning order both stand at 0 %.
    if (now.known) {
        if (!is_share(now.dcd) || !is_share(now.acd)) {
            failed = "hud.skill_rings: dcd and acd are shares 0 to 1";
            return false;
        }
        held_[GODOT_RSM_RING_DCD] = now.dcd;
        held_[GODOT_RSM_RING_ACD] = now.acd;
    }
    UiTextPlace text;
    text.color = ink_;
    text.opacity = 1.0;
    text.elapsed = elapsed;
    text.still = still;
    shaded_ = hud_shade_wanted(now.shade != nullptr, material_.is_valid(), now.flat);
    points_.clear();
    colors_.clear();
    uvs_.clear();
    indices_.clear();
    for (uint32_t which = 0; which < GODOT_RSM_RINGS; ++which) {
        if (!ring(canvas, frame, which, text, failed)) {
            return false;
        }
    }
    if (shaded_) {
        now.shade->bind(material_);
        now.shade->lay(canvas, frame, indices_, points_, colors_, uvs_);
    }
    canvas.draw_set_transform_matrix(frame);
    return true;
}

void SkillRings::lay_strip(const ::godot::Transform2D& place, const ::godot::Vector2& centre, double sweep,
                           const ::godot::Color& tone, bool along, ::godot::PackedVector2Array& points,
                           ::godot::PackedColorArray& colors, ::godot::PackedVector2Array& uvs,
                           ::godot::PackedInt32Array& indices) const {
    if (!(sweep > 0.0)) {
        return;
    }
    // THE STRIP: quads at hud_rsm_ring_segments per turn, at least one; every step a pair of corners, the inner edge
    // of the stroke (UV.y 0) and the outer one (UV.y 1), as the stroke of UiRing stands, centred on r.
    const float steps_wanted = ase::math::ceil(static_cast<float>(segments_ * sweep / GODOT_RING_TURN_DEG));
    const int32_t steps = steps_wanted < 1.0f ? 1 : static_cast<int32_t>(steps_wanted);
    const double inner = r_ - line_ * GODOT_HALF;
    const double outer = r_ + line_ * GODOT_HALF;
    const int32_t first = static_cast<int32_t>(points.size());
    for (int32_t step = 0; step <= steps; ++step) {
        const double share = static_cast<double>(step) / static_cast<double>(steps);
        const float angle =
            static_cast<float>((sweep * share - GODOT_RING_TOP_DEG) / GODOT_RING_TURN_DEG) * ase::math::TWO_PI;
        const ::godot::Vector2 heading(ase::math::cos(angle), ase::math::sin(angle));
        const float u = along ? static_cast<float>(share) : GODOT_RSM_RING_TRACK_UV;
        points.push_back(place.xform(centre + heading * static_cast<float>(inner)));
        colors.push_back(tone);
        uvs.push_back(::godot::Vector2(u, 0.0f));
        points.push_back(place.xform(centre + heading * static_cast<float>(outer)));
        colors.push_back(tone);
        uvs.push_back(::godot::Vector2(u, 1.0f));
        if (step > 0) {
            const int32_t back = first + (step - 1) * 2;  // the inner corner of the previous step
            for (const int32_t corner : {back, back + 1, back + 3, back, back + 3, back + 2}) {
                indices.push_back(corner);
            }
        }
    }
}

bool SkillRings::ring(UiPen& canvas, const ::godot::Transform2D& frame, uint32_t which, const UiTextPlace& text,
                      std::string& failed) {
    const double centre_y = which == GODOT_RSM_RING_DCD ? dcd_y_ : acd_y_;
    const ::godot::Vector2 centre = at(x_, centre_y);
    const double share = held_[which];

    // PercentageWheel: the full track, then the arc from the top clockwise over the share of a turn; shaded as two
    // strips on shade_, else flat through UiRing.
    canvas.draw_set_transform_matrix(frame);
    if (shaded_) {
        const ::godot::Transform2D place = canvas.screen() * frame;
        lay_strip(place, centre, GODOT_RING_TURN_DEG, track_, false, points_, colors_, uvs_, indices_);
        lay_strip(place, centre, share * GODOT_RING_TURN_DEG, time_, true, points_, colors_, uvs_, indices_);
    } else {
        ring_.circle(canvas, centre, r_, track_, line_, 1.0);
        UiArcStyle style;
        style.opacity = 1.0;
        style.round_cap = false;
        style.drawn = 1.0;
        ring_.arc(canvas, centre, r_, 0.0, share * GODOT_RING_TURN_DEG, time_, line_, style);
    }

    // The per cent inside the ring, the data face.
    std::vector<HudRun> percent = percent_;
    if (!fill_words(percent, {HudPortValue{"value", hud_percent(share)}}, failed) ||
        !values_[which].set(percent, failed)) {
        return false;
    }
    UiTextPlace value = text;
    value.at = at(x_, centre_y + pct_dy_);
    value.size = pct_size_;
    value.anchor = GODOT_TEXT_ANCHOR_MIDDLE;
    values_[which].draw(canvas, frame, value);

    // The word left of the ring, ending word_dx left of its centre.
    UiTextPlace word = text;
    word.at = at(x_ + word_dx_, centre_y + word_dy_);
    word.size = word_size_;
    word.anchor = GODOT_TEXT_ANCHOR_END;
    words_[which].draw(canvas, frame, word);

    // the place it took: the ring's square at its stroke, joined with the word's box and the per cent's box, each up
    // to its baseline, so a per cent wider than the ring is never left out by the measures SHA happens to hold
    const double reach = r_ + line_ * 0.5;
    const ::godot::Rect2 square(static_cast<float>(x_ - reach), static_cast<float>(centre_y - reach),
                                static_cast<float>(reach * 2.0), static_cast<float>(reach * 2.0));
    const double wide = words_[which].width(canvas, frame, word_size_);
    const ::godot::Rect2 box(static_cast<float>(x_ + word_dx_ - wide), static_cast<float>(centre_y + word_dy_ - word_size_),
                             static_cast<float>(wide), static_cast<float>(word_size_));
    const double broad = values_[which].width(canvas, frame, pct_size_);
    const ::godot::Rect2 number(static_cast<float>(x_ - broad * GODOT_TEXT_ANCHOR_MIDDLE),
                                static_cast<float>(centre_y + pct_dy_ - pct_size_), static_cast<float>(broad),
                                static_cast<float>(pct_size_));
    drawn_[which] = square.merge(box).merge(number);
    return true;
}

void SkillRings::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& place : drawn_) {
        if (place.has_area()) {
            out.push_back(place);
        }
    }
}

bool SkillRings::hit(const ::godot::Vector2& point, uint32_t& which) const {
    for (uint32_t index = 0; index < drawn_.size(); ++index) {
        if (drawn_[index].has_area() && drawn_[index].has_point(point)) {
            which = index;
            return true;
        }
    }
    return false;
}

}  // namespace ase::adp::godot
