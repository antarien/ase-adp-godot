/**
 * ASE GODOT ADAPTER - HUD SIGN READING
 *
 * @file        godot_hud_sign_reading.cpp
 * @brief       The reading of the open sign: leader, title, sentence, bar, numbers, case and the offer of its tool
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, block SignMarker, see godot_hud_sign_reading.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0461, N0451, N0457, N0460, carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-28
 * @version     00.00.22.00024 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_sign_reading.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/sign/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool SignReading::bind_sign(const UiTheme& theme, const HudSignSpec& spec, Sign& out, std::string& failed) const {
    const std::string stem = "hud_sign_" + spec.name;
    ::godot::String text;
    if (!theme.token_text(stem + "_tone", text)) {
        failed = stem + "_tone";
        return false;
    }
    const std::string code = text.utf8().get_data();
    if (!theme.tone(code, out.tone)) {
        failed = "DOMAIN_" + code;
        return false;
    }
    if (!theme.token_text(stem + "_bar", text) || text.is_empty()) {
        failed = stem + "_bar";
        return false;
    }
    out.bar = text.utf8().get_data();
    if (out.bar == GODOT_HUD_SIGN_BAR_NONE) {
        out.bar.clear();
    }
    const std::string key = "signs." + spec.name;
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{
             {".title", &out.title}, {".line", &out.line}, {".reading", &out.reading}, {".case", &out.case_words}}) {
        if (!theme.words(key + slot.first, *slot.second)) {
            failed = "texts.hud." + key + slot.first;
            return false;
        }
    }
    // A sign that alerts on a mark names what holds while that mark holds (the mockup's alert form).
    if (!spec.alert_when.empty()) {
        if (!theme.words(key + ".title_full", out.title_full)) {
            failed = "texts.hud." + key + ".title_full";
            return false;
        }
        if (!theme.words(key + ".line_full", out.line_full)) {
            failed = "texts.hud." + key + ".line_full";
            return false;
        }
    }
    return true;
}

bool SignReading::bind_offer(const UiTheme& theme, const HudToolSpec& spec, Offer& out, std::string& failed) const {
    const std::string token = "hud_fan_" + spec.name + "_tone";
    ::godot::String text;
    if (!theme.token_text(token, text)) {
        failed = token;
        return false;
    }
    const std::string code = text.utf8().get_data();
    if (!theme.tone(code, out.tone)) {
        failed = "DOMAIN_" + code;
        return false;
    }
    out.thing = !spec.has.empty();
    out.has = spec.has;
    // Every offer chip draws the tool's activity symbol (MIG_ASE_SKILL_RSM B7): the symbol on the place tool.<name>.
    if (activities_ == nullptr) {
        failed = "hud.sign.activities.unbound";
        return false;
    }
    const std::string place = "tool." + spec.name;
    ::godot::Dictionary symbol;
    if (!activities_->place(place, symbol)) {
        failed = "activity_art.places." + place;
        return false;
    }
    if (!out.drawing.bind(theme, failed) || !out.drawing.set_entry("activity_art.places." + place, symbol, failed)) {
        return false;
    }
    if (out.thing) {
        return word_line(theme, "items." + spec.has + ".name", out.item, failed);
    }
    // A tool without an item names the word its SHA token gives.
    const std::string offer = "hud_fan_" + spec.name + "_offer";
    if (!theme.token_text(offer, text)) {
        failed = offer;
        return false;
    }
    const std::string word = text.utf8().get_data();
    if (!theme.words(word, out.word)) {
        failed = "texts.hud." + word;
        return false;
    }
    return true;
}

bool SignReading::bind(const UiTheme& theme, std::string& failed) {
    theme_ = &theme;
    offer_place_ = UiHexChipPlace{};
    offer_tool_ = UINT32_MAX;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_sign_anchor_gap", &anchor_gap_},
             {"hud_sign_elbow_dy", &elbow_dy_},
             {"hud_sign_column_gap", &column_gap_},
             {"hud_sign_title_dy", &title_dy_},
             {"hud_sign_title_size", &title_size_},
             {"hud_sign_title_delay", &title_delay_},
             {"hud_sign_sentence_dy", &sentence_dy_},
             {"hud_sign_sentence_size", &sentence_size_},
             {"hud_sign_sentence_delay", &sentence_delay_},
             {"hud_sign_line_step", &line_step_},
             {"hud_sign_bar_w", &bar_w_},
             {"hud_sign_bar_h", &bar_h_},
             {"hud_sign_bar_dy", &bar_dy_},
             {"hud_sign_bar_delay", &bar_delay_},
             {"hud_sign_bar_step", &bar_step_},
             {"hud_sign_numbers_size", &numbers_size_},
             {"hud_sign_numbers_delay", &numbers_delay_},
             {"hud_sign_numbers_step", &numbers_step_},
             {"hud_sign_case_size", &case_size_},
             {"hud_sign_case_delay", &case_delay_},
             {"hud_sign_case_step", &case_step_},
             {"hud_sign_offer_dx", &offer_dx_},
             {"hud_sign_offer_dy", &offer_dy_},
             {"hud_sign_offer_thing_radius", &offer_thing_radius_},
             {"hud_sign_offer_glyph_radius", &offer_glyph_radius_},
             {"hud_sign_offer_delay", &offer_delay_},
             {"hud_sign_offer_label_dx", &offer_label_dx_},
             {"hud_sign_offer_label_dy", &offer_label_dy_},
             {"hud_sign_offer_label_size", &offer_label_size_},
             {"hud_sign_offer_label_delay", &offer_label_delay_},
             {"hud_sign_offer_where_dy", &offer_where_dy_},
             {"hud_sign_offer_where_size", &offer_where_size_},
             {"hud_sign_offer_where_delay", &offer_where_delay_},
             {"hud_line", &line_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{{"OVERLAY_INK", &ink_},
                                                                         {"OVERLAY_INK_FAINT", &faint_}}) {
        if (!theme.color(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    for (const std::pair<const char*, std::vector<HudRun>*>& slot :
         std::initializer_list<std::pair<const char*, std::vector<HudRun>*>>{
             {"take", &take_words_}, {"missing", &missing_words_}}) {
        if (!theme.words(slot.first, *slot.second)) {
            failed = std::string("texts.hud.") + slot.first;
            return false;
        }
    }

    const HudContextSpec& spec = theme.spec();
    signs_.clear();
    for (const HudSignSpec& sign : spec.signs) {
        Sign made;
        if (!bind_sign(theme, sign, made, failed)) {
            return false;
        }
        signs_.push_back(made);
    }
    offers_.clear();
    for (const HudToolSpec& tool : spec.tools) {
        Offer made;
        if (!bind_offer(theme, tool, made, failed)) {
            return false;
        }
        offers_.push_back(made);
    }
    if (spec.levels.size() < 3u) {
        failed = "hud.perception.levels";
        return false;
    }
    level_bars_ = spec.levels[1];
    level_numbers_ = spec.levels[2];

    return flag_.bind(theme, failed) && fade_.bind(theme, "hud_anim_fade", failed) && leader_.bind(theme, failed) &&
           chip_.bind(theme, failed) &&
           title_.bind_title(theme, failed) && sentence_.bind_label(theme, failed) &&
           reading_.bind_data(theme, failed) && case_.bind_data(theme, failed) &&
           offer_label_.bind_label(theme, failed) && where_.bind_data(theme, failed);
}

void SignReading::draw_line(UiPen& canvas, const ::godot::Transform2D& frame,
                            const SignReadingFrame& now, UiTextBlock& block, const Column& column, double y,
                            double size, const ::godot::Color& color, double delay) const {
    UiTextPlace place;
    place.at = ::godot::Vector2(static_cast<float>(column.bx), static_cast<float>(y));
    place.size = size;
    place.anchor = column.anchor;
    place.color = color;
    place.opacity = 1.0;
    place.fade = true;
    place.delay = delay;
    place.elapsed = now.opened;
    place.still = now.still;
    block.draw(canvas, frame, place);
}

bool SignReading::draw_bar(UiPen& canvas, const ::godot::Transform2D& frame,
                           const SignReadingFrame& now, const Sign& sign, const Column& column, double yy,
                           std::string& failed) const {
    for (const SignValue& value : *now.values) {
        if (value.name != sign.bar) {
            continue;
        }
        const double shown = fade_.progress(now.opened, bar_delay_, now.still);
        // the bar runs the whole text box and ends at the flag's flush edge (R2.3), never shorter than bar_w_
        const double wide = ::ase::math::max(column.width, bar_w_);
        const double x0 = column.dir > 0.0 ? column.bx : column.bx - wide;
        const double y0 = yy + bar_dy_;
        ::godot::Color track = faint_;
        track.a *= static_cast<float>(shown);
        ::godot::Color fill = sign.tone;
        fill.a *= static_cast<float>(shown);
        canvas.draw_set_transform_matrix(frame);
        canvas.draw_rect(::godot::Rect2(static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(wide),
                                        static_cast<float>(bar_h_)),
                         track, true);
        canvas.draw_rect(::godot::Rect2(static_cast<float>(x0), static_cast<float>(y0),
                                        static_cast<float>(wide * value.share), static_cast<float>(bar_h_)),
                         fill, true);
        canvas.draw_set_transform_matrix(::godot::Transform2D());
        return true;
    }
    failed = "SignReading: no port value " + sign.bar + " for the bar (hud_sign_<id>_bar)";
    return false;
}

void SignReading::draw_numbers(UiPen& canvas, const ::godot::Transform2D& frame, const SignReadingFrame& now,
                               const Column& column, double yy) {
    // The reading measure() filled from the frame's values and broke into rows (godot_hud_sign_reading_measure.cpp).
    draw_rows(canvas, frame, now, reading_rows_, column, yy, numbers_size_, ink_, numbers_delay_);
}

void SignReading::draw_rows(UiPen& canvas, const ::godot::Transform2D& frame, const SignReadingFrame& now,
                            std::vector<UiTextBlock>& rows, const Column& column, double y, double size,
                            const ::godot::Color& color, double delay) const {
    double row_y = y;
    for (UiTextBlock& row : rows) {
        draw_line(canvas, frame, now, row, column, row_y, size, color, delay);
        row_y += line_step_;
    }
}

bool SignReading::draw_offer(UiPen& canvas, const ::godot::Transform2D& frame,
                             const SignReadingFrame& now, const Column& column, double yy, std::string& failed) {
    const uint32_t tool = now.shown.offer;
    if (tool >= offers_.size()) {
        failed = "SignReading: offer " + std::to_string(tool) + " outside hud.tools";
        return false;
    }
    const Offer& offer = offers_[tool];
    if (!chip_.set_thing(std::string(), failed)) {
        return false;
    }
    // HXI(hx, hy, 14 or 13, symbol, tone) for every tool (MIG_ASE_SKILL_RSM B7), fading in after hud_sign_offer_delay.
    UiHexChipPlace place;
    place.centre = ::godot::Vector2(static_cast<float>(column.bx + column.dir * offer_dx_),
                                    static_cast<float>(yy + offer_dy_));
    place.radius = offer.thing ? offer_thing_radius_ : offer_glyph_radius_;
    place.tone = offer.tone;
    place.fade = true;
    place.delay = offer_delay_;
    place.elapsed = now.opened;
    place.still = now.still;
    chip_.draw(canvas, frame, place);
    const UiHexChipPicture picture = chip_.picture(place);
    UiItemSpritePlace symbol;
    symbol.centre = picture.centre;
    symbol.box = picture.box;
    symbol.opacity = picture.opacity;
    offer.drawing.draw(canvas, frame, symbol);
    offer_place_ = place;
    offer_tool_ = tool;

    // Beside it the word measure() set, below it the place of its item where one is named.
    const double label_x = place.centre.x + column.dir * offer_label_dx_;
    const Column label{label_x, column.dir, column.anchor, column.width - column.dir * (label_x - column.bx)};
    const double hy = place.centre.y;
    // A word broken into several rows pushes the place line down by hud_sign_line_step per added row (R2.2).
    draw_rows(canvas, frame, now, offer_rows_, label, hy + offer_label_dy_, offer_label_size_,
              now.shown.offer_got ? offer.tone : faint_, offer_label_delay_);
    if (offer_where(now, offer) == nullptr) {
        return true;
    }
    const double added = line_step_ * static_cast<double>(offer_rows_.empty() ? 0 : offer_rows_.size() - 1);
    draw_rows(canvas, frame, now, where_rows_, label, hy + offer_where_dy_ + added, offer_where_size_, faint_,
              offer_where_delay_);
    return true;
}

bool SignReading::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SignReadingFrame& now,
                       std::string& failed) {
    offer_place_ = UiHexChipPlace{};
    offer_tool_ = UINT32_MAX;
    drawn_ = ::godot::Rect2();
    if (now.shown.sign >= signs_.size()) {
        failed = "SignReading: sign " + std::to_string(now.shown.sign) + " outside hud.signs";
        return false;
    }
    if (now.values == nullptr) {
        failed = "SignReading: no port values handed over";
        return false;
    }
    const Sign& sign = signs_[now.shown.sign];
    const double x = now.centre.x;
    const double y = now.centre.y;
    // THE FLAG OPENS TO THE SIDE WITH MORE ROOM (EXT_2 R2.5), from the disc to the edges of the world region.
    const double dir = flag_.side(x);
    const double elbow_y = y + elbow_dy_;
    // THE BAR RUNS AS FAR AS THE FLAG'S CONTENT (EXT_2 R2.2, R2.6): every line, the bar and the offer chip are set
    // and measured on the face they are drawn with, the farthest plus the inner margin on both sides, held between
    // the least and greatest bar.
    double widest = 0.0;
    if (!measure(canvas, frame, now, sign, widest, failed)) {
        return false;
    }
    const double run = flag_.run(widest);
    // NOR OVER THE TOP EDGE (K10, Jan 09.12. 14:44): the line is squeezed until the cap of the flag's first title row
    // stands under the region's free top edge; it is bounded from above only and never lifted, the flag keeps its
    // size; a broken title grows upwards from the elbow.
    const double title_up = line_step_ * static_cast<double>(title_rows_.empty() ? 0 : title_rows_.size() - 1);
    const double ey = elbow_y + flag_.squeeze(elbow_y + title_dy_ - title_up - title_size_);
    // THE LEADER LINE BENDS AT 45° (R2.1): it leaves the disc hud_sign_anchor_gap out and turns into the bar as far
    // to the side as the bar lies above the disc (UiFlag::bend); the column starts hud_sign_column_gap beyond it.
    const ::godot::Vector2 anchor(static_cast<float>(x + dir * anchor_gap_), static_cast<float>(y - anchor_gap_));
    const double ex = flag_.bend(static_cast<double>(anchor.x), static_cast<double>(anchor.y), ey, dir);
    const double lx = ex + dir * column_gap_;
    // NEVER OVER A REGION EDGE (R2.5, R3): the column moves back towards the disc just far enough that the bar ends
    // inside the world region.
    const double bx = flag_.fit(lx, dir, run);
    // EVERY LINE STARTS AT THE LEFT OF THE TEXT BOX AND EVERY BAR ENDS AT ITS FLUSH EDGE (R2.3), on whichever side
    // the flag opens: the bar from bx towards dir, inset by hud_flag_pad on both sides.
    double left = 0.0;
    double edge = 0.0;
    flag_.box(bx, dir, run, left, edge);
    const Column column{left, 1.0, GODOT_TEXT_ANCHOR_START, edge - left};
    // the flag's text box as drawn() hands it out: the same top squeeze() kept under the free top edge, down to depth()
    const double top = ey + title_dy_ - title_up - title_size_;
    drawn_ = ::godot::Rect2(static_cast<float>(::ase::math::min(left, edge)), static_cast<float>(top),
                            static_cast<float>(::ase::math::abs(edge - left)),
                            static_cast<float>(ey + depth(now, sign) - top));
    // The leader line and the bar to the flush edge (UiFlag::leader), drawn with hud_anim_draw from the opening on.
    const ::godot::PackedVector2Array leader = flag_.leader(anchor, ey, dir, bx + dir * run);
    canvas.draw_set_transform_matrix(frame);
    leader_.draw(canvas, leader, sign.tone, line_, leader_.drawn(now.opened, 0.0, now.still));
    canvas.draw_set_transform_matrix(::godot::Transform2D());

    // A title broken into several lines grows upwards, so its last line keeps the place above the elbow; every
    // other broken line pushes the lines below it down by one step per added line (R2.2).
    draw_rows(canvas, frame, now, title_rows_, column, ey + title_dy_ - title_up, title_size_, sign.tone,
              title_delay_);
    double yy = ey + sentence_dy_;
    draw_rows(canvas, frame, now, sentence_rows_, column, yy, sentence_size_, ink_, sentence_delay_);
    yy += line_step_ * static_cast<double>(sentence_rows_.size());

    if (now.level >= level_bars_ && !sign.bar.empty()) {
        if (!draw_bar(canvas, frame, now, sign, column, yy, failed)) {
            return false;
        }
        yy += bar_step_;
    }
    if (now.level >= level_numbers_) {
        draw_numbers(canvas, frame, now, column, yy);
        yy += numbers_step_ + line_step_ * static_cast<double>(reading_rows_.empty() ? 0 : reading_rows_.size() - 1);
    }
    // The case line is developer text (EXT_2 R4): it stands only while the debug switch is on.
    if (now.debug_on && now.level >= level_numbers_) {
        draw_rows(canvas, frame, now, case_rows_, column, yy, case_size_, faint_, case_delay_);
        yy += case_step_ + line_step_ * static_cast<double>(case_rows_.empty() ? 0 : case_rows_.size() - 1);
    }
    if (now.shown.offer == UINT32_MAX) {
        return true;
    }
    return draw_offer(canvas, frame, now, column, yy, failed);
}

bool SignReading::hit(const ::godot::Vector2& point, uint32_t& tool) const {
    if (offer_tool_ == UINT32_MAX || offer_place_.radius <= 0.0 || !chip_.hit(offer_place_, point)) {
        return false;
    }
    tool = offer_tool_;
    return true;
}

}  // namespace ase::adp::godot
