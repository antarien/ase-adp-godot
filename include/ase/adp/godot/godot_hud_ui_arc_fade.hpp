#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI ARC FADE
 *
 * @file        godot_hud_ui_arc_fade.hpp
 * @brief       UiArcFade: the opacity of a point of the sky arc from its x place, the ends fade out
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6, mockup arcFade and arcMask. The mockup masks the three
 *              rings with a gradient over the frame's width; Godot knows no mask on the canvas, so each point of a ring
 *              (a tick, a sign, a word, a piece of track) takes its opacity from its x place: the line through the
 *              stops hud_arc_fade_0 .. hud_arc_fade_5 (a share of hud_frame_width) and their opacities
 *              hud_arc_fade_<n>_alpha, dimmed on the frame's border. EACH RING ENDS BY ITSELF (EXT_2 row 2a, Jan
 *              27.11. 17:52 and 18:10): one UiArcFade per ring, bound with its radius, walks its lower arc outward and
 *              ends it alike on both sides where it would enter the room kept round the frames per second
 *              (hud_band_rate_*, grown by hud_band_rate_clear = 10 lg) or leave the picture; a ring ended by that room
 *              fades to 0 over the share hud_arc_end_fade of its reach, a ring that leaves the picture runs to its
 *              edge as before (the highest ring, the reference). The lines are arc_fade_opacity, arc_ring_end and
 *              arc_end_opacity (godot_hud_arc_pure.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-11-30
 * @version     00.00.27.00027 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_arc_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/** The fade of the arc's ends. */
class UiArcFade {
public:
    /**
     * Binds the six stops and their opacities, the frame's width and the end of the ring `ring` (GODOT_ARC_SLOT_*)
     * from its radius, the arc's centre and the frames per second's kept room; false with the missing token.
     */
    bool bind(const UiTheme& theme, uint32_t ring, std::string& failed);

    /** The opacity of a point of the ring at `x`, in the mockup's units of the frame. */
    double opacity(double x) const;

    /** Where the ring ends to each side of the centre (read by the debug view and the host test). */
    const ArcRingEnd& end() const { return end_; }

    /** The box of the ring between its two ends, in the mockup's units of the frame: cx - half to cx + half, from
     *  the height of the ends down to the ring's low point (EXT_2 row 2a, T05). */
    ::godot::Rect2 end_place() const;

    /** The room kept round the frames per second 1c, hud_band_rate_clear round its number, where a ring ends. */
    ::godot::Rect2 keep_place() const;

    /** `color` with its alpha multiplied by `opacity`. */
    static ::godot::Color faded(const ::godot::Color& color, double opacity);

private:
    ArcFadeStops stops_;       // hud_arc_fade_<n> and hud_arc_fade_<n>_alpha
    double frame_width_ = 0.0;  // hud_frame_width
    double cx_ = 0.0;           // hud_arc_cx
    double cy_ = 0.0;           // hud_arc_cy
    double radius_ = 0.0;       // hud_arc_<ring>_r
    ArcKeep keep_;              // the room round the frames per second, from arc_rate_keep at bind
    double end_fade_ = 0.0;     // hud_arc_end_fade: the share of the reach over which a kept end fades out
    ArcRingEnd end_;            // where the ring ends, from arc_ring_end at bind
};

}  // namespace ase::adp::godot
