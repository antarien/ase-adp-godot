/**
 * ASE GODOT ADAPTER - HUD ARC READOUT
 *
 * @file        godot_hud_arc_readout.cpp
 * @brief       ArcReadout: the SURA date and the next event with its deadline, see godot_hud_arc_readout.hpp
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6, mockup #arcDate and #arcNext; the lines keyed by
 *              their data and readied ahead of their show (PLAN_ASE_TICK T.7 point 5), see godot_hud_arc_readout.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.27.00031 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_arc_readout.hpp>
#include <ase/adp/godot/godot_host_record.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_raster.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/math/math.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/** A part of the SURA number: a whole count. */
std::string part(double value) {
    return hud_whole(static_cast<int64_t>(value));
}

/** The depth of a fan arm `steps` steps from the right under the top of the fan: `drop` per step, and every step
 *  under the topmost arm `lead` deeper on top, so HOR, TUM, LUN and VEC stand at one and the same distance
 *  `drop + lead` apart (EXT_2 row 3a, 29.11.). */
double arm_depth(double steps, double drop, double lead) {
    return steps * drop + (steps - 1.0) * lead;
}

}  // namespace

bool ArcReadout::bind(const UiTheme& theme, const ArcSign& sign, std::string& failed) {
    theme_ = &theme;
    sign_ = &sign;
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_arc_readout_x", &x_},
             {"hud_arc_date_y", &date_y_},
             {"hud_arc_date_size", &date_size_},
             {"hud_arc_next_y", &next_y_},
             {"hud_arc_next_size", &next_size_},
             {"hud_arc_next_decimals", &decimals_},
             {"hud_arc_fan_gap", &fan_gap_},
             {"hud_arc_fan_drop", &fan_drop_},
             {"hud_arc_fan_lead", &fan_lead_},
             {"hud_arc_fan_run", &fan_run_},
             {"hud_arc_fan_column", &fan_column_},
             {"hud_arc_fan_word_gap", &fan_word_gap_},
             {"hud_arc_fan_line", &fan_line_},
             {"hud_arc_fan_hold", &fan_hold_},
             {"hud_arc_fan_fade", &fan_fade_},
             {"hud_arc_label_central", &central_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    if (!theme.color("OVERLAY_INK", ink_) || !theme.color("OVERLAY_INK_SOFT", soft_) ||
        !theme.words("arc.next", next_runs_) || !theme.words("arc.next_days", next_days_runs_)) {
        failed = "OVERLAY_INK, OVERLAY_INK_SOFT, texts.hud.arc.next, texts.hud.arc.next_days";
        return false;
    }
    const char* const arms[GODOT_ARC_FAN_ARMS] = {"arc.fan.vec", "arc.fan.lun", "arc.fan.tum", "arc.fan.hor"};
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        std::vector<HudRun> word;
        if (!theme.words(arms[arm], word) || !fan_words_[arm].bind_label(theme, failed) ||
            !fan_words_[arm].set(word, failed)) {
            failed = failed.empty() ? std::string("texts.hud.") + arms[arm] : failed;
            return false;
        }
    }
    numbers_.clear();
    fan_laid_ = false;
    lit_ = false;
    if (!measure_.bind_data(theme, failed)) {
        return false;
    }
    period_words_.clear();
    for (int32_t code = GODOT_PERIOD_FIRST; code <= GODOT_PERIOD_LAST; ++code) {
        std::vector<HudRun> word;
        const std::string key = "arc.period.full." + std::to_string(code);
        if (!theme.words(key, word)) {
            failed = "texts.hud." + key;
            return false;
        }
        period_words_.push_back(word);
    }
    date_line_.clear();
    next_line_.clear();
    date_keyed_ = false;
    next_keyed_ = false;
    build_ = HudBuild();
    return date_.bind_data(theme, failed) && next_.bind_label(theme, failed);
}

