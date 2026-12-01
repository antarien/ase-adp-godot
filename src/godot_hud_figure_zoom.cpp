/**
 * ASE GODOT ADAPTER - HUD FIGURE ZOOM
 *
 * @file        godot_hud_figure_zoom.cpp
 * @brief       FigureZoom - the rail of cam.zoom, its scale, its knob at the camera's distance and the metres
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.6 (VIVARIUM_PHASE_07_FIGURE_V1, zoomY, zoomAt, drawHud cam.zoom);
 *              godot_hud_figure_zoom.hpp names every measure, colour and word and the port the rail's metres go through.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-11-14
 * @modified    2026-12-01
 * @version     00.00.22.00023 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_figure_zoom.hpp>
#include <ase/adp/godot/godot_hud_figure_zoom_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include <cstdint>
#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/**
 * The rail as one capsule from `from` down to `to`, `width` wide with round ends, as stroke-linecap round draws a
 * vertical line in the mockup; one outline, so its translucent ink never lies twice over itself.
 */
void draw_capsule(UiPen& canvas, const ::godot::Vector2& from, const ::godot::Vector2& to, double width,
                  const ::godot::Color& color) {
    const int32_t steps = static_cast<int32_t>(GODOT_RING_POINTS_PER_TURN) / 2;
    const float reach = static_cast<float>(width) * 0.5f;
    ::godot::PackedVector2Array outline;
    for (int32_t index = 0; index <= steps; ++index) {
        // the near end: from the left over the top to the right
        const float angle = ase::math::PI + ase::math::PI * static_cast<float>(index) / static_cast<float>(steps);
        outline.push_back(from + ::godot::Vector2(ase::math::cos(angle), ase::math::sin(angle)) * reach);
    }
    for (int32_t index = 0; index <= steps; ++index) {
        // the far end: from the right under the foot to the left
        const float angle = ase::math::PI * static_cast<float>(index) / static_cast<float>(steps);
        outline.push_back(to + ::godot::Vector2(ase::math::cos(angle), ase::math::sin(angle)) * reach);
    }
    canvas.draw_colored_polygon(outline, color);
}

}  // namespace

