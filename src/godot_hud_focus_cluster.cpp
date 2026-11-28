/**
 * ASE GODOT ADAPTER - HUD FOCUS CLUSTER
 *
 * @file        godot_hud_focus_cluster.cpp
 * @brief       The focus around the chosen plant: its ring, the head, the spine rows and the stage forecast
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, see godot_hud_focus_cluster.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-10
 * @modified    2026-11-28
 * @version     00.00.39.00039 [core]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_focus_cluster.hpp>
#include <ase/adp/godot/godot_hud_spine_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool FocusCluster::bind(const UiTheme& theme, std::string& failed) {
    theme_ = &theme;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_focus_column_dx", &column_dx_},
             {"hud_focus_leader_knee", &leader_knee_},
             {"hud_focus_leader_top", &leader_top_},
             {"hud_focus_leader_delay", &leader_delay_},
             {"hud_focus_title_dx", &title_dx_},
             {"hud_focus_title_y", &title_y_},
             {"hud_focus_title_size", &title_size_},
             {"hud_focus_title_delay", &title_delay_},
             {"hud_focus_subtitle_y", &subtitle_y_},
             {"hud_focus_subtitle_size", &subtitle_size_},
             {"hud_focus_subtitle_delay", &subtitle_delay_},
             {"hud_focus_next_dy", &next_dy_},
             {"hud_focus_next_from_dx", &next_from_dx_},
             {"hud_focus_next_to_dx", &next_to_dx_},
             {"hud_focus_next_delay", &next_delay_},
             {"hud_focus_next_label_dx", &next_label_dx_},
             {"hud_focus_next_label_dy", &next_label_dy_},
             {"hud_focus_next_label_size", &next_label_size_},
             {"hud_focus_next_label_delay", &next_label_delay_},
             {"hud_focus_next_value_dy", &next_value_dy_},
             {"hud_focus_next_value_size", &next_value_size_},
             {"hud_focus_next_value_delay", &next_value_delay_},
             {"hud_focus_soil_dry_below", &soil_dry_},
             {"hud_focus_soil_moist_below", &soil_moist_},
             {"hud_focus_cover_few_below", &cover_few_},
             {"hud_focus_loose_shown_above", &loose_shown_},
             {"hud_focus_decimals", &decimals_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{{"OVERLAY_INK", &ink_},
                                                                       {"OVERLAY_INK_SOFT", &soft_},
                                                                       {"DOMAIN_WATER", &water_},
                                                                       {"DOMAIN_LIFE", &life_},
                                                                       {"DOMAIN_GROUND", &ground_},
                                                                       {"DOMAIN_FLOW", &flow_},
                                                                       {"DOMAIN_ALERT", &alert_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    std::vector<HudRun> species;
    std::vector<HudRun> next_stage;
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{
             {"focus_share", &share_words_},
             {"focus_soil_full", &soil_full_words_},
             {"focus_loose_share", &loose_share_words_},
             {"focus_sap_fill", &sap_fill_words_},
             {"next_in_days", &next_days_words_},
             {"next_soon", &next_soon_words_},
             {"next_unreachable_days", &next_unrc_days_words_},
             {"next_unreachable", &next_unrc_words_},
             {"selection_of", &selection_words_},
             {"species", &species},
             {"next_stage", &next_stage}}) {
        if (!theme.words(slot.first, *slot.second)) {
            failed = std::string("texts.hud.") + slot.first;
            return false;
        }
    }

    // One word per stage the view knows, never a count of this unit.
    stages_.clear();
    for (uint8_t stage = 0; stage < GODOT_STAGE_COUNT; ++stage) {
        const std::string key = "stages." + std::to_string(static_cast<uint32_t>(stage));
        std::vector<HudRun> word;
        if (!theme.words(key, word)) {
            failed = "texts.hud." + key;
            return false;
        }
        stages_.push_back(word);
    }

    // The thresholds of perception are the spec's levels, never a number of this unit.
    const std::vector<uint32_t>& levels = theme.spec().levels;
    if (levels.size() < 3) {
        failed = "hud.perception.levels";
        return false;
    }
    level_bars_ = levels[1];
    level_numbers_ = levels[2];

    return ring_.bind(theme, failed) && leader_.bind(theme, failed) && spine_.bind(theme, failed) &&
           title_.bind_title(theme, failed) && subtitle_.bind_label(theme, failed) &&
           next_label_.bind_label(theme, failed) && next_value_.bind_label(theme, failed) &&
           title_.set(species, failed) && next_label_.set(next_stage, failed);
}

bool FocusCluster::filled(const std::vector<HudRun>& runs, const std::vector<HudPortValue>& values,
                          std::string& out, std::string& failed) {
    std::vector<HudRun> copy = runs;
    return fill_words(copy, values, failed) && word_text(copy, out, failed);
}

std::string FocusCluster::percent(double share) {
    return hud_percent(share);
}

bool FocusCluster::draw(UiPen& canvas, const ::godot::Transform2D& frame,
                        const FocusClusterFrame& now, std::string& failed) {
    if (!now.cond_known) {
        failed = "FocusCluster: the condition of the patch in focus equals none of the codes of flora.cond.v1";
        return false;
    }
    FocusRingFrame ring;
    ring.trunk = now.trunk;
    ring.height = now.height;
    ring.level = now.level;
    ring.stage = now.stage;
    ring.dead = now.dead;
    ring.soil_rel = now.soil_rel;
    ring.growth_share = now.growth_share;
    ring.elapsed = now.elapsed;
    ring.still = now.still;

    std::vector<UiSpineRow> lines;
    std::string area;
    if (!ring_.draw(canvas, frame, ring, failed) || !rows(now, lines, failed) || !marks(now, lines, failed) ||
        !spine_.set(lines, failed) ||
        !filled(selection_words_, {HudPortValue{"place", hud_whole(now.area)}}, area, failed) ||
        !subtitle_.set(area, failed)) {
        return false;
    }
    // B1001: while the body rail draws in the same view, the whole card - leader, species, area line and rows -
    // yields left until its widest text ends at the rail's content; the texts are set above, so they are measured.
    double need = 0.0;
    if (now.rail) {
        const double head = title_dx_ + ase::math::max(title_.width(canvas, frame, title_size_),
                                                       subtitle_.width(canvas, frame, subtitle_size_));
        need = ase::math::max(head, spine_.need(canvas, frame));
    }
    const double column_x = spine_column_x(ring_.centre().x + column_dx_, now.rail, spine_.rail_left(), need);
    // EXT_2 row 12: no dot sits on the leader's knee. A dot nearer the knee than its clearance lifts the whole card
    // until it stands its clearance above the knee; the rows are a row step apart, more than twice the clearance, so
    // one dot at most lies that near.
    const double knee = knee_y(column_x);
    const double clear = spine_.clear();
    double lift = 0.0;
    for (size_t index = 0; index < spine_.count(); ++index) {
        const double dot = spine_.dot_y(index, 0.0);
        if (ase::math::abs(dot - knee) < clear) {
            lift = ase::math::max(lift, dot - (knee - clear));
        }
    }
    draw_head(canvas, frame, now, column_x, lift);
    spine_.draw(canvas, frame, column_x, lift, now.elapsed, now.still, now.debug, now.rail);
    return draw_next(canvas, frame, now, failed);
}

double FocusCluster::knee_y(double column_x) const {
    // L([[TX+R*k, ry-R*k], [SX, ry-R*k-(SX-TX-R*k)], ...]): a column that yielded left of the ring's knee point
    // (B1001) is reached forty-five degrees up as well, never down.
    const ::godot::Vector2& centre = ring_.centre();
    const double knee = ring_.radius() * leader_knee_;
    return centre.y - knee - ase::math::abs(column_x - (centre.x + knee));
}

void FocusCluster::draw_head(UiPen& canvas, const ::godot::Transform2D& frame, const FocusClusterFrame& now,
                             double column_x, double lift) {
    // L([[TX+R*k, ry-R*k], [SX, knee], [SX, top]]): forty-five degrees up, then straight up, as a pearl chain
    // (EXT_2 row 12): the upright piece stops a dot's radius and its gap before and after every dot it passes, and
    // the whole line grows from the ring as the drawn form does.
    const ::godot::Vector2& centre = ring_.centre();
    const double knee = ring_.radius() * leader_knee_;
    const ::godot::Vector2 start(static_cast<float>(centre.x + knee), static_cast<float>(centre.y - knee));
    const double bend_y = knee_y(column_x);
    const ::godot::Vector2 bend(static_cast<float>(column_x), static_cast<float>(bend_y));
    const double top = leader_top_ - lift;
    const double diagonal = static_cast<double>(start.distance_to(bend));
    const double length = diagonal + ase::math::max(bend_y - top, 0.0);
    const double reach = length * leader_.drawn(now.elapsed, leader_delay_, now.still);
    // the point at the way `way` along the leader from the ring
    const auto at = [&](double way) {
        if (way <= diagonal) {
            return diagonal > 0.0 ? start.lerp(bend, static_cast<float>(way / diagonal)) : bend;
        }
        return ::godot::Vector2(static_cast<float>(column_x), static_cast<float>(bend_y - (way - diagonal)));
    };
    canvas.draw_set_transform_matrix(frame);
    // the pieces between the cuts: the rows stand top down, so their ways along the leader fall; walked from the
    // last row up, the cuts come in rising order
    const double cut = spine_.cut();
    double from = 0.0;
    const auto piece = [&](double to) {
        const double end = ase::math::min(to, reach);
        if (end > from) {
            ::godot::PackedVector2Array line;
            line.push_back(at(from));
            if (from < diagonal && end > diagonal) {
                line.push_back(bend);
            }
            line.push_back(at(end));
            leader_.draw(canvas, line, soft_, leader_.width(), 1.0);
        }
    };
    for (size_t index = spine_.count(); index > 0; --index) {
        const double dot = spine_.dot_y(index - 1, lift);
        if (dot < top || dot > bend_y) {
            continue;
        }
        const double way = diagonal + (bend_y - dot);
        piece(way - cut);
        from = ase::math::max(from, way + cut);
    }
    piece(length);

    UiTextPlace text;
    text.at = ::godot::Vector2(static_cast<float>(column_x + title_dx_), static_cast<float>(title_y_ - lift));
    text.size = title_size_;
    text.anchor = GODOT_TEXT_ANCHOR_START;
    text.color = ink_;
    text.opacity = 1.0;
    text.fade = true;
    text.delay = title_delay_;
    text.elapsed = now.elapsed;
    text.still = now.still;
    title_.draw(canvas, frame, text);
    UiTextPlace line = text;
    line.at = ::godot::Vector2(static_cast<float>(column_x + title_dx_), static_cast<float>(subtitle_y_ - lift));
    line.size = subtitle_size_;
    line.color = soft_;
    line.delay = subtitle_delay_;
    subtitle_.draw(canvas, frame, line);
}

bool FocusCluster::rows(const FocusClusterFrame& now, std::vector<UiSpineRow>& out, std::string& failed) const {
    out.clear();
    const bool bars = now.level >= level_bars_;
    const bool dead = now.dead;
    const bool dry = now.soil_rel < soil_dry_;

    // ESTÁGIO: the stage's word, or the dash for a dead stand; the pips lit up to the stage.
    UiSpineRow stage;
    if (!plain_word(*theme_, "row_stage", stage.label, failed) ||
        !(dead ? plain_word(*theme_, "words.none", stage.value, failed)
               : word_text(stages_[now.stage], stage.value, failed)) ||
        !plain_word(*theme_, "focus_source.stage", stage.source, failed)) {
        return false;
    }
    stage.tone = life_;
    // EXT_2 row 12: the stage dot follows the leaf, the shade the scene paints the leaves from: DOMAIN_LIFE turned
    // toward the season's colour by its share (gold before the fall), then toward LEAF_DRY by leaf_dry_share while the
    // stand wilts or is dead; the pips stay in DOMAIN_LIFE (Jan 27.11. 19:09)
    stage.own_dot = true;
    stage.dot = life_;
    if (now.leaf.shown) {
        const ::godot::Color& season = now.leaf.season;
        stage.dot = stage.dot.lerp(::godot::Color(season.r, season.g, season.b), season.a);
        if (now.wilted || now.dead) {
            const ::godot::Color& dry = now.leaf.dry;
            stage.dot = stage.dot.lerp(::godot::Color(dry.r, dry.g, dry.b), dry.a);
        }
    }
    stage.pips = true;
    stage.pips_lit = dead ? 0 : static_cast<int32_t>(now.stage) + 1;
    out.push_back(stage);

    // ÁGUA NO SOLO: a word, the share with its bar, or the millimetres beside the share.
    UiSpineRow soil;
    if (!plain_word(*theme_, "row_soil", soil.label, failed) ||
        !plain_word(*theme_, "focus_source.soil", soil.source, failed)) {
        return false;
    }
    const std::string soil_mm = hud_rounded(now.soil_mm, static_cast<int32_t>(decimals_));
    const bool soil_set =
        now.level >= level_numbers_
            ? filled(soil_full_words_, {HudPortValue{"mm", soil_mm}, HudPortValue{"rel", percent(now.soil_rel)}},
                     soil.value, failed)
            : (bars ? filled(share_words_, {HudPortValue{"rel", percent(now.soil_rel)}}, soil.value, failed)
                    : plain_word(*theme_, dry ? "words.dry" : (now.soil_rel < soil_moist_ ? "words.moist" : "words.wet"),
                                 soil.value, failed));
    if (!soil_set) {
        return false;
    }
    soil.tone = dry ? alert_ : water_;
    soil.alert = dry;
    soil.bar = bars;
    soil.share = now.soil_rel;
    out.push_back(soil);

    // COBERTURA: few or good, or the share with its bar.
    UiSpineRow cover;
    if (!plain_word(*theme_, "row_cover", cover.label, failed) ||
        !plain_word(*theme_, "focus_source.cover", cover.source, failed) ||
        !(bars ? filled(share_words_, {HudPortValue{"rel", percent(now.coverage)}}, cover.value, failed)
               : plain_word(*theme_, now.coverage < cover_few_ ? "words.few" : "words.good", cover.value, failed))) {
        return false;
    }
    cover.tone = ground_;
    cover.bar = bars;
    cover.share = now.coverage;
    out.push_back(cover);
    return true;
}

bool FocusCluster::marks(const FocusClusterFrame& now, std::vector<UiSpineRow>& out, std::string& failed) const {
    const bool bars = now.level >= level_bars_;

    // SOLO: the loosened share above its threshold (the mockup's st.loose > .05), the word or the share.
    if (now.loose_share > loose_shown_) {
        UiSpineRow loose;
        if (!plain_word(*theme_, "row_loose", loose.label, failed) ||
            !plain_word(*theme_, "focus_source.loose", loose.source, failed)) {
            return false;
        }
        loose.tone = ground_;
        loose.bar = bars;
        loose.share = now.loose_share;
        const bool set = bars ? filled(loose_share_words_, {HudPortValue{"rel", percent(now.loose_share)}},
                                       loose.value, failed)
                              : plain_word(*theme_, "words.loose", loose.value, failed);
        if (!set) {
            return false;
        }
        out.push_back(loose);
    }

    // SEIVA: the vessel's fill while a tap runs (the mockup's st.tap), the word or litres over capacity.
    if (now.sap_running) {
        UiSpineRow sap;
        if (!plain_word(*theme_, "row_sap", sap.label, failed) ||
            !plain_word(*theme_, "focus_source.sap", sap.source, failed)) {
            return false;
        }
        const int decimals = static_cast<int>(decimals_);
        sap.tone = flow_;
        sap.bar = bars && now.sap_cap_l > 0.0;
        sap.share = sap.bar ? now.sap_l / now.sap_cap_l : 0.0;
        const bool set = bars ? filled(sap_fill_words_,
                                       {HudPortValue{"l", hud_rounded(now.sap_l, decimals)},
                                        HudPortValue{"cap", hud_rounded(now.sap_cap_l, decimals)}},
                                       sap.value, failed)
                              : plain_word(*theme_, "words.flowing", sap.value, failed);
        if (!set) {
            return false;
        }
        out.push_back(sap);
    }

    // CONDIÇÃO: the mark ase-plant set on the stand.
    if (now.wilted || now.dead) {
        UiSpineRow condition;
        if (!plain_word(*theme_, "row_condition", condition.label, failed) ||
            !plain_word(*theme_, now.dead ? "words.dead" : "words.wilted", condition.value,
                        failed) ||
            !plain_word(*theme_, "focus_source.condition", condition.source, failed)) {
            return false;
        }
        condition.tone = alert_;
        condition.alert = true;
        out.push_back(condition);
    }
    return true;
}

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
    return true;
}

}  // namespace ase::adp::godot