bool ArcReadout::set_date(const SkyArcFrame& now, std::string& failed) {
    // THE DATE IS SET ONLY FROM CHANGED DATA (T.7 point 5): the key of the period and the six numbers of the record;
    // a frame that keeps it formats no part and sets nothing
    uint64_t key = 0u;
    for (const double value : {now.period, now.year, now.epoch, now.cycle, now.month, now.month_day, now.hour}) {
        key = hud_build_real(key, value);
    }
    if (date_keyed_ && key == date_key_) {
        return true;
    }
    const double code = now.period - static_cast<double>(GODOT_PERIOD_FIRST);
    if (!whole(code) || static_cast<size_t>(code) >= period_words_.size()) {
        failed = "ArcReadout: the day period " + hud_shortest(now.period) + " lies outside GODOT_PERIOD_*";
        return false;
    }
    std::string name;
    if (!word_text(period_words_[static_cast<size_t>(code)], name, failed)) {
        return false;
    }
    // VECTUM.AETRIX.CYCLUM.LUNBREX.TUMBRAE.HORAX of the date record; the fan names the parts GODOT_ARC_FAN_*.
    const std::string parts[GODOT_ARC_SURA_PARTS] = {part(now.year),  part(now.epoch),     part(now.cycle),
                                                     part(now.month), part(now.month_day), part(now.hour)};
    const uint32_t named[GODOT_ARC_FAN_ARMS] = {GODOT_ARC_FAN_VEC, GODOT_ARC_FAN_LUN, GODOT_ARC_FAN_TUM,
                                                GODOT_ARC_FAN_HOR};
    std::string before[GODOT_ARC_SURA_PARTS];
    std::string numbers;
    for (uint32_t index = 0u; index < GODOT_ARC_SURA_PARTS; ++index) {
        if (index > 0u) {
            numbers += GODOT_ARC_SURA_PART_GAP;
        }
        before[index] = numbers;
        numbers += parts[index];
    }
    const std::string head = name + GODOT_ARC_SURA_GAP;
    const std::string line = head + numbers;
    if (line == date_line_) {
        date_key_ = key;  // new numbers that write the same line, as an hour within the same whole HORAX
        date_keyed_ = true;
        return true;
    }
    if (numbers != numbers_) {
        changed_ = !numbers_.empty();  // the first date is no change
        numbers_ = numbers;
    }
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        fan_before_[arm] = head + before[named[arm]];
        fan_through_[arm] = fan_before_[arm] + parts[named[arm]];
    }
    fan_laid_ = false;
    date_line_ = line;
    if (!date_.set(line, failed)) {
        return false;
    }
    date_key_ = key;
    date_keyed_ = true;
    return true;
}

bool ArcReadout::set_next(const SkyArcFrame& now, std::string& line, std::string& failed) {
    // THE NEXT LINE IS SET ONLY FROM CHANGED DATA (T.7 point 5): the key of kind, body, days and hours; a frame that
    // keeps it looks up no word and fills no line
    uint64_t key = hud_build_text(0u, now.next_kind);
    for (const double value : {now.next_body, now.next_in_d, now.next_in_h}) {
        key = hud_build_real(key, value);
    }
    if (next_keyed_ && key == next_key_) {
        line = next_line_;
        return true;
    }
    line.clear();
    if (now.next_kind.empty()) {
        next_line_.clear();
        next_key_ = key;
        next_keyed_ = true;
        return true;
    }
    std::vector<HudRun> word;
    std::string name;
    if (!sign_->word_of(now.next_kind, now.next_body, word, failed) || !word_text(word, name, failed) ||
        !sign_->tone_of(now.next_kind, now.next_body, next_tone_, failed)) {
        return false;
    }
    // From one whole TUMBRAE on the owner's day count names the deadline, below it the hours; the adapter
    // only picks the line, it never turns hours into days (mockup arcNext: dh < 30 HOR, else TUM).
    const bool days = now.next_in_d > 0.0;
    std::vector<HudRun> runs = days ? next_days_runs_ : next_runs_;
    const HudPortValue amount = days ? HudPortValue{"n", hud_shortest(now.next_in_d)}
                                     : HudPortValue{"h", hud_decimals(now.next_in_h, static_cast<int32_t>(decimals_))};
    if (!fill_words(runs, {HudPortValue{"word", name}, amount}, failed) || !word_text(runs, line, failed)) {
        return false;
    }
    if (line != next_line_) {
        next_line_ = line;
        if (!next_.set(runs, failed)) {
            return false;
        }
    }
    next_key_ = key;
    next_keyed_ = true;
    return true;
}

void ArcReadout::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // THE READOUT READIES BEFORE IT SHOWS AND AGAIN ONLY FOR CHANGED LINES (T.7 point 5): the window run 1130ze built
    // the arc's text in its first frame, 186.3 ms. As HandSlot::ready does for the hand, the faces of both lines are
    // warmed at their rasters a slice of the frame's budget a frame (UiTextBlock::warm: the digits and the theme's
    // alphabet), so a date of new numbers finds its glyphs rastered; the lines as set and the fan words are readied
    // whole (UiTextBlock::ready). The key names the lines and their rasters; while it stands readied, nothing runs.
    const ::godot::Transform2D device = canvas.screen() * frame;
    uint64_t key = hud_build_text(hud_build_text(0u, date_line_), next_line_);
    key = hud_build_number(hud_build_number(key, hud_raster(device, date_size_)), hud_raster(device, next_size_));
    if (!hud_build_open(build_, key)) {
        return;
    }
    const int64_t before = budget;
    date_.warm(canvas, frame, date_size_, budget);
    next_.warm(canvas, frame, next_size_, budget);
    bool lines = date_.ready(canvas, frame, date_size_, budget);
    lines = next_.ready(canvas, frame, next_size_, budget) && lines;
    for (UiTextBlock& word : fan_words_) {
        lines = word.ready(canvas, frame, next_size_, budget) && lines;
    }
    hud_build_spend(build_, before - budget);
    // a warm that still had budget after it ended its pass: the faces stand warm at both rasters
    hud_build_close(build_, lines && budget > 0);
}

