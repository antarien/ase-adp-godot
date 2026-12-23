#pragma once

/**
 * ASE GODOT ADAPTER - HUD SURVIVAL BODY RAIL
 *
 * @file        godot_hud_survival_body_rail.hpp
 * @brief       The body rail CORPO at the right edge of the care view, drawn as the survival mockup's corpo(st) does
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U01 (mockup VIVARIUM_PHASE_08_SURVIVAL_HUD_V1,
 *              s.html 193 to 210, element S1). The counterpart of the rail of signs SINAIS (UiEdgeRail) on the
 *              opposite edge. The mockup draws:
 *
 *                line     a vertical line at hud_survival_rail_x from hud_survival_rail_top, at most to
 *                         hud_survival_rail_bottom, in OVERLAY_INK_FAINT (--hud3), at the line width hud_line, as a
 *                         pearl chain (EXT_2 rows 11b, 11i): broken hud_survival_rail_pearl_gap radii before and
 *                         after each shown row's glyph and the pulse, which closes it at the bottom
 *                label    the word survival.body.label (CORPO) start-anchored at (hud_survival_rail_label_x,
 *                         hud_survival_rail_label_y), size hud_survival_rail_label_size, turned by
 *                         hud_survival_rail_label_turn degrees about that point, in OVERLAY_INK_SOFT (--hud2)
 *                rows     one row per body quantity that counts for the figure, in the order heat, hunger, thirst,
 *                         energy, fatigue, health, row i at y = hud_survival_rail_row_y + i * hud_survival_rail_row_step,
 *                         fading in hud_survival_rail_row_delay * i seconds after the view (class fade):
 *                           glyph   hud_survival_glyph_<quantity> (path data of one unit) scaled by
 *                                   hud_survival_rail_glyph_size about (x, y), stroked in the row's tone at
 *                                   hud_survival_glyph_line; the heat's stem at hud_survival_glyph_stem_line
 *                           track   from hud_survival_rail_track_left to hud_survival_rail_track_right at
 *                                   y + hud_survival_rail_track_dy in OVERLAY_INK_FAINT at hud_line
 *                           fill    from track_right - (track_right - track_left) * fill to track_right at the
 *                                   same y in the row's tone at hud_survival_rail_fill_line
 *                           name    the row's word end-anchored at (hud_survival_rail_name_x,
 *                                   y + hud_survival_rail_text_dy), size hud_survival_rail_name_size, in its tone
 *                           number  the row's value in the data font at (hud_survival_rail_number_x,
 *                                   y + hud_survival_rail_text_dy), size hud_survival_rail_number_size, in
 *                                   OVERLAY_INK_SOFT
 *                pulse    hud_survival_glyph_pulse at x right under the last shown row (one row step below it), size
 *                         hud_survival_rail_pulse_size, in OVERLAY_INK (--hud) while at least one row shows,
 *                         otherwise OVERLAY_INK_SOFT: at rest the rail is its line, its word and its pulse
 *
 *              THE ROWS (s.html VIT). The tone and the fill of a row come from the figure's quantity as its owner
 *              writes it; the rules are tokens of SHA:
 *                heat     MTB_EFFECTIVE_TEMP in degrees, fill MTB_TEMP_STRESS; while the stress exceeds
 *                         hud_survival_rail_stress_onset the row is DOMAIN_SKY under the figure's comfort zone
 *                         (good_low of SurvivalBodyValue::band) and DOMAIN_CUT above it, otherwise DOMAIN_LIFE; the number survival.body.degrees with
 *                         hud_survival_rail_temp_decimals places
 *                hunger   MTB_HUNGER of hud_survival_rail_level_full, DOMAIN_GROUND, survival.body.percent
 *                thirst   MTB_THIRST of level_full, DOMAIN_WATER, survival.body.percent
 *                energy   MTB_ENERGY of level_full, DOMAIN_TIME, survival.body.of_full
 *                fatigue  MTB_FATIGUE as a share 0 to 1, DOMAIN_SKY, survival.body.percent of the share
 *                health   MTB_HEALTH as a share 0 to 1, DOMAIN_ALERT while the share times level_full lies under
 *                         hud_survival_rail_health_alert, otherwise
 *                         DOMAIN_LIFE, survival.body.percent
 *              The rail draws what its frame says counts; it never asks a port and never decides whether the
 *              owner delivered (the bridge writes the frame, gap N0530 under the carrier N0448).
 *
 *              THE TAP. A row's target runs from hud_survival_rail_track_left, hud_survival_rail_hit_w wide and
 *              hud_survival_rail_hit_h high about the row's y. The mockup binds no gesture to it
 *              (s.html 242 takes clicks only on the buttons of the bench) and draws no body card, so no hit test
 *              asks it (PLAN U01, corrected 2026-11-20).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528 (survival rows of the inventory), N0530 (facets without a hub value), carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-09
 * @version     00.00.22.00023 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_leader_line.hpp>
#include <ase/adp/godot/godot_hud_ui_motion.hpp>
#include <ase/adp/godot/godot_hud_ui_ring.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_path.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/**
 * The ranges of one body quantity for one figure, in the quantity's own unit (EXT_2 rows 11, 11c to 11h): the
 * comfort zone from good_low to good_high, bad under bad_low and over bad_high. They depend on the figure's skill,
 * so the bridge writes them per figure and value; good_low equal to good_high is a quantity without a comfort zone
 * (SAÚDE: 100 % is good, only the red range under bad_low shows).
 */
