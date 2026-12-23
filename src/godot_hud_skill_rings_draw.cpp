/**
 * ASE GODOT ADAPTER - HUD SKILL RINGS
 *
 * @file        godot_hud_skill_rings_draw.cpp
 * @brief       Draws the two skill rings DCD and ACD of the game HUD in the free corner right of the sky arc
 * @description MIG_ASE_SKILL_RSM step B5 and PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5, usecase:101305 show skill progress,
 *              see godot_hud_skill_rings_draw.hpp; per cents and strips keyed by their data and the glyphs readied ahead
 *              of their show (PLAN_ASE_TICK T.7 point 5).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.03.00005 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_skill_rings_draw.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_raster.hpp>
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
    percent_set_.assign(GODOT_RSM_RINGS, std::string());
    strip_key_ = 0u;
    strip_laid_ = false;
    build_ = HudBuild();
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
    // THE STRIPS ARE LAID ONLY FOR CHANGED SHARES OR A CHANGED SCREEN (T.7 point 5): their corners stand in screen
    // pixels, so the key holds both shares and the transform onto the screen; a frame that keeps it lays the strips
    // laid last onto the shade again
    const ::godot::Transform2D place = canvas.screen() * frame;
    uint64_t strips = hud_build_real(hud_build_real(0u, held_[GODOT_RSM_RING_DCD]), held_[GODOT_RSM_RING_ACD]);
    for (const ::godot::Vector2& column : place.columns) {
        strips = hud_build_real(hud_build_real(strips, static_cast<double>(column.x)), static_cast<double>(column.y));
    }
    const bool lay = shaded_ && !(strip_laid_ && strips == strip_key_);
    if (lay) {
        points_.clear();
        colors_.clear();
        uvs_.clear();
        indices_.clear();
    }
    for (uint32_t which = 0; which < GODOT_RSM_RINGS; ++which) {
        if (!ring(canvas, frame, which, text, lay, failed)) {
            strip_laid_ = false;  // a ring that failed may have left its strips half laid
            return false;
        }
    }
    if (shaded_) {
        strip_key_ = strips;
        strip_laid_ = true;
        now.shade->bind(material_);
        now.shade->lay(canvas, frame, indices_, points_, colors_, uvs_);
    } else {
        strip_laid_ = false;  // flat through UiRing: the strips are laid anew once the shade is back
    }
    canvas.draw_set_transform_matrix(frame);
    return true;
}

void SkillRings::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // THE RINGS READY BEFORE THEY SHOW AND AGAIN ONLY FOR CHANGED PER CENTS (T.7 point 5): the window run 1130ze built
    // the rings in their first frame, 35.8 ms. As HandSlot::ready does for the hand, the data face is warmed at the
    // raster of the per cent a slice of the frame's budget a frame (the digits and the theme's alphabet: one block
    // warms the face, the text server keeps its glyphs for the other ring's per cent too), so a new per cent finds its
    // glyphs rastered; the per cents as set and the two words are readied whole. The key names the per cents and the
    // rasters; while it stands readied, nothing runs.
    if (theme_ == nullptr || values_.empty()) {
        return;  // unbound: nothing to ready
    }
    const ::godot::Transform2D device = canvas.screen() * frame;
    uint64_t key = 0u;
    for (const std::string& percent : percent_set_) {
        key = hud_build_text(key, percent);
    }
    key = hud_build_number(hud_build_number(key, hud_raster(device, pct_size_)), hud_raster(device, word_size_));
    if (!hud_build_open(build_, key)) {
        return;
    }
    const int64_t before = budget;
    values_[GODOT_RSM_RING_DCD].warm(canvas, frame, pct_size_, budget);
    bool lines = true;
    for (uint32_t which = 0; which < GODOT_RSM_RINGS; ++which) {
        lines = values_[which].ready(canvas, frame, pct_size_, budget) && lines;
        lines = words_[which].ready(canvas, frame, word_size_, budget) && lines;
    }
    hud_build_spend(build_, before - budget);
    // a warm that still had budget after it ended its pass: the face stands warm at the per cent's raster
    hud_build_close(build_, lines && budget > 0);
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
                      bool lay, std::string& failed) {
    const double centre_y = which == GODOT_RSM_RING_DCD ? dcd_y_ : acd_y_;
    const ::godot::Vector2 centre = at(x_, centre_y);
    const double share = held_[which];

    // PercentageWheel: the full track, then the arc from the top clockwise over the share of a turn; shaded as two
    // strips on shade_, laid only for a changed share or screen (draw), else flat through UiRing.
    canvas.draw_set_transform_matrix(frame);
    if (shaded_) {
        if (lay) {
            const ::godot::Transform2D place = canvas.screen() * frame;
            lay_strip(place, centre, GODOT_RING_TURN_DEG, track_, false, points_, colors_, uvs_, indices_);
            lay_strip(place, centre, share * GODOT_RING_TURN_DEG, time_, true, points_, colors_, uvs_, indices_);
        }
    } else {
        ring_.circle(canvas, centre, r_, track_, line_, 1.0);
        UiArcStyle style;
        style.opacity = 1.0;
        style.round_cap = false;
        style.drawn = 1.0;
        ring_.arc(canvas, centre, r_, 0.0, share * GODOT_RING_TURN_DEG, time_, line_, style);
    }

    // The per cent inside the ring, the data face; filled and set only for a new text (T.7 point 5).
    const std::string written = hud_percent(share);
    if (written != percent_set_[which]) {
        std::vector<HudRun> percent = percent_;
        if (!fill_words(percent, {HudPortValue{"value", written}}, failed) || !values_[which].set(percent, failed)) {
            return false;
        }
        percent_set_[which] = written;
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