bool FigureZoom::bind(const UiTheme& theme, std::string& failed) {
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_figure_zoom_x", &x_},
             {"hud_figure_zoom_top", &top_},
             {"hud_figure_zoom_length", &length_},
             {"hud_figure_zoom_hit_x", &hit_x_},
             {"hud_figure_zoom_hit_pad", &hit_pad_},
             {"hud_figure_zoom_pinch_min", &pinch_min_},
             {"hud_figure_zoom_min", &min_},
             {"hud_figure_zoom_max", &max_},
             {"hud_figure_zoom_face_share", &face_share_},
             {"hud_figure_zoom_face_distance", &face_distance_},
             {"hud_figure_zoom_line", &line_},
             {"hud_figure_zoom_sign_size", &sign_size_},
             {"hud_figure_zoom_sign_alpha", &sign_alpha_},
             {"hud_figure_zoom_plus_dy", &plus_dy_},
             {"hud_figure_zoom_minus_dy", &minus_dy_},
             {"hud_figure_zoom_knob_radius", &knob_radius_},
             {"hud_figure_zoom_knob_held_radius", &knob_held_radius_},
             {"hud_figure_zoom_knob_alpha", &knob_alpha_},
             {"hud_figure_zoom_label_dx", &label_dx_},
             {"hud_figure_zoom_label_dy", &label_dy_},
             {"hud_figure_zoom_label_size", &label_size_},
             {"hud_figure_zoom_label_alpha", &label_alpha_},
             {"hud_figure_zoom_label_held_alpha", &label_held_alpha_},
             {"hud_figure_zoom_label_digits", &label_digits_},
             {"hud_figure_zoom_name_x", &name_x_},
             {"hud_figure_zoom_name_y", &name_y_},
             {"hud_figure_zoom_name_size", &name_size_},
             {"hud_figure_zoom_pearl_gap", &pearl_gap_},
             {"hud_figure_zoom_label_hold", &label_hold_},
             {"hud_figure_zoom_label_fade", &label_fade_},
             {"hud_figure_zoom_symbol_size", &symbol_size_},
             {"hud_figure_zoom_symbol_dy", &symbol_dy_},
             {"hud_figure_zoom_symbol_line", &symbol_line_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    // a scale whose ends meet, or whose face share is no share, maps no distance to a height
    if (!(length_ > 0.0) || !(min_ > face_distance_) || !(max_ > min_) || !(face_distance_ > 0.0) ||
        !(face_share_ > 0.0) || !(face_share_ < 1.0)) {
        failed = "hud_figure_zoom_min";
        return false;
    }
    // metres that never fade would stand for good after one move (row 17d)
    if (!(label_fade_ > 0.0) || label_hold_ < 0.0) {
        failed = "hud_figure_zoom_label_fade";
        return false;
    }
    // the symbol of the camera zoom (row 17e): the path data of SHA, one unit about its centre
    ::godot::String symbol_text;
    symbol_.clear();
    if (!theme.token_text("hud_figure_zoom_symbol", symbol_text) || symbol_text.is_empty()) {
        failed = "hud_figure_zoom_symbol";
        return false;
    }
    if (!read_svg_path(symbol_text.utf8().get_data(), symbol_, failed)) {
        failed = std::string("hud_figure_zoom_symbol: ") + failed;
        return false;
    }
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{
             {"FIGURE_INK", &ink_}, {"FIGURE_RAIL", &rail_}, {"FIGURE_ZONE_ORBIT_LABEL", &name_ink_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    std::vector<HudRun> runs;
    for (const std::pair<UiTextBlock*, const char*>& slot : std::initializer_list<std::pair<UiTextBlock*, const char*>>{
             {&near_, "figure.zoom.near"}, {&far_, "figure.zoom.far"}, {&name_, "figure.zone.zoom"}}) {
        runs.clear();
        if (!slot.first->bind_data(theme, failed)) {
            return false;
        }
        if (!theme.words(slot.second, runs)) {
            failed = slot.second;
            return false;
        }
        if (!slot.first->set(runs, failed)) {
            return false;
        }
    }
    if (!metres_.bind_data(theme, failed)) {
        return false;
    }
    if (!theme.words("figure.zoom.metres", metres_runs_)) {
        failed = "figure.zoom.metres";
        return false;
    }
    metres_shown_.clear();
    moved_ = false;
    moved_at_ = 0.0;
    return true;
}

double FigureZoom::y_of(double distance) const {
    // zoomY: the lower share logarithmic from max to min, the top share linear from min to the face
    double share = 0.0;
    if (distance >= min_) {
        share = face_share_ + (1.0 - face_share_) *
                                  static_cast<double>(ase::math::log(static_cast<float>(distance / min_))) /
                                  static_cast<double>(ase::math::log(static_cast<float>(max_ / min_)));
    } else {
        share = face_share_ * (distance - face_distance_) / (min_ - face_distance_);
    }
    return top_ + length_ * share;
}

double FigureZoom::distance_at(double y) const {
    // zoomAt: the height held on the rail, then the inverse of zoomY's two pieces
    const double share = ase::math::min(1.0, ase::math::max(0.0, (y - top_) / length_));
    if (share >= face_share_) {
        return min_ * static_cast<double>(ase::math::pow(static_cast<float>(max_ / min_),
                                                         static_cast<float>((share - face_share_) / (1.0 - face_share_))));
    }
    return face_distance_ + (min_ - face_distance_) * share / face_share_;
}

bool FigureZoom::draw(UiPen& canvas, const ::godot::Transform2D& frame, double distance, bool held, bool name_shown,
                      double now, std::string& failed) {
    const float x = static_cast<float>(x_);
    const ::godot::Vector2 near_end(x, static_cast<float>(top_));
    const ::godot::Vector2 far_end(x, static_cast<float>(top_ + length_));
    const double knob_y = y_of(distance);
    const double knob_radius = held ? knob_held_radius_ : knob_radius_;
    drawn_.clear();
    // every word keeps its box as drawn: its run from the anchor over the cap height above the baseline
    const auto keep = [&](UiTextBlock& block, const UiTextPlace& place) {
        const double wide = block.width(canvas, frame, place.size);
        drawn_.push_back(::godot::Rect2(static_cast<float>(place.at.x - wide * place.anchor),
                                        static_cast<float>(place.at.y - place.size), static_cast<float>(wide),
                                        static_cast<float>(place.size)));
    };

    canvas.draw_set_transform_matrix(frame);
    // THE LINE IS A PEARL CHAIN (EXT_2 row 17b, Jan 27.11. 19:29): it ends half a diameter before the knob and begins
    // half a diameter after it, no line runs through the knob, and the gap moves with it
    // draw_capsule closes each piece with a half circle of half the line: the pieces end that much earlier (B1130)
    const FigureZoomPieces pieces =
        figure_zoom_pieces(top_, top_ + length_, knob_y, knob_radius, pearl_gap_, line_ * GODOT_HALF);
    chain_lines_.clear();
    chain_beads_.clear();
    const float cap = static_cast<float>(line_ * GODOT_HALF);
    for (const FigureZoomPiece& piece : {pieces.upper, pieces.lower}) {
        if (piece.to > piece.from) {
            draw_capsule(canvas, ::godot::Vector2(x, static_cast<float>(piece.from)),
                         ::godot::Vector2(x, static_cast<float>(piece.to)), line_, rail_);
            // the capsule's ink: the axis and a half circle of the cap at each end
            chain_lines_.push_back(::godot::Rect2(x - cap, static_cast<float>(piece.from) - cap, cap + cap,
                                                  static_cast<float>(piece.to - piece.from) + cap + cap));
        }
    }
    chain_beads_.push_back(::godot::Rect2(x - static_cast<float>(knob_radius), static_cast<float>(knob_y - knob_radius),
                                          static_cast<float>(knob_radius + knob_radius),
                                          static_cast<float>(knob_radius + knob_radius)));
    ::godot::Color knob = ink_;
    knob.a *= static_cast<float>(knob_alpha_);
    canvas.draw_circle(::godot::Vector2(x, static_cast<float>(knob_y)), static_cast<float>(knob_radius), knob, true);
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    // the capsule and the knob: the rail's breadth is the wider of its line and the knob
    const float reach = static_cast<float>(ase::math::max(line_ * GODOT_HALF, ase::math::max(knob_radius_, knob_held_radius_)));
    drawn_.push_back(::godot::Rect2(x - reach, near_end.y - reach, reach + reach, (far_end.y - near_end.y) + reach + reach));

    UiTextPlace text;
    text.still = true;
    text.color = ink_;
    text.size = sign_size_;
    text.opacity = sign_alpha_;
    text.anchor = GODOT_TEXT_ANCHOR_MIDDLE;
    text.at = near_end + ::godot::Vector2(0.0f, static_cast<float>(plus_dy_));
    near_.draw(canvas, frame, text);
    keep(near_, text);
    text.at = far_end + ::godot::Vector2(0.0f, static_cast<float>(minus_dy_));
    far_.draw(canvas, frame, text);
    keep(far_, text);
    // the two signs together, the last two boxes keep laid: the near one, then the far one
    ends_ = drawn_[drawn_.size() - 2].merge(drawn_.back());

    // the metres beside the knob: set again only when the written distance changed. They stand only while the slider
    // moves, a finger on it or a new distance after the first, and fade 3 to 4 s after it (EXT_2 row 17d, Jan 27.11.
    // 19:29); the first distance after bind is no move.
    const std::string written = hud_decimals(distance, static_cast<int32_t>(label_digits_));
    if (written != metres_shown_) {
        std::vector<HudRun> runs = metres_runs_;
        if (!fill_words(runs, {HudPortValue{"value", written}}, failed) || !metres_.set(runs, failed)) {
            return false;
        }
        if (!metres_shown_.empty()) {
            moved_ = true;
            moved_at_ = now;
        }
        metres_shown_ = written;
    }
    if (held) {
        moved_ = true;
        moved_at_ = now;
    }
    const double shown = moved_ ? figure_zoom_label_share(now - moved_at_, label_hold_, label_fade_) : 0.0;
    if (shown > 0.0) {
        text.size = label_size_;
        text.opacity = (held ? label_held_alpha_ : label_alpha_) * shown;
        text.anchor = GODOT_TEXT_ANCHOR_END;
        text.at = ::godot::Vector2(static_cast<float>(x_ - label_dx_), static_cast<float>(knob_y + label_dy_));
        metres_.draw(canvas, frame, text);
        keep(metres_, text);
    }

    // the symbol of the camera zoom in place of the word cam.zoom (EXT_2 row 17e, Jan 27.11. 18:01): a field of view,
    // no text, centred under the foot in the ink of the signs; the path is scaled about its centre, the stroke stays
    canvas.draw_set_transform_matrix(frame);
    ::godot::Color tone = ink_;
    tone.a *= static_cast<float>(sign_alpha_);
    const ::godot::Vector2 centre(x, static_cast<float>(top_ + length_ + symbol_dy_));
    const float scale = static_cast<float>(symbol_size_);
    for (const UiSvgOutline& outline : symbol_) {
        UiSvgOutline placed;
        placed.closed = outline.closed;
        for (int64_t at = 0; at < outline.points.size(); ++at) {
            placed.points.push_back(centre + outline.points[at] * scale);
        }
        svg_stroke_round(canvas, frame, placed, tone, symbol_line_);
    }
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    drawn_.push_back(::godot::Rect2(centre.x - scale, centre.y - scale, scale + scale, scale + scale));

    // the zone's name is a developer text (EXT_2 R4, row 17e): only in the debug view
    if (!name_shown) {
        return true;
    }
    text.size = name_size_;
    text.color = name_ink_;
    text.opacity = 1.0;
    text.anchor = GODOT_TEXT_ANCHOR_END;  // right-aligned at name_x, also while the metres are faded out
    text.at = ::godot::Vector2(static_cast<float>(name_x_), static_cast<float>(name_y_));
    name_.draw(canvas, frame, text);
    keep(name_, text);
    return true;
}

void FigureZoom::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

void FigureZoom::rest() {
    // the rail was not drawn this frame: the distance it shows next is taken over, never a move of the slider
    metres_shown_.clear();
    moved_ = false;
    drawn_.clear();
    ends_ = ::godot::Rect2();
}

bool FigureZoom::hit(const ::godot::Vector2& point) const {
    const double y = static_cast<double>(point.y);
    return static_cast<double>(point.x) >= hit_x_ && y >= top_ - hit_pad_ && y <= top_ + length_ + hit_pad_;
}

void FigureZoom::chain(std::vector<::godot::Rect2>& lines, std::vector<::godot::Rect2>& beads) const {
    lines.insert(lines.end(), chain_lines_.begin(), chain_lines_.end());
    beads.insert(beads.end(), chain_beads_.begin(), chain_beads_.end());
}

::godot::Rect2 FigureZoom::place() const {
    return ::godot::Rect2(static_cast<float>(hit_x_), static_cast<float>(top_), static_cast<float>((x_ - hit_x_) * 2.0),
                          static_cast<float>(length_));
}

bool FigureZoom::ends_place(::godot::Rect2& out) const {
    if (!ends_.has_area()) {
        return false;
    }
    out = ends_;
    return true;
}

bool FigureZoom::pinch(double from, double spread_from, double spread, double& out) const {
    // pinch: zoomT = clampZ(dist0 * d0 / d), only while the fingers stand further apart than the minimum
    if (!(spread > pinch_min_) || !(spread_from > pinch_min_)) {
        return false;
    }
    out = ase::math::min(max_, ase::math::max(face_distance_, from * spread_from / spread));
    return true;
}

}  // namespace ase::adp::godot