struct SurvivalBodyBand {
    double bad_low = 0.0;    // under it the value is bad (red at the scale's low end)
    double good_low = 0.0;   // the comfort zone's low end
    double good_high = 0.0;  // the comfort zone's high end
    double bad_high = 0.0;   // over it the value is bad (red at the scale's high end)
};

/** One body quantity of the figure as the frame carries it. */
struct SurvivalBodyValue {
    bool counts = false;    // the quantity counts for the figure: its row shows (s.html 71, VIT r[2] != null)
    double value = 0.0;     // the quantity as its owner writes it
    SurvivalBodyBand band;  // its ranges for this figure, in the unit of value
};

/** The body of the figure for the rail, written by the bridge from the owner's port or the SHA defaults. */
struct SurvivalBodyFrame {
    static constexpr const char* GAP_BODY = "N0530";  // the bridge gap: no survival.body.v1 record of the seat figure
    static constexpr const char* GAP_BAND = "N0637";  // the bridge gap: no ranges per figure and value in the record
    SurvivalBodyValue temp;    // MTB_EFFECTIVE_TEMP: the felt temperature in degrees
    double temp_stress = 0.0;  // MTB_TEMP_STRESS: 0 to 1, the heat row's fill and its cold or hot tone
    SurvivalBodyValue hunger;  // MTB_HUNGER: 0 to hud_survival_rail_level_full
    SurvivalBodyValue thirst;  // MTB_THIRST: 0 to level_full
    SurvivalBodyValue energy;  // MTB_ENERGY: 0 to level_full
    SurvivalBodyValue fatigue; // MTB_FATIGUE: a share 0 to 1
    SurvivalBodyValue health;  // MTB_HEALTH: a share 0 to 1, shown on the scale of level_full
    bool poisoned = false;     // TAG_MTB_POISONED, 1 by the rule of hub_thresholds.json: the state on the rail SINAIS (U02)
    bool bleeding = false;     // TAG_MTB_BLEEDING
    bool emaciated = false;    // TAG_MTB_EMACIATED
    bool well_rested = false;  // TAG_MTB_WELL_RESTED
    bool opened = false;       // EXT_2 Anhang A R1: a tap on a row's pictogram opened the flag; at rest only the pictograms show
    uint32_t open_row = UINT32_MAX;  // the shown row whose pictogram was tapped (hit_row's place): only its flag opens (2026-11-30)
};

/** The body rail CORPO at the right edge. */
class SurvivalBodyRail {
public:
    /** Binds every hud_survival_rail_* and hud_survival_glyph_* token, the inks, the words and the primitives. */
    bool bind(const UiTheme& theme, std::string& failed);

    /**
     * The rows of `body` for this frame: tone, scale and number of each quantity that counts; `all` is the mode
     * "show everything" (EXT_2 U.0), in which every bar stands; false with the reason.
     */
    bool set(const SurvivalBodyFrame& body, bool all, std::string& failed);

