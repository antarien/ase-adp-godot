#pragma once

/**
 * ASE GODOT ADAPTER - HUD ARC READOUT
 *
 * @file        godot_hud_arc_readout.hpp
 * @brief       ArcReadout: the SURA date and the next event with its deadline, the two lines under the needle
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6, elements A16 and A17 of the mockup (#arcDate and
 *              #arcNext). Both stand at x hud_arc_readout_x, left aligned.
 *
 *              THE DATE at y hud_arc_date_y, size hud_arc_date_size, in the data face and OVERLAY_INK: the full name of
 *              the day period (texts.hud.arc.period.full.<code>, ASOMBRIS to NOXUMBRAE, ARCH_ASE_CALENDAR 2.9), then
 *              VECTUM.AETRIX.CYCLUM.LUNBREX.TUMBRAE.HORAX of the date record of ase-calendar, each a whole number.
 *
 *              THE NEXT EVENT at y hud_arc_next_y, size hud_arc_next_size, in the class t and the tone of the event's
 *              kind: its word (ArcSign::word_of) set into texts.hud.arc.next with the hours the owner computed to it
 *              (next_in_h, hud_arc_next_decimals places), or, from one whole TUMBRAE on, into texts.hud.arc.next_days
 *              with the whole days the owner computed to it (next_in_d, CAL_ARC_NEXT_IN_D). While no event is named
 *              (the code evnt_none, the frame holds no kind) the line stays empty. Turning hours into days is the
 *              clock logic of ase-calendar; the adapter only picks the line by the owner's day count.
 *
 *              THE MINI FAN (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 3a) names four numbers of the date: VEC under
 *              VECTUM, LUN under LUNBREX, TUM under TUMBRAE and HOR under HORAX (texts.hud.arc.fan.*), the parts the
 *              frame's year, month, month_day and hour carry from ase-calendar's date record. Each arm starts
 *              hud_arc_fan_gap under the middle of its number and runs down to the right, the leftmost deepest: each
 *              step hud_arc_fan_drop deeper and hud_arc_fan_run further right than the arm right of it, steeper than
 *              45 degrees so the knees stay under the date, and no arm crosses another; every arm under the
 *              topmost one (HOR) lies hud_arc_fan_lead deeper per step on top, so HOR, TUM, LUN and VEC stand one equal
 *              distance apart; VEC starts under the last 0 of 0.0.0 (CYCLUM), and an arm whose number stands above the
 *              next line runs level under the date until hud_arc_fan_word_gap past that line's end before it slants, so
 *              no arm crosses it (AW-EXT2 5, F1327); then level to a common end
 *              hud_arc_fan_column right of the rightmost knee, clear of the ACD word of the lower skill ring, where its
 *              word stands hud_arc_fan_word_gap after it, in the class t and the size of the next line (row 3b, the
 *              smallest face). Lines in OVERLAY_INK_SOFT at hud_arc_fan_line, words in OVERLAY_INK. The fan lights up
 *              when a number of the date changes and while a finger stands over the date, stays lit hud_arc_fan_hold
 *              seconds after, then fades out over hud_arc_fan_fade; in the still mode it goes out at once. The middle
 *              of each number is measured on the face once per changed date line.
 *
 *              THE FLANK. `debug arc next kind= body= in_h= in_d=` is written on every change of the shown line,
 *              `debug arc fan by=` each time the unlit fan lights up.
 *
 *              BUILT ONLY ANEW WHAT CHANGED (PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012). Each line
 *              keeps the text it was set to under the key of the data it was set from: the date under the period and
 *              the six numbers of the date record, the next line under the kind, body, days and hours of the event;
 *              a frame whose data keep their key sets nothing, and the fan's middles are measured anew only for a
 *              changed date line. ready() readies the glyphs of the face of both lines at their rasters, the lines
 *              as set and the four fan words, a slice of the frame's one budget, before the readout first shows and
 *              while it shows; it builds only while the key of its lines and rasters differs from the key it last
 *              readied whole (hud_build_open, godot_hud_build_pure.hpp). The window run 1130ze measured the first
 *              build of the arc at 186.3 ms in one frame.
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
 * @version     00.00.27.00028 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_arc_frame.hpp>
#include <ase/adp/godot/godot_hud_arc_sign.hpp>
#include <ase/adp/godot/godot_hud_build_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The two lines under the needle. */
class ArcReadout {
public:
    /** Binds the measures, colours and words; `sign` stays owned by the caller. False with the missing name in `failed`. */
    bool bind(const UiTheme& theme, const ArcSign& sign, std::string& failed);

