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
 *              the farthest reach to flag_run (godot_hud_flag_pure.cpp), so the bar ends beyond every line.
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
    const bool full = now.shown.alert && !sign.title_full.empty();
    if (!title_.set(full ? sign.title_full : sign.title, failed) ||
        !sentence_.set(full ? sign.line_full : sign.line, failed)) {
        return false;
    }
    widest = ::ase::math::max(title_.width(canvas, frame, title_size_), sentence_.width(canvas, frame, sentence_size_));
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
        if (!fill_words(runs, filled, failed) || !reading_.set(runs, failed)) {
            return false;
        }
        widest = ::ase::math::max(widest, reading_.width(canvas, frame, numbers_size_));
    }
    // The case line is developer text (EXT_2 R4): it stands only while the debug switch is on.
    if (now.debug_on && now.level >= level_numbers_) {
        if (!case_.set(sign.case_words, failed)) {
            return false;
        }
        widest = ::ase::math::max(widest, case_.width(canvas, frame, case_size_));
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
    if (!offer_label_.set(runs, failed)) {
        return false;
    }
    // The chip's centre stands offer_dx_ out from the column, its word offer_label_dx_ beyond the centre.
    const double word_from = offer_dx_ + offer_label_dx_;
    widest = ::ase::math::max(widest, offer_dx_ + (offer.thing ? offer_thing_radius_ : offer_glyph_radius_));
    widest = ::ase::math::max(widest, word_from + offer_label_.width(canvas, frame, offer_label_size_));
    const char* word = offer_where(now, offer);
    if (word == nullptr) {
        return true;
    }
    std::vector<HudRun> where;
    if (!theme_->words(word, where)) {
        failed = std::string("texts.hud.") + word;
        return false;
    }
    if (!where_.set(where, failed)) {
        return false;
    }
    widest = ::ase::math::max(widest, word_from + where_.width(canvas, frame, offer_where_size_));
    return true;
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

}  // namespace ase::adp::godot
