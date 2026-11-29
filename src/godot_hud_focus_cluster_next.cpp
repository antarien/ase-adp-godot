/**
 * ASE GODOT ADAPTER - HUD FOCUS CLUSTER FORECAST
 *
 * @file        godot_hud_focus_cluster_next.cpp
 * @brief       The forecast of the focus: the leader under the ring, the next stage and the days to it
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, the forecast of block FocusCluster (see
 *              godot_hud_focus_cluster.hpp, THE FORECAST). FocusCluster::draw calls it after the head and the rows;
 *              it draws the leader from the ring's lower right, texts.hud.next_stage above it and the next stage with
 *              its days under it, and keeps the boxes of all three, so VivariumHudPlaces::context_places can keep a
 *              world sign off them (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2, context things only on free area, T0442).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @register    T0442, D2676
 * @created     2026-11-28
 * @modified    2026-11-28
 * @version     00.00.39.00039 [core]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_focus_cluster.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/patch/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>

#include <initializer_list>

namespace ase::adp::godot {

bool FocusCluster::draw_next(UiPen& canvas, const ::godot::Transform2D& frame,
                             const FocusClusterFrame& now, std::string& failed) {
    if (now.level < level_bars_ || now.dead || !now.next_due) {
        return true;
    }
    const ::godot::Vector2& centre = ring_.centre();
    const double knee = ring_.radius() * leader_knee_;
    const double line_y = centre.y + next_dy_;

    // PRÓXIMO ESTÁGIO: the next stage's word, with the days from levels[2] on (ceil, as the mockup's daysToNext).
    std::string value;
    const uint32_t next = static_cast<uint32_t>(now.stage) + 1u;
    if (next >= GODOT_STAGE_COUNT) {
        failed = "FocusCluster: flora.patch.v1 names a next stage after the last one";
        return false;
    }
    std::string word;
    if (!word_text(stages_[next], word, failed)) {
        return false;
    }
    const std::string days = hud_whole(static_cast<int64_t>(::godot::Math::ceil(now.next_days)));
    // An unreachable stage (register D2676) names the stage and, from levels[2] on, the growing days it lacks;
    // a reachable one the days until it is reached.
    const std::vector<HudRun>& with_days = now.next_unreachable ? next_unrc_days_words_ : next_days_words_;
    const std::vector<HudRun>& without_days = now.next_unreachable ? next_unrc_words_ : next_soon_words_;
    const bool set =
        now.level >= level_numbers_
            ? filled(with_days, {HudPortValue{"stage", word}, HudPortValue{"days", days}}, value, failed)
            : filled(without_days, {HudPortValue{"stage", word}}, value, failed);
    if (!set) {
        return false;
    }
    if (!next_value_.set(value, failed)) {
        return false;
    }

    // L([[TX+R*k, ry+R*k], [TX+from, fy], [TX+end, fy]]) under the ring. EXT_2 row 12 (Jan 27.11. 19:05): the level
    // piece ends at most where the wider of its two texts ends, never beyond hud_focus_next_to_dx; the texts are set
    // above, so they are measured.
    const double text_w = ase::math::max(next_label_.width(canvas, frame, next_label_size_),
                                         next_value_.width(canvas, frame, next_value_size_));
    const double end_dx = ase::math::min(next_to_dx_, next_label_dx_ + text_w);
    ::godot::PackedVector2Array leader;
    leader.push_back(::godot::Vector2(static_cast<float>(centre.x + knee), static_cast<float>(centre.y + knee)));
    leader.push_back(::godot::Vector2(static_cast<float>(centre.x + next_from_dx_), static_cast<float>(line_y)));
    leader.push_back(::godot::Vector2(static_cast<float>(centre.x + ase::math::max(end_dx, next_from_dx_)),
                                      static_cast<float>(line_y)));
    canvas.draw_set_transform_matrix(frame);
    leader_.draw(canvas, leader, soft_, leader_.width(), leader_.drawn(now.elapsed, next_delay_, now.still));

    UiTextPlace label;
    label.at = ::godot::Vector2(static_cast<float>(centre.x + next_label_dx_),
                                static_cast<float>(line_y + next_label_dy_));
    label.size = next_label_size_;
    label.anchor = GODOT_TEXT_ANCHOR_START;
    label.color = soft_;
    label.opacity = 1.0;
    label.fade = true;
    // 29.11. (Jan): the forecast without the outline, as the other cards write; the value's place starts from this one
    label.bare = true;
    label.delay = next_label_delay_;
    label.elapsed = now.elapsed;
    label.still = now.still;
    next_label_.draw(canvas, frame, label);
    UiTextPlace text = label;
    text.at = ::godot::Vector2(static_cast<float>(centre.x + next_label_dx_),
                               static_cast<float>(line_y + next_value_dy_));
    text.size = next_value_size_;
    text.color = ink_;
    text.delay = next_value_delay_;
    next_value_.draw(canvas, frame, text);

    // the forecast keeps the box of its leader, widened by half its line, and the boxes of both texts
    ::godot::Rect2 reach(leader[0], ::godot::Vector2());
    for (int64_t index = 1; index < leader.size(); ++index) {
        reach = reach.expand(leader[index]);
    }
    parts_.push_back(reach.grow(static_cast<float>(leader_.width() * static_cast<double>(GODOT_HALF))));
    parts_.push_back(::godot::Rect2(label.at.x, static_cast<float>(label.at.y - next_label_size_),
                                    static_cast<float>(next_label_.width(canvas, frame, next_label_size_)),
                                    static_cast<float>(next_label_size_)));
    parts_.push_back(::godot::Rect2(text.at.x, static_cast<float>(text.at.y - next_value_size_),
                                    static_cast<float>(next_value_.width(canvas, frame, next_value_size_)),
                                    static_cast<float>(next_value_size_)));
    return true;
}

}  // namespace ase::adp::godot