    /** Draws both lines of `now` under `frame`; false with the reason in `failed`. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now, std::vector<std::string>& flank,
              std::string& failed);

    /**
     * Readies the glyphs of the readout under `frame`, a slice of the frame's one `budget` taken from it: the faces of
     * the date and the next line at their rasters (UiTextBlock::warm), both lines as set and the four fan words
     * (UiTextBlock::ready). Nothing while the lines and rasters keep the key last readied whole (hud_build_open);
     * VivariumHud calls it in every frame, before the arc first shows and while it shows.
     */
    void ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget);

    /** Appends the boxes of the date, the next line, the fan's lines and its words as last drawn (mockup units,
     *  unshifted by the band), parts a world sign never covers. */
    void places(std::vector<::godot::Rect2>& out) const;

    /** The box of the date line as last drawn in `date` (mockup units, unshifted by the band), where a finger lights
     *  the fan; while the fan drew at the last draw, the box round its arms and words in `fan` and in `by` what lit
     *  it last (change or finger), else false (EXT_2 row 3a, T06). */
    bool fan_place(::godot::Rect2& date, ::godot::Rect2& fan, std::string& by) const;

private:
    /** Keeps the box of `block` as drawn at `place`: its run from the anchor over the cap height. */
    void keep_word(const UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                   const UiTextPlace& place);

    bool set_date(const SkyArcFrame& now, std::string& failed);
    bool set_next(const SkyArcFrame& now, std::string& line, std::string& failed);
    bool lay_fan(UiPen& canvas, const ::godot::Transform2D& frame, std::string& failed);
    void light_fan(const SkyArcFrame& now, std::vector<std::string>& flank);
    double fan_opacity(const SkyArcFrame& now) const;
    void draw_fan(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now, double opacity);

    const UiTheme* theme_ = nullptr;
    const ArcSign* sign_ = nullptr;
    double x_ = 0.0;            // hud_arc_readout_x
    double date_y_ = 0.0;       // hud_arc_date_y
    double date_size_ = 0.0;    // hud_arc_date_size
    double next_y_ = 0.0;       // hud_arc_next_y
    double next_size_ = 0.0;    // hud_arc_next_size
    double decimals_ = 0.0;     // hud_arc_next_decimals
    std::vector<HudRun> next_runs_;                   // texts.hud.arc.next
    std::vector<HudRun> next_days_runs_;              // texts.hud.arc.next_days
    std::vector<std::vector<HudRun>> period_words_;   // texts.hud.arc.period.full.<code>, in the order of GODOT_PERIOD_*
    UiTextBlock date_;          // class d
    UiTextBlock next_;          // class t
    std::string date_line_;     // the date line as set
    std::string next_line_;     // the next line as set
    uint64_t date_key_ = 0;     // the key of the period and the six numbers the date line was set from
    bool date_keyed_ = false;   // date_key_ names the date line as set
    uint64_t next_key_ = 0;     // the key of the kind, body, days and hours the next line was set from
    bool next_keyed_ = false;   // next_key_ names the next line as set
    HudBuild build_;            // the readying of the lines' glyphs, keyed by the lines and their rasters (T.7)
    std::vector<::godot::Rect2> drawn_;  // the boxes of the readout as last drawn
    ::godot::Color next_tone_;  // the tone of the shown event's kind
    ::godot::Color ink_;        // OVERLAY_INK
    ::godot::Color soft_;       // OVERLAY_INK_SOFT: the arms of the fan
    double fan_gap_ = 0.0;      // hud_arc_fan_gap
    double fan_drop_ = 0.0;     // hud_arc_fan_drop
    double fan_lead_ = 0.0;     // hud_arc_fan_lead
    double fan_run_ = 0.0;      // hud_arc_fan_run
    double fan_column_ = 0.0;   // hud_arc_fan_column
    double fan_word_gap_ = 0.0; // hud_arc_fan_word_gap
    double fan_line_ = 0.0;     // hud_arc_fan_line
    double fan_hold_ = 0.0;     // hud_arc_fan_hold
    double fan_fade_ = 0.0;     // hud_arc_fan_fade
    double central_ = 0.0;      // hud_arc_label_central: a word's baseline under the level it is set at
    std::string numbers_;       // the SURA number as set: a change of it lights the fan, a change of the period word does not
    std::string fan_before_[GODOT_ARC_FAN_ARMS];   // the date line up to each named number
    std::string fan_through_[GODOT_ARC_FAN_ARMS];  // the date line through each named number
    double fan_mid_[GODOT_ARC_FAN_ARMS] = {};      // the x of each named number's middle, measured on the face
    double date_w_ = 0.0;       // the width of the date line, measured with the middles
    bool fan_laid_ = false;     // the middles stand for the date line as set
    UiTextBlock measure_;       // class d: measures the parts of the date line
    UiTextBlock fan_words_[GODOT_ARC_FAN_ARMS];    // VEC, LUN, TUM, HOR in class t
    bool changed_ = false;      // a number of the date changed since the fan was last lit
    bool lit_ = false;          // the fan was lit at least once
    double lit_at_ = 0.0;       // the view's clock when it was lit last
    std::string fan_by_;        // what lit the fan last: change or finger
    ::godot::Rect2 date_box_;   // the box of the date line as last drawn
    uint32_t fan_from_ = 0u;    // the first box of drawn_ the fan drew at the last draw
    bool fan_shown_ = false;    // the fan drew at the last draw: its opacity stood above 0
};

}  // namespace ase::adp::godot
