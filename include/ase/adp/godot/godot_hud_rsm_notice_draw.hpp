#pragma once

/**
 * ASE GODOT ADAPTER - HUD RSM NOTICE LANE
 *
 * @file        godot_hud_rsm_notice_draw.hpp
 * @brief       The lane in the upper third that tells what the learning achieved, one notice at a time
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT package EXT.3, step 6. A layer of its own beside the toast over the hand,
 *              no rebuild of it. RsmNoticeQueue (godot_hud_rsm_notice.hpp) says which notice stands; this part writes
 *              and draws it.
 *
 *              THE WORDS. Every line is a key of texts.hud in all three languages: rsm_notice.<kind> by the kind of
 *              the event (GODOT_RSM_NOTICE_KEY_*), rsm_notice.merged for equal notices of one activity, the activity
 *              as rsm_action.<code>, a duration as rsm_notice.time. The values come in as fillers ({time}, {action},
 *              {count}, {window}, {level}); no word stands in the code. A kind without its word or an activity
 *              without its word refuses the draw with the missing key.
 *              THE PLACE. Centred at hud_rsm_notice_x on the baseline hud_rsm_notice_y, under the top band and above
 *              the focus field, in class tb at hud_rsm_notice_size; a line wider than hud_rsm_notice_max_w shrinks to
 *              fit, never under hud_rsm_notice_min_size.
 *              THE MOTION. In from hud_rsm_notice_rise above over hud_rsm_notice_in_ms with the overshoot
 *              hud_rsm_notice_overshoot, a glow of the domain colour of its activity (hud.bars.<code>.tone) behind the
 *              text that fades over hud_rsm_notice_glow_ms, out upward over hud_rsm_notice_out_ms at the end of its
 *              time. No wobble, no blinking; in the still mode the line stands at its place without glow.
 *              THE REST STATE. Without a notice the lane draws nothing (EXT_2 R1).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-09
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_rsm_notice.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** How the lane stands this frame. */
struct RsmNoticeFrame {
    double now = 0.0;     // the HUD's clock, seconds
    bool held = false;    // a menu is in use (the bag window, a drag, a held grip): no new notice comes
    bool still = false;   // the still mode: every motion at its end
};

/** The lane of learning notices in the upper third. */
class RsmNoticeLane {
public:
    /** Binds the tokens hud_rsm_notice_*, the words, the HUD white and hud.bars of `root`; false with the missing name. */
    bool bind(const UiTheme& theme, const ::godot::Dictionary& root, std::string& failed);

    /** Hands the event rows of the led figure of this frame to the queue. */
    void feed(const std::vector<RsmNoticeEvent>& events) { queue_.feed(events); }

    /**
     * Moves the queue to `now` and draws the notice that stands; false with the missing word in `failed`. A notice
     * that began this frame is written to `began` as its log line, else `began` is left empty.
     */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const RsmNoticeFrame& now, std::string& began,
              std::string& failed);

    /** The box of the notice as last drawn, glow included (mockup units); false while none was drawn. */
    bool place(::godot::Rect2& out) const;

private:
    /** Sets the text of `notice` on the title block; false with the missing key in `failed`. */
    bool write(const RsmNotice& notice, std::string& failed);

    /** The duration `seconds` as texts.hud.rsm_notice.time in `out`; false with the missing key in `failed`. */
    bool duration(double seconds, std::string& out, std::string& failed) const;

    /** The player's word of the action `action` in `out`; false with the missing key in `failed`. */
    bool action_word(uint32_t action, std::string& out, std::string& failed) const;

    const UiTheme* theme_ = nullptr;
    RsmNoticeQueue queue_;              // which notice stands
    double x_ = 0.0;                    // hud_rsm_notice_x: the point of the line its binding stands on
    double anchor_ = 0.0;               // hud_rsm_notice_anchor: share of the line's width left of x (0 start, 0.5 middle)
    double y_ = 0.0;                    // hud_rsm_notice_y: the baseline
    double size_ = 0.0;                 // hud_rsm_notice_size
    double min_size_ = 0.0;             // hud_rsm_notice_min_size
    double max_w_ = 0.0;                // hud_rsm_notice_max_w
    double in_ = 0.0;                   // hud_rsm_notice_in_ms in seconds
    double out_ = 0.0;                  // hud_rsm_notice_out_ms in seconds
    double stands_ = 0.0;               // hud_rsm_notice_ms in seconds
    double rise_ = 0.0;                 // hud_rsm_notice_rise
    double overshoot_ = 0.0;            // hud_rsm_notice_overshoot
    double glow_ = 0.0;                 // hud_rsm_notice_glow
    double glow_time_ = 0.0;            // hud_rsm_notice_glow_ms in seconds
    double pad_x_ = 0.0;                // hud_rsm_notice_glow_pad_x
    double pad_y_ = 0.0;                // hud_rsm_notice_glow_pad_y
    ::godot::Color ink_;                // OVERLAY_INK: the HUD white of the text
    std::vector<uint32_t> tone_codes_;  // the action codes of hud.bars
    std::vector<::godot::Color> tones_; // DOMAIN_<TONE> of each, in the order of tone_codes_
    UiTextBlock title_;                 // class tb
    uint32_t written_ = 0;              // the serial of the notice the title block holds
    ::godot::Color glow_tone_;          // the tone of the notice the title block holds
    ::godot::Rect2 drawn_;              // the box as last drawn, empty while none stood
};

}  // namespace ase::adp::godot
