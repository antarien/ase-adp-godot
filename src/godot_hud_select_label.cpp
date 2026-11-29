/**
 * ASE GODOT ADAPTER - HUD SELECT LABEL
 *
 * @file        godot_hud_select_label.cpp
 * @brief       The reading of a single tap: what the selected thing is, at the depth of perception
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD row L01, see godot_hud_select_label.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-11-12
 * @modified    2026-11-28
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_select_label.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

/** A line of text at the baseline point (x, y), anchored at `anchor`, shown at once as the mockup's T() without fade. */
UiTextPlace line_at(double x, double y, double size, double anchor, const ::godot::Color& color,
                    const SelectLabelFrame& now) {
    UiTextPlace place;
    place.at = at(x, y);
    place.size = size;
    place.anchor = anchor;
    place.color = color;
    place.opacity = 1.0;
    place.fade = false;
    place.delay = 0.0;
    place.elapsed = now.elapsed;
    place.still = now.still;
    return place;
}

}  // namespace

bool SelectLabel::bind(const UiTheme& theme, std::string& failed) {
    theme_ = &theme;
    widgets_.clear();
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_select_rise", &rise_},
             {"hud_select_min_y", &min_y_},
             {"hud_select_anchor_dy", &anchor_dy_},
             {"hud_select_text_gap", &text_gap_},
             {"hud_select_title_dy", &title_dy_},
             {"hud_select_title_size", &title_size_},
             {"hud_select_facts_dy", &facts_dy_},
             {"hud_select_facts_size", &facts_size_},
             {"hud_select_facts_step", &facts_step_},
             {"hud_select_hint_size", &hint_size_},
             {"hud_select_hint_step", &hint_step_},
             {"hud_select_asset_size", &asset_size_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{{"OVERLAY_INK", &ink_},
                                                                       {"OVERLAY_INK_SOFT", &soft_},
                                                                       {"OVERLAY_INK_FAINT", &faint_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{
             {"tap_open", &tap_open_}, {"tap_use", &tap_use_}, {"tap_hand", &tap_hand_}}) {
        if (!theme.words(slot.first, *slot.second)) {
            failed = std::string("texts.hud.") + slot.first;
            return false;
        }
    }
    if (!flag_.bind(theme, failed) || !title_text_.bind_title(theme, failed) || !label_text_.bind_label(theme, failed) ||
        !data_text_.bind_data(theme, failed) || !line_.bind(theme, failed)) {
        return false;
    }
    const std::vector<uint32_t>& levels = theme.spec().levels;
    if (levels.size() < 3) {
        failed = "hud.perception.levels";
        return false;
    }
    level_facts_ = levels[1];
    level_asset_ = levels[2];
    return true;
}

const ItemWidget* SelectLabel::widget(const std::string& id, std::string& failed) {
    for (const ItemWidget& bound : widgets_) {
        if (bound.id() == id) {
            return &bound;
        }
    }
    std::string widget_class;
    if (theme_ == nullptr || !theme_->item_widget_class(id, widget_class)) {
        failed = "hud.items." + id + ".widget";
        return nullptr;
    }
    ItemWidget made;
    if (!made.bind(*theme_, widget_class.c_str(), failed)) {
        return nullptr;
    }
    widgets_.push_back(made);
    return &widgets_.back();
}

void SelectLabel::put(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                      const UiTextPlace& place) {
    block.draw(canvas, frame, place);
    canvas.draw_set_transform_matrix(frame);
    // the word's box as drawn: its run from the anchor over the cap height above the baseline
    const double wide = block.width(canvas, frame, place.size);
    drawn_.push_back(::godot::Rect2(static_cast<float>(place.at.x - wide * place.anchor),
                                    static_cast<float>(place.at.y - place.size), static_cast<float>(wide),
                                    static_cast<float>(place.size)));
}

void SelectLabel::put_rows(UiPen& canvas, const ::godot::Transform2D& frame, std::vector<UiTextBlock>& rows,
                           UiTextPlace place, double step) {
    for (UiTextBlock& row : rows) {
        put(canvas, frame, row, place);
        place.at.y += static_cast<float>(step);
    }
}

void SelectLabel::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

bool SelectLabel::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SelectLabelFrame& now,
                       std::string& failed) {
    const ItemWidget* item = widget(now.id, failed);
    if (item == nullptr) {
        return false;
    }
    // ax, ay: the top centre of the box; the flag opens to the side with more room in the world region (EXT_2 R2.5).
    const double ax = static_cast<double>(now.box.position.x) + static_cast<double>(now.box.size.x) / 2.0;
    const double ay = static_cast<double>(now.box.position.y);
    const double side = flag_.side(ax);
    const double elbow_y = ::ase::math::max(min_y_, ay - rise_);

    // The lines of the flag: the name, the reading from the perception level on, the hint of the tap.
    const bool with_facts = now.level >= level_facts_;
    std::vector<HudRun> facts;
    if (with_facts) {
        // wt(o): a stack weighs its count of ones (the widget multiplies), every other thing what the bridge weighed.
        ItemWidgetCarry carry;
        carry.length_cm = now.length_cm;
        carry.mass_kg = now.stack ? now.kg : now.weight_kg;
        carry.volume_l = now.litres;
        carry.count = static_cast<uint32_t>(::ase::math::max(now.count, static_cast<int64_t>(0)));
        if (!item->reading(carry, now.stack, facts, failed)) {
            return false;
        }
    }
    const std::vector<HudRun>& hint = now.opens ? tap_open_ : now.held ? tap_use_ : tap_hand_;
    // THE BAR RUNS AS FAR AS THE FLAG'S WIDEST LINE (EXT_2 R2.2, R2.6): every line is broken by UiFlag::rows into rows
    // no wider than the greatest bar, measured on the face it is drawn with; the widest row plus the inner margin on
    // both sides, held between the least and greatest bar, is the run of the bar.
    double widest = 0.0;
    if (!flag_.rows(canvas, frame, title_text_, item->name(), title_size_, 0.0, title_rows_, widest, failed) ||
        !flag_.rows(canvas, frame, label_text_, hint, hint_size_, 0.0, hint_rows_, widest, failed) ||
        (with_facts && !flag_.rows(canvas, frame, data_text_, facts, facts_size_, 0.0, facts_rows_, widest, failed))) {
        return false;
    }
    // D.asset || D.phase04: the seeds have no asset yet and name what phase 04 draws them from. An asset name is a
    // developer text (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 R4): only in the debug view, and then part of the flag.
    const bool with_asset = now.debug_on && now.level >= level_asset_;
    std::vector<HudRun> drawn_from;
    if (with_asset) {
        std::string asset;
        std::vector<std::string> verbs;
        std::string tone;
        double view_w = 0.0;
        double view_h = 0.0;
        std::string phase04;
        if (!theme_->item_thing(now.id, tone, asset, verbs, view_w, view_h) ||
            !theme_->item_phase04(now.id, phase04)) {
            failed = "hud.items." + now.id + ".asset, .phase04";
            return false;
        }
        drawn_from.push_back(HudRun{asset.empty() ? phase04 : asset, std::string()});
        if (!flag_.rows(canvas, frame, data_text_, drawn_from, asset_size_, 0.0, asset_rows_, widest, failed)) {
            return false;
        }
    }
    const double run = flag_.run(widest);
    const double anchor = GODOT_TEXT_ANCHOR_START;
    // A name broken into several rows grows upwards, so its last row keeps the place above the elbow; every other
    // broken line pushes the lines below it down by hud_select_facts_step per added row (R2.2).
    const auto added = [](const std::vector<UiTextBlock>& rows) {
        return static_cast<double>(rows.empty() ? 0 : rows.size() - 1);
    };
    // Nor over the top or bottom edge (R2.5, R3): the elbow moves until the flag, from the cap of the name's first
    // row down to the last row's baseline, stands inside the world region.
    double low = elbow_y + facts_dy_;
    if (with_facts) {
        low += facts_step_ * static_cast<double>(facts_rows_.size());
    }
    low += facts_step_ * added(hint_rows_);
    if (with_asset) {
        low += hint_step_ + facts_step_ * added(asset_rows_);
    }
    const double ey =
        elbow_y + flag_.lift(elbow_y + title_dy_ - facts_step_ * added(title_rows_) - title_size_, low);
    // THE LEADER LINE BENDS AT 45° (R2.1): from the box's top it turns into the bar as far to the side as the bar
    // lies above it (UiFlag::bend); the text column starts hud_select_text_gap beyond the bend.
    const ::godot::Vector2 from = at(ax, ay + anchor_dy_);
    const double ex = flag_.bend(ax, ay + anchor_dy_, ey, side);
    const double lx = ex + side * text_gap_;
    // EVERY LINE STARTS AT THE LEFT OF THE TEXT BOX (R2.3), on whichever side the flag opens: the bar from lx towards
    // the side, inset by hud_flag_pad on both sides; every line anchored at its start. The select flag draws no bar
    // or underline below its lines, so nothing ends at the flush edge.
    // Never over a region edge (R2.5, R3): the bar's column moves back towards the box until the bar ends inside.
    const double column_x = flag_.fit(lx, side, run);
    double text_x = 0.0;
    [[maybe_unused]] double edge = 0.0;
    flag_.box(column_x, side, run, text_x, edge);

    canvas.draw_set_transform_matrix(frame);
    const ::godot::PackedVector2Array leader = flag_.leader(from, ey, side, column_x + side * run);
    line_.draw(canvas, leader, item->tone(), line_.width(), line_.drawn(now.elapsed, 0.0, now.still));
    drawn_.clear();
    ::godot::Rect2 reach(leader[0], ::godot::Vector2());
    for (const ::godot::Vector2& point : leader) {
        reach = reach.expand(point);
    }
    drawn_.push_back(reach.grow(static_cast<float>(line_.width() * GODOT_HALF)));

    put_rows(canvas, frame, title_rows_,
             line_at(text_x, ey + title_dy_ - facts_step_ * added(title_rows_), title_size_, anchor, item->tone(), now),
             facts_step_);
    double yy = ey + facts_dy_;
    if (with_facts) {
        put_rows(canvas, frame, facts_rows_, line_at(text_x, yy, facts_size_, anchor, ink_, now), facts_step_);
        yy += facts_step_ * static_cast<double>(facts_rows_.size());
    }
    put_rows(canvas, frame, hint_rows_, line_at(text_x, yy, hint_size_, anchor, soft_, now), facts_step_);
    yy += hint_step_ + facts_step_ * added(hint_rows_);
    if (with_asset) {
        put_rows(canvas, frame, asset_rows_, line_at(text_x, yy, asset_size_, anchor, faint_, now), facts_step_);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    return true;
}

}  // namespace ase::adp::godot
