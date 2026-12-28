#pragma once

/**
 * ASE GODOT ADAPTER - HUD SURVIVAL WARMTH SCALE
 *
 * @file        godot_hud_survival_warmth_scale.hpp
 * @brief       The warmth scale CONFORTO over the heat row of the body rail, drawn as the survival mockup's corpo(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U03 (mockup VIVARIUM_PHASE_08_SURVIVAL_HUD_V1,
 *              s.html 205 to 209, element S3, the body card on a leader line from the rail). While the felt
 *              temperature counts for the figure the mockup draws, about the heat row's y
 *              (hud_survival_rail_row_y), in one group fading in with the view (class fade), as one flag (EXT_2 R2):
 *              the scale stands rise = hud_survival_comfort_rise above the heat row's foot and the leader bends into
 *              it at 45° (UiFlag::bend, R2.1), towards the side with more room in the world region (UiFlag::side); the bar runs
 *              over UiFlag::run of the widest member, the scale at its least length right - left or the word
 *              CONFORTO (R2.2, R2.4), moved back by UiFlag::fit and its line squeezed by UiFlag::squeeze
 *              until the flag ends under the region's free top edge (K10); x0 and x1 are the ends of the flag's text box (UiFlag::box), sy
 *              the lifted baseline:
 *
 *                leader   a polyline from (hud_survival_comfort_leader_x, y) over the elbow to the scale's near
 *                         end, in DOMAIN_CUT at hud_survival_comfort_leader_opacity and the line width hud_line
 *                scale    a line from x0 to x1 at sy in OVERLAY_INK_FAINT (--hud3); a temperature t stands at
 *                         x0 + t / hud_survival_comfort_span * (x1 - x0)
 *                band     the figure's comfort zone from good_low to good_high of its felt-temperature band
 *                         (SurvivalBodyValue::band, written per figure by the bridge) in degrees on the scale, in DOMAIN_LIFE at hud_survival_comfort_band_line
 *                zones    at the same line, the cold from 0 to good_low in DOMAIN_SKY and the heat from good_high to
 *                         the span, DOMAIN_CUT lerped to DOMAIN_ALERT, red from good_high + hud_survival_comfort_red
 *                         on (EXT_2 rows 9 and 9b); the band is drawn over both
 *                marker   a triangle filled in OVERLAY_INK (--hud), its tip hud_survival_comfort_marker_gap over the
 *                         scale at the felt temperature, hud_survival_comfort_marker_h high and
 *                         2 * hud_survival_comfort_marker_half wide at its base
 *                bounds   the band's ends as numbers (survival.body.bound) in the data font, centred under them at
 *                         y - rise + hud_survival_comfort_tick_dy, size hud_survival_comfort_tick_size, in
 *                         OVERLAY_INK_FAINT
 *                label    the word survival.body.comfort (CONFORTO) start-anchored at (left,
 *                         y - rise - hud_survival_comfort_label_dy), size hud_survival_comfort_label_size, in
 *                         OVERLAY_INK_SOFT (--hud2)
 *
 *              The felt temperature is MTB_EFFECTIVE_TEMP of ase-metabolism, which its owner takes from the local
 *              temperature of ase-gis (GIS_LOCAL_TEMP). The scale draws what the frame says; it never asks a port
 *              (the bridge writes the frame, gap N0530 under the carrier N0448).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528 (survival rows of the inventory), N0530 (facets without a hub value), carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-28
 * @version     00.00.23.00024 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
#include <ase/adp/godot/godot_hud_ui_flag.hpp>
#include <ase/adp/godot/godot_hud_ui_leader_line.hpp>
#include <ase/adp/godot/godot_hud_ui_motion.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The warmth scale CONFORTO over the heat row of the body rail. */
class SurvivalWarmthScale {
public:
    /** Binds every hud_survival_comfort_* token, the rail's row and band tokens, the inks and the words. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** The scale of `body` for this frame: shown while the felt temperature counts and lies outside the comfort
     *  band, or in the mode "show everything" (`all`, EXT_2 U.0); false with the reason (EXT_2 row 9). */
    bool set(const SurvivalBodyFrame& body, bool all, std::string& failed);

