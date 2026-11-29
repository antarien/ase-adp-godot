/**
 * ASE GODOT ADAPTER - HUD SIGN READING, THE MEASURE OF ITS FLAG
 *
 * @file        godot_hud_sign_reading_measure.cpp
 * @brief       SignReading::measure and offer_where: every line of the open sign set for the frame and how far the
 *              flag's content reaches from its column, the length its bar runs to
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A rule R2.2: the bar of a flag is as long as the widest
 *              measured text or content of the flag plus the inner margin on both sides. The sign flag draws title,
 *              sentence, the bar of its value, the reading, the case line of the debug view, and the offer chip with
 *              its word and the place of its item; measure() sets each of them before the leader is drawn and hands
 *              the farthest reach to UiFlag::run (godot_hud_ui_flag.cpp), so the bar ends beyond every line. Title,
 *              sentence, reading and case line are broken by UiFlag::wrap into rows no wider than the greatest bar
 *              (UiFlag::rows), and SignReading::draw sets the rows below each other.
 *              SignReading::draw (godot_hud_sign_reading.cpp) draws what this unit set.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0461, N0451, N0457, N0460, carrier N0448
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_sign_reading.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>

#include <ase/math/math.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

bool SignReading::measure(UiPen& canvas, const ::godot::Transform2D& frame, const SignReadingFrame& now,
                          const Sign& sign, double& widest, std::string& failed) {
    // Title and sentence, each broken into rows no wider than the greatest bar (R2.2, UiFlag::rows).
    const bool full = now.shown.alert && !sign.title_full.empty();
    widest = 0.0;
    if (!flag_.rows(canvas, frame, title_, full ? sign.title_full : sign.title, title_size_, 0.0, title_rows_,
                    widest, failed) ||
        !flag_.rows(canvas, frame, sentence_, full ? sign.line_full : sign.line, sentence_size_, 0.0,
                    sentence_rows_, widest, failed)) {
        return false;
    }
    if (now.level >= level_bars_ && !sign.bar.empty()) {
        widest = ::ase::math::max(widest, bar_w_);
    }
    if (now.level >= level_numbers_) {
        // Every placeholder of the reading from the frame's values (the mockup's r3 template over S).
        std::vector<HudPortValue> filled;
        for (const SignValue& value : *now.values) {
            filled.push_back(HudPortValue{value.name, value.text});
        }
        std::vector<HudRun> runs = sign.reading;
        if (!fill_words(runs, filled, failed) ||
            !flag_.rows(canvas, frame, reading_, runs, numbers_size_, 0.0, reading_rows_, widest, failed)) {
            return false;
        }
    }
    // The case line is developer text (EXT_2 R4): it stands only while the debug switch is on.
    if (now.debug_on && now.level >= level_numbers_) {
        if (!flag_.rows(canvas, frame, case_, sign.case_words, case_size_, 0.0, case_rows_, widest, failed)) {
            return false;
        }
    }
    if (now.shown.offer == UINT32_MAX) {
        return true;
    }
    const uint32_t tool = now.shown.offer;
    if (tool >= offers_.size()) {
        failed = "SignReading: offer " + std::to_string(tool) + " outside hud.tools";
        return false;
    }
    const Offer& offer = offers_[tool];
    // Beside the chip: TAKE {item}, {item} MISSING, or the word of a tool without an item.
    std::vector<HudRun> runs = offer.word;
    if (offer.thing) {
        runs = now.shown.offer_got ? take_words_ : missing_words_;
        if (!fill_words(runs, {HudPortValue{"item", offer.item}}, failed)) {
            return false;
        }
    }
    // The chip's centre stands offer_dx_ out from the column, its word offer_label_dx_ beyond the centre: word and
    // place line break into rows no wider than the bar leaves beside the chip (R2.2, UiFlag::rows from word_from).
    const double word_from = offer_dx_ + offer_label_dx_;
    widest = ::ase::math::max(widest, offer_dx_ + (offer.thing ? offer_thing_radius_ : offer_glyph_radius_));
    if (!flag_.rows(canvas, frame, offer_label_, runs, offer_label_size_, word_from, offer_rows_, widest, failed)) {
        return false;
    }
    const char* word = offer_where(now, offer);
    if (word == nullptr) {
        return true;
    }
    std::vector<HudRun> where;
    if (!theme_->words(word, where)) {
        failed = std::string("texts.hud.") + word;
        return false;
    }
    return flag_.rows(canvas, frame, where_, where, offer_where_size_, word_from, where_rows_, widest, failed);
}

const char* SignReading::offer_where(const SignReadingFrame& now, const Offer& offer) const {
    // From levels[2] on, where the item in possession lies: where(findIt(item)), the frame's place of its first
    // carried piece; an item no place is named for shows no line, as where() of no thing is empty.
    if (now.level < level_numbers_ || !offer.thing || !now.shown.offer_got || now.places == nullptr) {
        return nullptr;
    }
    for (const SignPlace& place_of : *now.places) {
        if (place_of.item == offer.has) {
            return place_of.where;
        }
    }
    return nullptr;
}

double SignReading::depth(const SignReadingFrame& now, const Sign& sign) const {
    const auto added = [this](const std::vector<UiTextBlock>& rows) {
        return line_step_ * static_cast<double>(rows.empty() ? 0 : rows.size() - 1);
    };
    double yy = sentence_dy_ + line_step_ * static_cast<double>(sentence_rows_.size());
    if (now.level >= level_bars_ && !sign.bar.empty()) {
        yy += bar_step_;
    }
    if (now.level >= level_numbers_) {
        yy += numbers_step_ + added(reading_rows_);
    }
    if (now.debug_on && now.level >= level_numbers_) {
        yy += case_step_ + added(case_rows_);
    }
    if (now.shown.offer >= offers_.size()) {
        return yy;
    }
    const Offer& offer = offers_[now.shown.offer];
    const double hy = yy + offer_dy_;
    double low = ::ase::math::max(hy + (offer.thing ? offer_thing_radius_ : offer_glyph_radius_),
                                  hy + offer_label_dy_ + added(offer_rows_));
    if (offer_where(now, offer) != nullptr) {
        low = ::ase::math::max(low, hy + offer_where_dy_ + added(offer_rows_) + added(where_rows_));
    }
    return ::ase::math::max(low, yy);
}

}  // namespace ase::adp::godot
