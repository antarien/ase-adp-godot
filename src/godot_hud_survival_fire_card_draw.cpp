/**
 * ASE GODOT ADAPTER - HUD SURVIVAL FIRE CARD DRAW
 *
 * @file        godot_hud_survival_fire_card_draw.cpp
 * @brief       Draws the fire card FOGUEIRA on a leader line from the camp fire as the survival mockup's fireCard(st)
 *              and keeps the boxes of what it drew
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U04, see godot_hud_survival_fire_card.hpp. The
 *              card binds its tokens and takes its frame in godot_hud_survival_fire_card.cpp; this unit draws it as
 *              one flag (EXT_2 R2): the leader and the bar, the title, the five stages with the ring on the burning
 *              one, the log of fuel, the burn time and the row of air, smoke and ash with their words.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, B0657, carrier N0448, B1111
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_fire_card.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>

namespace ase::adp::godot {

namespace {

/** `color` with its alpha scaled by `share`: the fade of the group the mark stands in. */
::godot::Color faded(const ::godot::Color& color, double share) {
    ::godot::Color out = color;
    out.a = static_cast<float>(out.a * share);
    return out;
}

/** The point (x, y) in mockup units. */
::godot::Vector2 at(double x, double y) {
    return ::godot::Vector2(static_cast<float>(x), static_cast<float>(y));
}

/** The rounded rectangle (x, y, w, h) with corner `round` as one closed outline: the mockup's <rect rx>. */
UiSvgOutline rounded(double x, double y, double w, double h, double round) {
    UiSvgOutline outline;
    svg_append_rounded_rect(outline,
                            ::godot::Rect2(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w),
                                           static_cast<float>(h)),
                            static_cast<float>(round));
    return outline;
}

}  // namespace

void SurvivalFireCard::stroke_glyph(UiPen& canvas, const ::godot::Transform2D& frame,
                                    const std::vector<UiSvgOutline>& outlines, const ::godot::Vector2& centre,
                                    double size, const ::godot::Color& color, double width) const {
    // GL[name](x, y, k, c): the path data is written for k = 1 about the origin; the mockup scales it by k about
    // (x, y) and keeps the stroke width, so the points move and the width stays.
    const float scale = static_cast<float>(size);
    for (const UiSvgOutline& outline : outlines) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t index = 0; index < outline.points.size(); ++index) {
            placed.points.push_back(centre + outline.points[index] * scale);
        }
        // An open stroke is an L() line or a round-capped path: stroke-linecap round.
        svg_stroke_round(canvas, frame, placed, color, width);
    }
}

void SurvivalFireCard::draw_dots(UiPen& canvas, const std::vector<UiSvgOutline>& outlines,
                                 const ::godot::Vector2& centre, double size, double radius,
                                 const ::godot::Color& color) const {
    // C(x + dx * k, y + dy * k, r, {col: c, fill: c}): the place scales with k, the radius stays in pixels.
    const float scale = static_cast<float>(size);
    for (const UiSvgOutline& outline : outlines) {
        if (outline.points.size() == 0) {
            continue;
        }
        const ::godot::Vector2 place = centre + outline.points[0] * scale;
        canvas.draw_circle(place, static_cast<float>(radius), color, true);
        canvas.draw_circle(place, static_cast<float>(radius), color, false, static_cast<float>(dot_line_));
    }
}

void SurvivalFireCard::draw_stage(UiPen& canvas, const ::godot::Transform2D& frame, const Stage& stage,
                                  const ::godot::Vector2& centre, double size, const ::godot::Color& color) const {
    stroke_glyph(canvas, frame, stage.glyph, centre, size, color, stage.line);
    stroke_glyph(canvas, frame, stage.mark, centre, size, color, stage.mark_line);
    draw_dots(canvas, stage.dots, centre, size, stage.dot_radius, color);
}