bool ArcReadout::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now,
                      std::vector<std::string>& flank, std::string& failed) {
    drawn_.clear();
    fan_shown_ = false;
    std::string changed;
    const std::string before = next_line_;
    const std::string date_before = date_line_;
    if (!set_date(now, failed) || !set_next(now, changed, failed)) {
        return false;
    }
    if (date_line_ != date_before) {
        flank.push_back(std::string(GODOT_ARC_LINE_DATE) + " period=" + hud_shortest(now.period) + " year=" +
                        hud_shortest(now.year) + " epoch=" + hud_shortest(now.epoch) + " cycle=" + hud_shortest(now.cycle) +
                        " month=" + hud_shortest(now.month) + " day=" + hud_shortest(now.month_day) + " hour=" +
                        hud_shortest(now.hour) + " text=" + date_line_);
    }
    if (next_line_ != before) {
        flank.push_back(std::string(GODOT_ARC_LINE_NEXT) + " kind=" + now.next_kind + " body=" + hud_shortest(now.next_body) +
                        " in_h=" + hud_decimals(now.next_in_h, static_cast<int32_t>(decimals_)) +
                        " in_d=" + hud_shortest(now.next_in_d));
    }
    UiTextPlace date;
    date.at = ::godot::Vector2(static_cast<float>(x_), static_cast<float>(date_y_));
    date.size = date_size_;
    date.anchor = GODOT_TEXT_ANCHOR_START;
    date.color = ink_;
    date.opacity = 1.0;
    date.elapsed = now.elapsed;
    date.still = now.still;
    date_.draw(canvas, frame, date);
    keep_word(canvas, frame, date_, date);
    date_box_ = drawn_.back();
    if (!next_line_.empty()) {
        UiTextPlace next = date;
        next.at = ::godot::Vector2(static_cast<float>(x_), static_cast<float>(next_y_));
        next.size = next_size_;
        next.color = next_tone_;
        next_.draw(canvas, frame, next);
        keep_word(canvas, frame, next_, next);
    }
    // THE FAN IS LAID ONLY WHERE IT CAN LIGHT (B1754): a changed number, a finger on the screen or a fan still shown;
    // the first frame after the start screen shapes no fan middles while nothing lights it
    const bool may_light = changed_ || now.finger_down || fan_opacity(now) > 0.0;
    if (!fan_laid_ && may_light && !lay_fan(canvas, frame, failed)) {
        return false;
    }
    light_fan(now, flank);
    const double opacity = fan_opacity(now);
    fan_from_ = static_cast<uint32_t>(drawn_.size());
    fan_shown_ = opacity > 0.0;
    if (fan_shown_) {
        draw_fan(canvas, frame, now, opacity);
    }
    return true;
}

bool ArcReadout::lay_fan(UiPen& canvas, const ::godot::Transform2D& frame, std::string& failed) {
    // The middle of each named number: halfway between the width of the line up to it and through it.
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        if (!measure_.set(fan_before_[arm], failed)) {
            return false;
        }
        const double start = measure_.width(canvas, frame, date_size_);
        if (!measure_.set(fan_through_[arm], failed)) {
            return false;
        }
        const double end = measure_.width(canvas, frame, date_size_);
        fan_mid_[arm] = x_ + (start + end) * 0.5;
    }
    date_w_ = date_.width(canvas, frame, date_size_);
    fan_laid_ = true;
    return true;
}

void ArcReadout::light_fan(const SkyArcFrame& now, std::vector<std::string>& flank) {
    const bool over = now.finger_down && now.finger_x >= x_ && now.finger_x <= x_ + date_w_ &&
                      now.finger_y >= date_y_ - date_size_ && now.finger_y <= date_y_ + fan_gap_;
    if (!changed_ && !over) {
        return;
    }
    if (fan_opacity(now) <= 0.0) {
        flank.push_back(std::string(GODOT_ARC_LINE_FAN) + " by=" + (changed_ ? "change" : "finger") +
                        " text=" + date_line_);
    }
    fan_by_ = changed_ ? "change" : "finger";
    changed_ = false;
    lit_ = true;
    lit_at_ = now.elapsed;
}

double ArcReadout::fan_opacity(const SkyArcFrame& now) const {
    if (!lit_) {
        return 0.0;
    }
    const double age = now.elapsed - lit_at_;
    if (age < fan_hold_) {
        return 1.0;
    }
    if (now.still || !(fan_fade_ > 0.0) || age >= fan_hold_ + fan_fade_) {
        return 0.0;
    }
    return 1.0 - (age - fan_hold_) / fan_fade_;
}