    /** Draws the scale under `frame`, `elapsed` seconds after the view appeared; `still` holds every motion. */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still);

    /** The box of the card as last drawn, mockup units: from the word or the marker over the scale down to the heat
     *  row, from the flag's far end to the leader's foot at the rail; false while hidden or before the first draw. */
    bool place(::godot::Rect2& out) const;

    /** The felt temperature of the last set() lay outside the comfort band (T08: the bar stands only then, or in the
     *  mode that shows everything). */
    bool outside() const { return outside_; }

private:
    /** The x of `degrees` on the scale from `x0` to `x1`: x0 + degrees / span * (x1 - x0), the mockup's t2x. */
    double place_of(double degrees, double x0, double x1) const;

    /** The tone of the felt temperature: DOMAIN_SKY under the comfort band, DOMAIN_LIFE in it, DOMAIN_CUT at its
     *  high end turning to DOMAIN_ALERT over hud_survival_comfort_red degrees above it (rows 9 and 9e). */
    ::godot::Color tone() const;

    /** Writes `degrees` as a bound number (survival.body.bound) into `block`; false with the reason. */
    bool set_bound(UiTextBlock& block, double degrees, std::string& failed);

    const UiTheme* theme_ = nullptr;
    UiLeaderLine line_;              // the leader, the scale and the band; the line width hud_line
    UiFlag flag_;                    // hud_flag_*: the run of the bar, the side, and the region it stays in (R2)
    ::godot::Rect2 box_;             // the box of the card as last drawn
    bool laid_ = false;              // box_ holds the card of a drawn frame
    UiMotion fade_;                  // hud_anim_fade: the group's fade-in
    UiTextBlock label_;              // survival.body.comfort, class t
    UiTextBlock low_;                // the band's low end in the data font
    UiTextBlock high_;               // the band's high end in the data font
    std::vector<HudRun> bound_;      // survival.body.bound
    ::godot::Color ink_;             // OVERLAY_INK: --hud
    ::godot::Color faint_;           // OVERLAY_INK_FAINT: --hud3
    ::godot::Color soft_;            // OVERLAY_INK_SOFT: --hud2
    ::godot::Color cut_;             // DOMAIN_CUT: heat at the comfort band's high end
    ::godot::Color life_;            // DOMAIN_LIFE: the comfort band, and the tone inside it
    ::godot::Color sky_;             // DOMAIN_SKY: cold, under the comfort band
    ::godot::Color alert_;           // DOMAIN_ALERT: heat hud_survival_comfort_red degrees over the band
    double red_ = 0.0;               // hud_survival_comfort_red
    double row_y_ = 0.0;             // hud_survival_rail_row_y: the heat row the scale hangs over
    double comfort_low_ = 0.0;       // good_low of the figure's felt-temperature band, as set() last took it
    double comfort_high_ = 0.0;      // good_high of the same band
    bool bounded_ = false;           // low_ and high_ carry comfort_low_ and comfort_high_
    double left_ = 0.0;              // hud_survival_comfort_left: with right, the scale's least length
    double right_ = 0.0;             // hud_survival_comfort_right
    double span_ = 0.0;              // hud_survival_comfort_span
    double rise_ = 0.0;              // hud_survival_comfort_rise
    double leader_x_ = 0.0;          // hud_survival_comfort_leader_x
    double leader_opacity_ = 0.0;    // hud_survival_comfort_leader_opacity
    double band_line_ = 0.0;         // hud_survival_comfort_band_line
    double marker_gap_ = 0.0;        // hud_survival_comfort_marker_gap
    double marker_h_ = 0.0;          // hud_survival_comfort_marker_h
    double marker_half_ = 0.0;       // hud_survival_comfort_marker_half
    double tick_dy_ = 0.0;           // hud_survival_comfort_tick_dy
    double tick_size_ = 0.0;         // hud_survival_comfort_tick_size
    double label_dy_ = 0.0;          // hud_survival_comfort_label_dy
    double label_size_ = 0.0;        // hud_survival_comfort_label_size
    double felt_ = 0.0;              // MTB_EFFECTIVE_TEMP of this frame
    bool shown_ = false;             // the felt temperature counts and leaves the comfort band, or everything shows
    bool outside_ = false;           // the felt temperature of the last set() lay outside the comfort band
};

}  // namespace ase::adp::godot