    /** True while the heat row's own flag stands open this frame (or "show everything"): CONFORTO hangs on it. */
    bool heat_open() const { return heat_.open; }

    /** Draws the rail under `frame`, `elapsed` seconds after the view appeared; `still` holds every motion. */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still);

    /** Takes the left rail's pearl heights and its system glyph height of this frame: the first pearl is CORPO's upper
     *  bound (its first glyph), the system glyph its lower bound (its pulse), Jan 16:55, Vigilus 16:58. An empty
     *  `left` leaves both bounds to the place table (hud_survival_rail_row_y and rows_ steps below it). */
    void align(const std::vector<double>& left, double pulse);

    /** The height of the shown row at `place`, the pulse at `place` == shown rows: the shown glyphs stand in equal
     *  steps between the two bounds (align), never on the left rail's middle pearls (Jan 16:41 to 16:55). Glyph, line
     *  piece, bar, track and target all read it, so every expander moves with its glyph. */
    double row_at(size_t place) const;

    /** True with the shown row's place in `index` when `point` (mockup units) lies on a row's target. */
    bool hit_row(const ::godot::Vector2& point, int32_t& index) const;

    /** The target of the shown row at place `index` (mockup units), the band hit_row() asks; false past the last. */
    bool row_place(size_t index, ::godot::Rect2& place) const;

    /** Appends the parts besides the row targets as last drawn (mockup units): every piece of the pearl line, the
     *  turned word CORPO and the pulse glyph under the last row, parts a world sign never covers. */
    void places(std::vector<::godot::Rect2>& out) const;

    /** Appends the pearl chain as last drawn (mockup units, T03): every piece of the line to `lines`, the box of every
     *  symbol it breaks for (the shown rows' glyphs and the pulse) to `beads`. */
    void chain(std::vector<::godot::Rect2>& lines, std::vector<::godot::Rect2>& beads) const;