void ArcReadout::draw_fan(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now, double opacity) {
    // The leftmost arm runs deepest; each step runs fan_run_ to the right and fan_drop_ down, steeper than 45 degrees,
    // and the level runs end in one column right of the rightmost knee (EXT_2 row 3a, 29.11.: clear of the ACD word)
    const double top = date_y_ + fan_gap_;
    // AN ARM NEVER CROSSES THE NEXT LINE (AW-EXT2 5, R1, F1327): the next event stands under the date from x_ on; an
    // arm whose number stands above it runs level under the date's baseline until fan_word_gap_ past the line's end,
    // then slants, and the arm right of it slants no earlier than one run further, so no two arms cross
    double clear = x_;
    if (!next_line_.empty()) {
        clear = x_ + next_.width(canvas, frame, next_size_) + fan_word_gap_;
    }
    double slant[GODOT_ARC_FAN_ARMS] = {};
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        slant[arm] = ase::math::max(fan_mid_[arm], clear);
        if (arm > 0u && slant[arm] > fan_mid_[arm]) {
            slant[arm] = ase::math::max(slant[arm], slant[arm - 1u] + fan_run_);
        }
    }
    double column = slant[0] + static_cast<double>(GODOT_ARC_FAN_ARMS) * fan_run_;
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        const double steps = static_cast<double>(GODOT_ARC_FAN_ARMS - arm);
        column = ase::math::max(column, slant[arm] + steps * fan_run_);
    }
    column += fan_column_;
    ::godot::Color line = soft_;
    line.a = static_cast<float>(line.a * opacity);
    canvas.draw_set_transform_matrix(frame);
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        const double steps = static_cast<double>(GODOT_ARC_FAN_ARMS - arm);
        const double depth = arm_depth(steps, fan_drop_, fan_lead_);
        const ::godot::Vector2 start(static_cast<float>(fan_mid_[arm]), static_cast<float>(top));
        const ::godot::Vector2 bend(static_cast<float>(slant[arm]), static_cast<float>(top));
        const ::godot::Vector2 knee(static_cast<float>(slant[arm] + steps * fan_run_),
                                    static_cast<float>(top + depth));
        const ::godot::Vector2 end(static_cast<float>(column), static_cast<float>(top + depth));
        if (slant[arm] > fan_mid_[arm]) {
            canvas.draw_line(start, bend, line, static_cast<float>(fan_line_), true);
        }
        canvas.draw_line(bend, knee, line, static_cast<float>(fan_line_), true);
        canvas.draw_line(knee, end, line, static_cast<float>(fan_line_), true);
        drawn_.push_back(::godot::Rect2(start, ::godot::Vector2()).expand(bend).expand(knee).expand(end).grow(
            static_cast<float>(fan_line_ * GODOT_HALF)));
    }
    for (uint32_t arm = 0u; arm < GODOT_ARC_FAN_ARMS; ++arm) {
        const double depth = arm_depth(static_cast<double>(GODOT_ARC_FAN_ARMS - arm), fan_drop_, fan_lead_);
        UiTextPlace word;
        word.at = ::godot::Vector2(static_cast<float>(column + fan_word_gap_),
                                   static_cast<float>(top + depth + central_ * next_size_));
        word.size = next_size_;
        word.anchor = GODOT_TEXT_ANCHOR_START;
        word.color = ink_;
        word.opacity = opacity;
        word.elapsed = now.elapsed;
        word.still = now.still;
        fan_words_[arm].draw(canvas, frame, word);
        keep_word(canvas, frame, fan_words_[arm], word);
    }
}

void ArcReadout::keep_word(const UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                           const UiTextPlace& place) {
    const double wide = block.width(canvas, frame, place.size);
    drawn_.push_back(::godot::Rect2(static_cast<float>(place.at.x - wide * place.anchor),
                                    static_cast<float>(place.at.y - place.size), static_cast<float>(wide),
                                    static_cast<float>(place.size)));
}

void ArcReadout::places(std::vector<::godot::Rect2>& out) const {
    for (const ::godot::Rect2& part : drawn_) {
        if (part.has_area()) {
            out.push_back(part);
        }
    }
}

bool ArcReadout::fan_place(::godot::Rect2& date, ::godot::Rect2& fan, std::string& by) const {
    date = date_box_;
    if (!fan_shown_ || fan_from_ >= drawn_.size()) {
        return false;
    }
    fan = drawn_[fan_from_];
    for (uint32_t part = fan_from_ + 1u; part < drawn_.size(); ++part) {
        fan = fan.merge(drawn_[part]);
    }
    by = fan_by_;
    return true;
}

}  // namespace ase::adp::godot
