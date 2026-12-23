#pragma once

/**
 * ASE GODOT ADAPTER - HUD SKY ARC
 *
 * @file        godot_hud_sky_arc.hpp
 * @brief       SkyArc: the sky arc of the top band, three rigid rings turning under a fixed needle with the readout
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6, layer 3a SkyArc in front of SkyBand (hud.modes
 *              names the layer `arc` wherever it names `band`). The group of the mockup's arcStatic and arcFrame: the
 *              three rings ArcRing (year, month, day: the highest drawn first), the needle ArcNeedle and the two lines
 *              ArcReadout. Everything it shows stands in SkyArcFrame, which the bridge (VivariumView::bridge_arc) fills
 *              from flora.arc.v1, flora.almanac.v1 and flora.event_code.v1 or, while those carry no record, from the
 *              mockup's values in SHA (hud_bridge_arc_*); the arc is always drawn whole and never asks whether a port
 *              delivered.
 *
 *              THE ADAPTER ONLY TURNS. A ring turns by the share of now times its half span, a sign stands at its share
 *              minus the share of now times that span (arc_disc_angle). No hour, no day and no clock stands in any unit
 *              of the arc (ADAPTER_COMPUTES_GAME_TIME, ADAPTER_DECIDES_FROM_CLOCK).
 *
 *              THE TOUCH. hit() names GODOT_HUD_ACT_SKY inside the rect hud_arc_hit_*, which opens the calendar sheet as
 *              the band does; the sheet's mode keeps the arc standing and turning.
 *
 *              THE FLANK. draw folds every frame into the window of the now line (arc_now_fold, B1432): the first frame
 *              after the bind, a new set or a change of still is written at once (why=enter), before the signs and the
 *              readout add their own lines; a window of another set closes on the change (why=end). The end of draw
 *              hands fold_cpu the arc's own CPU time of the frame (thread_cpu_usec, the share E11 reads), which closes
 *              a window after GODOT_ARC_NOW_WINDOW_USEC (why=window). Each line carries the shares of now and
 *              t of its last frame as before, its first frame whole, the frame count and the spreads of the frame
 *              times, the arc's CPU time and every ring's steps. The view takes them with take_flank and logs them.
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
 * @version     00.00.27.00031 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_arc_frame.hpp>
#include <ase/adp/godot/godot_hud_arc_needle.hpp>
#include <ase/adp/godot/godot_hud_arc_pure.hpp>
#include <ase/adp/godot/godot_hud_arc_readout.hpp>
#include <ase/adp/godot/godot_hud_arc_ring.hpp>
#include <ase/adp/godot/godot_hud_arc_sign.hpp>
#include <ase/adp/godot/godot_hud_ui_arc_fade.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The CPU time of the parts of the arc's last draw (P0788), the sums over the three rings for their parts. */
struct SkyArcCost {
    uint64_t lay_usec = 0;      // ArcRing::lay: strokes and signs laid anew on a new set or scale
    uint64_t strokes_usec = 0;  // the strokes of the rings with the fade of every point
    uint64_t signs_usec = 0;    // the signs of the rings
    uint64_t needle_usec = 0;   // ArcNeedle::draw
    uint64_t readout_usec = 0;  // ArcReadout::draw
};

/** The sky arc. */
class SkyArc {
public:
    /** Binds the fade, the signs, the rings, the needle and the readout; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Draws the arc of `now` under `frame`, the transform of the top band; false with the reason in `failed`. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now, std::string& failed);

    /** Readies the glyphs of the readout under `frame`, the transform of the top band, a slice of the frame's one
     *  `budget` (ArcReadout::ready, PLAN_ASE_TICK T.7 point 5); VivariumHud calls it in every frame. */
    void ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
        readout_.ready(canvas, frame, budget);
    }

    /** GODOT_HUD_ACT_SKY inside the arc's rect (the mockup's units of the top band), else nullptr. */
    const char* hit(const ::godot::Vector2& point) const;

    /** The rect a tap on the arc opens the calendar sheet through. */
    ::godot::Rect2 arc_place() const;

    /** The rect of the needle. */
    ::godot::Rect2 needle_place() const;

    /** Appends the boxes of the readout's words and fan as last drawn (mockup units, unshifted by the band). */
    void readout_places(std::vector<::godot::Rect2>& out) const { readout_.places(out); }

    /** The date box and, while the fan shows, its box and what lit it (ArcReadout::fan_place, EXT_2 row 3a, T06). */
    bool fan_place(::godot::Rect2& date, ::godot::Rect2& fan, std::string& by) const {
        return readout_.fan_place(date, fan, by);
    }

    /** The box between the two ends of ring `ring` (GODOT_ARC_SLOT_*, below GODOT_ARC_RINGS) and in `kept` whether
     *  the room round the frames per second ended it (UiArcFade::end_place, EXT_2 row 2a, T05). */
    ::godot::Rect2 end_place(uint32_t ring, bool& kept) const {
        kept = fades_[ring].end().kept;
        return fades_[ring].end_place();
    }

    /** The room kept round the frames per second 1c that ends a ring (UiArcFade::keep_place, T05). */
    ::godot::Rect2 keep_place() const { return fades_[GODOT_ARC_SLOT_DAY].keep_place(); }

    /** Folds the CPU time of the layer arc of the frame drawn last into the now window; a full window is written.
     *  draw calls it with its own time at its end. */
    void fold_cpu(uint64_t cpu_usec);

    /** The flank lines of the frames drawn since the last call, in their order; the list is emptied. */
    std::vector<std::string> take_flank();

    /** The CPU time of the parts of the last draw; VivariumHud writes each as its own share beside the layer's. */
    const SkyArcCost& cost() const { return cost_; }

private:
    UiArcFade fades_[GODOT_ARC_RINGS];  // one per ring: each ends by itself (EXT_2 row 2a)
    ArcSign sign_;
    ArcRing rings_[GODOT_ARC_RINGS];
    ArcNeedle needle_;
    ArcReadout readout_;
    double hit_x_ = 0.0;   // hud_arc_hit_x
    double hit_y_ = 0.0;   // hud_arc_hit_y
    double hit_w_ = 0.0;   // hud_arc_hit_w
    double hit_h_ = 0.0;   // hud_arc_hit_h
    std::vector<std::string> flank_;  // the lines written since the last take_flank
    ArcNowWindow now_;                // the frames since the last now line (B1432)
    SkyArcCost cost_;                 // the parts of the last draw (P0788)
    void note_now(const std::vector<ArcNowLine>& lines);  // writes each now line into flank_
};

}  // namespace ase::adp::godot