private:
    std::vector<::godot::Rect2> drawn_;  // the line's pieces, the word and the pulse glyph as last drawn
    std::vector<::godot::Rect2> chain_lines_;  // the line's pieces as last drawn
    std::vector<::godot::Rect2> chain_beads_;  // the box of every symbol the line broke for, last drawn
    /** One quantity's row: its word, its glyph and what set() wrote for this frame. */
    struct Row {
        UiTextBlock name;                    // survival.body.<quantity>, in the row's tone
        UiTextBlock number;                  // the value in the data font
        std::vector<UiSvgOutline> glyph;     // hud_survival_glyph_<quantity>
        std::vector<UiSvgOutline> stem;      // hud_survival_glyph_temp_stem: only the heat carries one
        std::vector<HudRun> format;          // survival.body.degrees, .percent or .of_full
        ::godot::Color tone;                 // the domain colour set() chose
        double joined = 0.0;                 // hud_survival_glyph_<quantity>_joined: 1 strokes the glyph with round knees
        double fill = 0.0;                   // 0 to 1, the value's place on the scale from its low end
        double bad_low = 0.0;                // 0 to 1, the bad range's end at the low end of the scale
        double good_low = 0.0;               // 0 to 1, the comfort zone's low end
        double good_high = 0.0;              // 0 to 1, the comfort zone's high end; equal to good_low: no zone
        double bad_high = 1.0;               // 0 to 1, the bad range's start at the high end of the scale
        std::string text;                    // the number as last written: a new text is a change of the value
        double lit_at = 0.0;                 // the elapsed seconds the bar lit at when its flag opened
        double moved_at = 0.0;               // the elapsed seconds the number last changed under the open flag
        double closed_at = 0.0;              // the elapsed seconds the row's flag closed at: bar, word, number fade from it
        bool changed = false;                // set() opened the row's flag this frame; draw() lights the bar on it
        bool moved = false;                  // set() wrote a new number under the open flag; draw() lights the number on it
        bool marked = false;                 // the number has lit once under the open flag
        bool lit = false;                    // the bar has lit once
        bool open = false;                   // the row's own flag stands open (or "show everything"): bar, word, number draw
        bool closed = false;                 // set() closed the row's flag this frame; draw() starts its fade on it
        bool closing = false;                // the row's flag closed and fades out over hud_survival_rail_bar_fade
        bool shown = false;                  // the quantity counts this frame
        bool alert = false;                  // the row stands in DOMAIN_ALERT: its pictogram pulses, no flag opens (R1 point 3)
    };

    /**
     * The opacity of the row's bar at `elapsed` (EXT_2 row 11, Jan 27.11. 18:33): in a bad range it stands, and at
     * the scale's very end it blinks at hud_survival_rail_bar_blink; otherwise it rises once when its row's flag
     * opens and then stands while the flag is open, a new value moving the triangle and the number in place
     * (operator order 2026-11-30: no bar appears and vanishes again); `still` stands at once; "show everything" stands.
     */
    double bar_cover(const Row& row, double elapsed, bool still) const;

    /** How strongly the number of an open row shows its last change at `elapsed`: 1 for hud_survival_rail_bar_hold
     *  after the change, then down to 0 over hud_survival_rail_bar_fade; `still` holds 1 for the hold, then 0. */
    double change_cover(const Row& row, double elapsed, bool still) const;

    /** The opacity of a row whose flag closed, `elapsed` after the close: 1 down to 0 over hud_survival_rail_bar_fade;
     *  0 at once under `still`. */
    double close_cover(const Row& row, double elapsed, bool still) const;

    /** Writes the value and the ranges of `value` on a scale of `scale` units into `row` as shares 0 to 1. */
    void set_scale(Row& row, const SurvivalBodyValue& value, double scale) const;

    /** Strokes the range `from` to `to` (shares) of the bar under the row at `track_y` in `color` at `width`. */
    void stroke_range(UiPen& canvas, const ::godot::Transform2D& frame, double track_y, double from, double to,
                      const ::godot::Color& color, double width) const;

    /** Binds `row` to the word `word`, the glyph token `glyph` and the number format `format`. */
    bool bind_row(Row& row, const char* word, const char* glyph, const char* format, std::string& failed);

    /** Writes `text` into the row's number through its format; false with the reason. */
    bool set_number(Row& row, const std::string& text, std::string& failed);

    /**
     * Strokes `outlines` scaled by `size` about `centre` in `color` at `width`, laid in the units of `frame`; with
     * `joined` above 0 every outline, open or closed, gets round knees (stroke-linejoin round).
     */
    void stroke_glyph(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiSvgOutline>& outlines,
                      const ::godot::Vector2& centre, double size, const ::godot::Color& color, double width,
                      double joined) const;

    const UiTheme* theme_ = nullptr;
    UiLeaderLine line_;              // the rail's line, the track and the line width hud_line
    UiMotion fade_;                  // hud_anim_fade: the rows' fade-in
    UiRing ring_;                    // the pulse of an alerting row's pictogram, hud_anim_pulse (R1 point 3)
    UiTextBlock label_;              // survival.body.label, class t
    Row heat_;                       // VIT temp: MTB_EFFECTIVE_TEMP and MTB_TEMP_STRESS
    Row hunger_;                     // VIT hunger: MTB_HUNGER
    Row thirst_;                     // VIT thirst: MTB_THIRST
    Row energy_;                     // VIT energy: MTB_ENERGY
    Row fatigue_;                    // VIT fatigue: MTB_FATIGUE
    Row health_;                     // VIT health: MTB_HEALTH
    std::vector<UiSvgOutline> pulse_;// hud_survival_glyph_pulse
    ::godot::Color ink_;             // OVERLAY_INK: --hud
    ::godot::Color faint_;           // OVERLAY_INK_FAINT: --hud3
    ::godot::Color soft_;            // OVERLAY_INK_SOFT: --hud2
    ::godot::Color sky_;             // DOMAIN_SKY
    ::godot::Color cut_;             // DOMAIN_CUT
    ::godot::Color life_;            // DOMAIN_LIFE
    ::godot::Color ground_;          // DOMAIN_GROUND
    ::godot::Color water_;           // DOMAIN_WATER
    ::godot::Color time_;            // DOMAIN_TIME
    ::godot::Color alert_;           // DOMAIN_ALERT
    double x_ = 0.0;                 // hud_survival_rail_x
    double top_ = 0.0;               // hud_survival_rail_top
    double bottom_ = 0.0;            // hud_survival_rail_bottom: the line's foot, never passed
    double label_x_ = 0.0;           // hud_survival_rail_label_x: the word's column, at the right edge as hud_rail_label_x at the left
    double label_y_ = 0.0;           // hud_survival_rail_label_y
    double label_size_ = 0.0;        // hud_survival_rail_label_size
    double label_turn_ = 0.0;        // hud_survival_rail_label_turn
    double row_y_ = 0.0;             // hud_survival_rail_row_y
    double row_step_ = 0.0;          // hud_survival_rail_row_step
    size_t rows_ = 0;                // the rows of CORPO, shown or not: the pulse stands rows_ steps under the first glyph
    std::vector<double> left_at_;    // the left rail's pearl heights of this frame (align), row i stands on left_at_[i]
    double pulse_at_ = 0.0;          // the left rail's system glyph height of this frame (align): the pulse stands on it
    double row_delay_ = 0.0;         // hud_survival_rail_row_delay
    double glyph_size_ = 0.0;        // hud_survival_rail_glyph_size
    double track_left_ = 0.0;        // hud_survival_rail_track_left
    double track_right_ = 0.0;       // hud_survival_rail_track_right
    double track_dy_ = 0.0;          // hud_survival_rail_track_dy
    double bar_left_ = 0.0;          // hud_survival_rail_bar_left: the bar's low end, half the track (EXT_2 row 11)
    double comfort_span_ = 0.0;      // hud_survival_comfort_span: the degrees the heat's scale covers, as CONFORTO
    double marker_gap_ = 0.0;        // hud_survival_rail_marker_gap: the triangle's tip over the bar
    double marker_h_ = 0.0;          // hud_survival_rail_marker_h
    double marker_half_ = 0.0;       // hud_survival_rail_marker_half
    double bar_rise_ = 0.0;          // hud_survival_rail_bar_rise: seconds the bar fades in when its row's flag opens
    double bar_hold_ = 0.0;          // hud_survival_rail_bar_hold: seconds the number of an open row stands lit after a change
    double bar_fade_ = 0.0;          // hud_survival_rail_bar_fade: seconds that light fades back, and a closing row fades out
    double bar_blink_ = 0.0;         // hud_survival_rail_bar_blink: seconds of one blink at a bad end
    double bar_blink_low_ = 0.0;     // hud_survival_rail_bar_blink_low: the opacity of the blink's dark half
    bool all_ = false;               // the mode "show everything" this frame
    bool opened_ = false;            // R1: one row's flag is open or fading this frame (or "show everything"); each row draws by its own
    double fill_line_ = 0.0;         // hud_survival_rail_fill_line
    double name_x_ = 0.0;            // hud_survival_rail_name_x
    double name_size_ = 0.0;         // hud_survival_rail_name_size
    double text_dy_ = 0.0;           // hud_survival_rail_text_dy
    double number_x_ = 0.0;          // hud_survival_rail_number_x
    double number_size_ = 0.0;       // hud_survival_rail_number_size
    double text_gap_ = 0.0;          // hud_survival_rail_text_gap: the least room between number and word
    double pearl_gap_ = 0.0;         // hud_survival_rail_pearl_gap: the line's gap before and after a pearl, in radii
    double pulse_size_ = 0.0;        // hud_survival_rail_pulse_size
    double level_full_ = 0.0;        // hud_survival_rail_level_full
    double stress_onset_ = 0.0;      // hud_survival_rail_stress_onset
    double health_alert_ = 0.0;      // hud_survival_rail_health_alert
    double temp_decimals_ = 0.0;     // hud_survival_rail_temp_decimals
    double hit_w_ = 0.0;             // hud_survival_rail_hit_w
    double hit_h_ = 0.0;             // hud_survival_rail_hit_h
    double glyph_line_ = 0.0;        // hud_survival_glyph_line
    double stem_line_ = 0.0;         // hud_survival_glyph_stem_line
    size_t shown_ = 0;               // rows shown this frame
};

}  // namespace ase::adp::godot