void SurvivalFireCard::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    drawn_.clear();
    if (theme_ == nullptr || !shown_ || !placed_ || !opened_) {
        return;
    }
    // every word keeps its box as drawn: its run from the anchor over the cap height above the baseline
    const auto keep = [&](UiTextBlock& block, const UiTextPlace& place) {
        const double wide = block.width(canvas, frame, place.size);
        drawn_.push_back(::godot::Rect2(static_cast<float>(place.at.x - wide * place.anchor),
                                        static_cast<float>(place.at.y - place.size), static_cast<float>(wide),
                                        static_cast<float>(place.size)));
    };
    // every glyph keeps the square of its size about its centre
    const auto square = [&](const ::godot::Vector2& centre, double size) {
        drawn_.push_back(::godot::Rect2(centre - at(size, size), at(size + size, size + size)));
    };
    // THE CARD HANGS ON THE FIRE IN THE WORLD (EXT_2 rows 16, 16a, Jan 27.11. 19:26) AS ONE FLAG (R2): the bar
    // keeps the mockup's height below its fire (anchor_y, elbow_y) and turns to the side with more room; the bar runs
    // over the widest member of the card, every line of the group on the same width (R2.4), moved back and up or down
    // until the card stands inside the world region (R2.5, R3); content, order and sizes unchanged.
    // The leader line bends at 45° into the bar (UiFlag::bend, R2.1), from the fire to the bar's height ey.
    const double fx = static_cast<double>(fire_.x);
    const double fy = static_cast<double>(fire_.y);
    const double elbow_y = fy + elbow_y_ - anchor_y_;
    const double run = flag_.run(widest(canvas, frame));
    double dir = 0.0;
    double ey = 0.0;
    double column = 0.0;
    place(fx, fy, run, elbow_y, dir, ey, column);  // side, lift, fit, and the whole flag off the stick (EXT_2 row 15)
    double bx = 0.0;
    [[maybe_unused]] double edge = 0.0;
    flag_.box(column, dir, run, bx, edge);
    const double share = fade_.progress(elapsed, 0.0, still);
    canvas.draw_set_transform_matrix(frame);

    // The leader line and the bar to the flush edge (UiFlag::leader), {col: DOM.cut}
    const ::godot::PackedVector2Array leader = flag_.leader(fire_, ey, dir, column + dir * run);
    svg_polyline_round(canvas, frame, leader, faded(cut_, share), line_.width());
    ::godot::Rect2 reach(leader[0], ::godot::Vector2());
    for (const ::godot::Vector2& point : leader) {
        reach = reach.expand(point);
    }
    drawn_.push_back(reach.grow(static_cast<float>(line_.width() * GODOT_HALF)));

    // T(bx, ey-8, 'FOGUEIRA · ' + STG[st.stage][1], {z: 10, col: DOM.cut})
    UiTextPlace title;
    title.at = at(bx, ey + title_dy_);
    title.size = title_size_;
    title.anchor = GODOT_TEXT_ANCHOR_START;
    title.bare = true;  // s.html T writes class o.c without sh: no outline
    title.color = cut_;
    title.opacity = 1.0;
    title.fade = true;
    title.elapsed = elapsed;
    title.still = still;
    title_.draw(canvas, frame, title);
    canvas.draw_set_transform_matrix(frame);
    keep(title_, title);

    // STG.forEach((g, i) => GL[g[0]](bx+8+i*24, ey+16, 5.5, on ? DOM.cut : --hud3); on: C(x, ey+16, 9, {w: .6}))
    for (size_t index = 0; index < stages_.size(); ++index) {
        const bool on = static_cast<int32_t>(index) == stage_;
        const ::godot::Color tone = faded(on ? cut_ : faint_, share);
        const ::godot::Vector2 centre = at(bx + stage_dx_ + static_cast<double>(index) * stage_step_, ey + stage_dy_);
        draw_stage(canvas, frame, stages_[index], centre, stage_size_, tone);
        square(centre, ase::math::max(stage_size_, ring_radius_ + ring_line_ * GODOT_HALF));
        if (on) {
            canvas.draw_circle(centre, static_cast<float>(ring_radius_), tone, false, static_cast<float>(ring_line_));
        }
    }

    // <rect x=bx y=ly-4 width=70 height=7 rx=3.5 stroke --hud2 .8> and <rect x=bx+1.5 y=ly-2.5 width=67*fuel
    // height=4 rx=2 fill DOM.ground>
    const double ly = ey + log_dy_;
    svg_stroke(canvas, rounded(bx, ly + log_top_, log_w_, log_h_, log_round_), faded(soft_, share), log_line_);
    drawn_.push_back(::godot::Rect2(at(bx, ly + log_top_), at(log_w_, log_h_)).grow(static_cast<float>(log_line_ * GODOT_HALF)));
    if (fuel_share_ > 0.0) {
        svg_fill(canvas,
                 rounded(bx + fill_inset_, ly + log_top_ + fill_inset_, fill_w_ * fuel_share_, fill_h_, fill_round_),
                 faded(ground_, share));
    }

    // T(bx+76, ly+2.5, 'LENHA n %', {c: d, z: 6.2, col: --hud2})
    UiTextPlace fuel;
    fuel.at = at(bx + fuel_dx_, ly + fuel_dy_);
    fuel.size = fuel_size_;
    fuel.anchor = GODOT_TEXT_ANCHOR_START;
    fuel.bare = true;  // s.html T writes class o.c without sh: no outline; burn takes the same class
    fuel.color = soft_;
    fuel.opacity = 1.0;
    fuel.fade = true;
    fuel.elapsed = elapsed;
    fuel.still = still;
    fuel_.draw(canvas, frame, fuel);
    canvas.draw_set_transform_matrix(frame);
    keep(fuel_, fuel);

    // The burn time under LENHA, in the same class and ink, while the cell burns at a rate (ingle.left.v1).
    if (burning_) {
        UiTextPlace burn = fuel;
        burn.at = at(bx + burn_dx_, ly + burn_dy_);
        burn_.draw(canvas, frame, burn);
        canvas.draw_set_transform_matrix(frame);
        keep(burn_, burn);
    }

    // GL.air(bx+6, ly+20, 5, DOM.flow), GL.smoke(bx+52, ly+20, 6, air ? DOM.alert : --hud2), GL.ash(bx+104, ly+22, 6)
    // The air stream carries the oxygen the fire draws (ATM_OXYGEN_FACTOR): full at normal air, gone at none. A mark
    // whose quantity the record does not carry is not drawn: an unmeasured air never stands as normal air (N0646).
    const ::godot::Color smoke_tone = toxic_ ? alert_ : soft_;
    if (aired_) {
        stroke_glyph(canvas, frame, air_glyph_, at(bx + air_dx_, ly + row_glyph_dy_), air_size_,
                     faded(flow_, share * oxygen_), air_line_);
    }
    if (graded_) {
        stroke_glyph(canvas, frame, smoke_glyph_, at(bx + smoke_dx_, ly + row_glyph_dy_), smoke_size_,
                     faded(smoke_tone, share), glyph_line_);
    }
    // The ash heap carries what the fire left (HUB_ENT_ASH_REQ_ASH): at ash_empty while no ash is left, full once.
    const double ash_ink = ash_kg_value_ > 0.0 ? 1.0 : ash_empty_;
    draw_stage(canvas, frame, stages_[STAGE_ASH], at(bx + ash_dx_, ly + ash_dy_), ash_size_,
               faded(soft_, share * ash_ink));
    square(at(bx + air_dx_, ly + row_glyph_dy_), air_size_);
    square(at(bx + smoke_dx_, ly + row_glyph_dy_), smoke_size_);
    square(at(bx + ash_dx_, ly + ash_dy_), ash_size_);

    // T(bx+18, ly+22, 'AR', {z: 6.6, col: DOM.flow}), T(bx+62, .., 'FUMO'), T(bx+114, .., 'CINZA', {col: --hud2})
    UiTextPlace word;
    word.size = row_word_size_;
    word.anchor = GODOT_TEXT_ANCHOR_START;
    word.bare = true;  // s.html T writes class o.c without sh: no outline
    word.opacity = 1.0;
    word.fade = true;
    word.elapsed = elapsed;
    word.still = still;
    // AR and FUMO name their marks and stand only with them (N0646)
    if (aired_) {
        word.at = at(bx + air_word_dx_, ly + row_word_dy_);
        word.color = flow_;
        air_.draw(canvas, frame, word);
        keep(air_, word);
    }
    if (graded_) {
        word.at = at(bx + smoke_word_dx_, ly + row_word_dy_);
        word.color = smoke_tone;
        smoke_.draw(canvas, frame, word);
        keep(smoke_, word);
    }
    word.at = at(bx + ash_word_dx_, ly + row_word_dy_);
    word.color = soft_;
    ash_word_.draw(canvas, frame, word);
    keep(ash_word_, word);
    word.at = at(bx + ash_kg_dx_, ly + row_word_dy_);
    ash_kg_.draw(canvas, frame, word);
    keep(ash_kg_, word);
}

void SurvivalFireCard::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

}  // namespace ase::adp::godot
