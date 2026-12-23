/**
 * ASE GODOT ADAPTER - HUD SURVIVAL BODY RAIL DRAW
 *
 * @file        godot_hud_survival_body_rail_draw.cpp
 * @brief       Draws the body rail CORPO at the right edge of the care view and keeps the places of what it drew
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U01, see godot_hud_survival_body_rail.hpp. The
 *              unit draws the rail as the survival mockup's corpo(st) does: the pearl line, the turned word CORPO,
 *              one row per shown quantity with glyph, bar, word and number, and the pulse under the last row. It keeps
 *              the box of the line's pieces, of the word and of the pulse as drawn, the parts a world sign anchored
 *              in the scene never covers (EXT_2, Jan 27.11. 19:51); godot_hud_survival_body_rail.cpp binds the
 *              tokens, takes the body's values and answers the row targets.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528, N0530, carrier N0448
 * @created     2026-11-28
 * @modified    2026-12-09
 * @version     00.00.22.00023 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <initializer_list>

namespace ase::adp::godot {

namespace {

/** `color` with its alpha scaled by `share`: the fade of the group the mark stands in. */
::godot::Color faded(const ::godot::Color& color, double share) {
    ::godot::Color out = color;
    out.a = static_cast<float>(out.a * share);
    return out;
}

}  // namespace

void SurvivalBodyRail::stroke_glyph(UiPen& canvas, const ::godot::Transform2D& frame,
                                    const std::vector<UiSvgOutline>& outlines, const ::godot::Vector2& centre,
                                    double size, const ::godot::Color& color, double width, double joined) const {
    // GL[name](x, y, k, c): the path data is written for k = 1 about the origin; the mockup scales it by k about
    // (x, y) and keeps the stroke width, so the points move and the width stays. Its open strokes are L() lines,
    // stroke-linecap round; GL.health names stroke-linejoin round for its closed path.
    const float scale = static_cast<float>(size);
    for (const UiSvgOutline& outline : outlines) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t at = 0; at < outline.points.size(); ++at) {
            placed.points.push_back(centre + outline.points[at] * scale);
        }
        if (joined > 0.0) {
            svg_stroke_joined(canvas, frame, placed, color, width);
        } else {
            svg_stroke_round(canvas, frame, placed, color, width);
        }
    }
}

void SurvivalBodyRail::draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still) {
    if (theme_ == nullptr) {
        return;
    }
    canvas.draw_set_transform_matrix(frame);
    drawn_.clear();
    chain_lines_.clear();
    chain_beads_.clear();
    // THE LINE IS A PEARL CHAIN (EXT_2 rows 11, 11b, 11i, plan rule at 10 and T03): it begins under the word CORPO at
    // top, runs through no symbol and stops hud_survival_rail_pearl_gap radii (half a diameter) before each and
    // goes on as far after it; the symbols are the shown rows' glyphs and, as the lowest pearl, the pulse right
    // under the last row. The gaps follow the rows as they come and go; the line never passes the rail's foot.
    // the pulse is the lower bound, the place after the last shown row (row_at)
    const double pulse_y = row_at(shown_);
    double cursor = top_;
    const auto pearl = [&](double centre, double radius) {
        const double gap = radius * pearl_gap_;
        const double end = ase::math::min(centre - radius - gap, bottom_);
        if (end > cursor) {
            ::godot::PackedVector2Array piece;
            piece.push_back(::godot::Vector2(static_cast<float>(x_), static_cast<float>(cursor)));
            piece.push_back(::godot::Vector2(static_cast<float>(x_), static_cast<float>(end)));
            svg_polyline_round(canvas, frame, piece, faint_, line_.width());
            const double half = line_.width() * GODOT_HALF;
            drawn_.push_back(::godot::Rect2(static_cast<float>(x_ - half), static_cast<float>(cursor),
                                            static_cast<float>(half + half), static_cast<float>(end - cursor)));
            chain_lines_.push_back(drawn_.back());
        }
        cursor = centre + radius + gap;
        chain_beads_.push_back(::godot::Rect2(static_cast<float>(x_ - radius), static_cast<float>(centre - radius),
                                              static_cast<float>(radius + radius), static_cast<float>(radius + radius)));
    };
    for (size_t index = 0; index < shown_; ++index) {
        pearl(row_at(index), glyph_size_);  // a glyph spans one size about its centre
    }
    pearl(pulse_y, pulse_size_);

    // T(label_x, label_y, 'CORPO', {z, a: start, tr: rotate(turn x label_y), col: --hud2}): the counterpart of SINAIS
    // on the right edge (EXT_2 row 11a): the same height, the same distances to its edge and to its line
    UiTextPlace word;
    word.at = ::godot::Vector2(static_cast<float>(label_x_), static_cast<float>(label_y_));
    word.size = label_size_;
    word.anchor = GODOT_TEXT_ANCHOR_START;
    word.bare = true;  // s.html T writes class o.c without sh: no outline
    word.color = soft_;
    word.opacity = 1.0;
    word.elapsed = elapsed;
    word.still = still;
    word.rotate_deg = label_turn_;
    word.pivot = word.at;
    label_.draw(canvas, frame, word);
    {
        // the word's box as drawn: its run from the anchor over the cap height, turned about the pivot like the text
        const double wide = label_.width(canvas, frame, label_size_);
        const float turn = static_cast<float>(label_turn_ / GODOT_RING_TURN_DEG) * ase::math::TWO_PI;
        const ::godot::Vector2 corner(static_cast<float>(label_x_ - wide * word.anchor),
                                      static_cast<float>(label_y_ - label_size_));
        const ::godot::Vector2 run(static_cast<float>(wide), 0.0f);
        const ::godot::Vector2 rise(0.0f, static_cast<float>(label_size_));
        ::godot::Rect2 box(word.pivot + (corner - word.pivot).rotated(turn), ::godot::Vector2());
        for (const ::godot::Vector2& point : {corner + run, corner + rise, corner + run + rise}) {
            box = box.expand(word.pivot + (point - word.pivot).rotated(turn));
        }
        drawn_.push_back(box);
    }

    double place = 0.0;
    for (Row* walked : {&heat_, &hunger_, &thirst_, &energy_, &fatigue_, &health_}) {
        Row& row = *walked;
        if (!row.shown) {
            continue;
        }
        const double y = row_at(static_cast<size_t>(place));
        const double delay = row_delay_ * place;
        const double share = fade_.progress(elapsed, delay, still);
        canvas.draw_set_transform_matrix(frame);
        const ::godot::Color tone = faded(row.tone, share);
        const ::godot::Vector2 centre(static_cast<float>(x_), static_cast<float>(y));
        stroke_glyph(canvas, frame, row.stem, centre, glyph_size_, tone, stem_line_, row.joined);
        stroke_glyph(canvas, frame, row.glyph, centre, glyph_size_, tone, glyph_line_, row.joined);
        // AN ALARM OPENS NO FLAG (EXT_2 Anhang A R1 point 3): it colours the pictogram in the alert tone and lets it
        // pulse, a ring of the glyph's own size and line on hud_anim_pulse, as an alerting sign pulses on SINAIS
        if (row.alert) {
            canvas.draw_set_transform_matrix(frame);
            ring_.pulse(canvas, centre, glyph_size_, tone, glyph_line_, elapsed, still);
        }
        // AT REST ONLY THE PICTOGRAM (EXT_2 Anhang A R1 point 1): no value text and no horizontal bar while the
        // row's own flag is closed - a tap opens the row it met, never the others (2026-11-30); the glyph keeps its
        // tone, so an alarm still colours it (R1 point 3)
        // A row whose flag just closed fades out over bar_fade_ (close_cover) before it stands as a pictogram alone; a
        // replay of the HUD starts its clock again, and the fade then plays from the new clock.
        double closing = 1.0;
        if (!row.open && row.closing) {
            if (row.closed || elapsed < row.closed_at) {
                row.closed_at = elapsed;
                row.closed = false;
            }
            closing = close_cover(row, elapsed, still);
            row.closing = closing > 0.0;
        }
        if (!opened_ || (!row.open && !row.closing)) {
            row.changed = false;
            place += 1.0;
            continue;
        }

        // The bar is a scale of half the track's length (EXT_2 row 11, Jan 27.11. 18:25): the scale in --hud3, the
        // bad ranges at its ends in the alert tone, the comfort zone in the life tone, never laid over each other
        // (the bridge orders bad_low <= good_low <= good_high <= bad_high), and the triangle at the value.
        // The bar rises when the row's flag opens and stands while it is open (bar_cover). A replay of the HUD starts
        // its clock again: a bar lit before stands on, it never waits for the old clock to come back.
        if (row.changed) {
            row.lit = true;
            row.lit_at = elapsed;
            row.changed = false;
        } else if (row.lit && elapsed < row.lit_at) {
            row.lit_at = elapsed - bar_rise_;
        }
        // a new number under the open flag lights the number itself (change_cover); the bar keeps standing
        if (row.moved) {
            row.marked = true;
            row.moved_at = elapsed;
            row.moved = false;
        } else if (row.marked && elapsed < row.moved_at) {
            row.moved_at = elapsed - bar_hold_ - bar_fade_;
        }
        const double bar = share * closing * bar_cover(row, elapsed, still);
        const double track_y = y + track_dy_;
        if (bar > 0.0) {
            stroke_range(canvas, frame, track_y, 0.0, 1.0, faded(faint_, bar), line_.width());
            stroke_range(canvas, frame, track_y, 0.0, row.bad_low, faded(alert_, bar), fill_line_);
            stroke_range(canvas, frame, track_y, row.bad_high, 1.0, faded(alert_, bar), fill_line_);
            stroke_range(canvas, frame, track_y, row.good_low, row.good_high, faded(life_, bar), fill_line_);
            const float marker_x = static_cast<float>(bar_left_ + (track_right_ - bar_left_) * row.fill);
            const float tip = static_cast<float>(track_y - marker_gap_);
            const float half = static_cast<float>(marker_half_);
            const float top = tip - static_cast<float>(marker_h_);
            ::godot::PackedVector2Array marker;
            marker.push_back(::godot::Vector2(marker_x, tip));
            marker.push_back(::godot::Vector2(marker_x - half, top));
            marker.push_back(::godot::Vector2(marker_x + half, top));
            canvas.draw_colored_polygon(marker, faded(ink_, bar));
        }

        // T(name_x, y+dy, word, {z, a: end, col: tone}) and T(number_x, y+dy, value, {c: d, z, col: --hud2})
        UiTextPlace name;
        name.at = ::godot::Vector2(static_cast<float>(name_x_), static_cast<float>(y + text_dy_));
        name.size = name_size_;
        name.anchor = GODOT_TEXT_ANCHOR_END;
        name.bare = true;  // s.html T writes class o.c without sh: no outline
        name.color = row.tone;
        name.opacity = closing;
        name.fade = true;
        name.delay = delay;
        name.elapsed = elapsed;
        name.still = still;
        row.name.draw(canvas, frame, name);
        // Number and word never overlap (EXT_2 row 11f, Jan 27.11. 18:21): both are measured on the face, and a
        // number that would reach into the word stands hud_survival_rail_text_gap left of it instead of at number_x.
        const double word_left = name_x_ - row.name.width(canvas, frame, name_size_);
        const double number_w = row.number.width(canvas, frame, number_size_);
        const double number_at = ase::math::min(number_x_, word_left - text_gap_ - number_w);
        UiTextPlace number;
        number.at = ::godot::Vector2(static_cast<float>(number_at), static_cast<float>(y + text_dy_));
        number.size = number_size_;
        number.anchor = GODOT_TEXT_ANCHOR_START;
        number.bare = true;  // s.html T writes class o.c without sh: no outline
        // the number in --hud2, lit towards --hud while its value just changed (change_cover)
        number.color = soft_.lerp(ink_, static_cast<float>(change_cover(row, elapsed, still)));
        number.opacity = closing;
        number.fade = true;
        number.delay = delay;
        number.elapsed = elapsed;
        number.still = still;
        row.number.draw(canvas, frame, number);
        place += 1.0;
    }

    // GL.pulse(x, pulse_y, pulse_size, i ? --hud : --hud2): the last pearl, right under the last shown row, no
    // longer on a fixed y (EXT_2 row 11i, Jan 27.11. 18:35)
    canvas.draw_set_transform_matrix(frame);
    // GL.pulse is one open L() line: round ends and round knees, as every open stroke.
    stroke_glyph(canvas, frame, pulse_, ::godot::Vector2(static_cast<float>(x_), static_cast<float>(pulse_y)),
                 pulse_size_, shown_ > 0 ? ink_ : soft_, glyph_line_, 0.0);
    // the pulse spans one size about its centre, as the pearl chain keeps clear of it
    drawn_.push_back(::godot::Rect2(static_cast<float>(x_ - pulse_size_), static_cast<float>(pulse_y - pulse_size_),
                                    static_cast<float>(pulse_size_ + pulse_size_),
                                    static_cast<float>(pulse_size_ + pulse_size_)));
}

void SurvivalBodyRail::stroke_range(UiPen& canvas, const ::godot::Transform2D& frame, double track_y, double from,
                                    double to, const ::godot::Color& color, double width) const {
    // A range of no length is no range: a quantity without a comfort zone or without a bad end draws nothing there.
    if (to <= from) {
        return;
    }
    const double span = track_right_ - bar_left_;
    ::godot::PackedVector2Array range;
    range.push_back(::godot::Vector2(static_cast<float>(bar_left_ + span * from), static_cast<float>(track_y)));
    range.push_back(::godot::Vector2(static_cast<float>(bar_left_ + span * to), static_cast<float>(track_y)));
    svg_polyline_round(canvas, frame, range, color, width);
}

void SurvivalBodyRail::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

void SurvivalBodyRail::chain(std::vector<::godot::Rect2>& lines, std::vector<::godot::Rect2>& beads) const {
    lines.insert(lines.end(), chain_lines_.begin(), chain_lines_.end());
    beads.insert(beads.end(), chain_beads_.begin(), chain_beads_.end());
}

}  // namespace ase::adp::godot
