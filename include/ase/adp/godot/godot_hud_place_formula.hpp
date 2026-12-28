#pragma once

/**
 * ASE GODOT ADAPTER - HUD PLACE FORMULA
 *
 * @file        godot_hud_place_formula.hpp
 * @brief       The place formula of the HUD tokens and the surface it reads, without a Godot type
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE decision 8, step 4: every place of the HUD is a formula of the surface.
 *              place_hud_tokens (godot_hud_place_table.cpp) reads the window and the touch answer from the
 *              DisplayServer and hands them to these two functions; the acceptance program of the adapter
 *              (scenario hud_landscape_place) hands them the windows of other screens, so the window and the test
 *              compute every place with the same lines.
 *
 *              THE SURFACE. The short side of the window spans hud_frame_width units, the long side as many as the
 *              aspect gives: S.size.x = frame_width * window_x / short side, S.size.y likewise. cover.hand =
 *              S.size.y - hud_frame_height keeps the hand band on the bottom edge, its negative part squeezes the
 *              middle bands (min(0, cover.hand)).
 *
 *              THE FORMULA. q = p + c0 + c1 (S.size.x - hud_frame_width) + c2 (S.size.y - hud_frame_height)
 *              + c3 cover.hand + c4 min(0, cover.hand) + c5 on a touch surface + c6 min(0, cover.hand) on a touch
 *              surface, p the value of design_tokens.json, c0 to c6 the row of the token in vivarium_hud_place.json.
 *
 *              THE TOUCH TERM OF THE LANDSCAPE (operator 2026-12-28 05:33). The thumb places of the resting stick
 *              ring and cross are fixed; a movable element drawn in the same state gives way. That state is touch
 *              in landscape only, so the term is the product of touch and min(0, cover.hand): zero in portrait,
 *              where the sticks lie far above the hand band, and zero on a PC, which draws no sticks.
 *
 *              THE BAND ROW. activity_bars_row lays the bars of the activity band (E29) over the surface width; the
 *              bind of the band (godot_hud_activity_bars_bind.cpp) and the acceptance program take the same rule.
 *
 *              WHY THE CONSTANT STANDS HERE AND NOT IN types.hpp: types.hpp is included by nearly every unit of the
 *              adapter, so a line there compiles all of them again (skill ase-tier-wipe). The number of terms of the
 *              formula belongs to the formula alone; godot_hud_place_table.hpp includes this header and takes its
 *              GODOT_HUD_PLACE_COEFFICIENTS from it, as the numbers of the stick stand in godot_stick_wish.hpp beside their
 *              rule.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-10
 * @modified    2026-12-28
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

constexpr int64_t GODOT_HUD_PLACE_TERMS = 7;  // c0 to c6: offset, S.x, S.y, hand, min(0, hand), touch, touch min(0, hand)

/** The drawn surface in units and the terms of the formula it gives. */
struct HudPlaceSurface {
    double width = 0.0;    // S.size.x in units
    double height = 0.0;   // S.size.y in units
    double hand = 0.0;     // cover.hand = S.size.y - hud_frame_height
    double squeeze = 0.0;  // min(0, cover.hand)
    double touch = 0.0;    // 1 on a touch surface, else 0
};

/** The surface of a window of window_x by window_y pixels; false for a window or frame without size. */
inline bool hud_place_surface(double window_x, double window_y, double frame_width, double frame_height, bool touch,
                              HudPlaceSurface& out) {
    if (!(window_x > 0.0) || !(window_y > 0.0) || !(frame_width > 0.0) || !(frame_height > 0.0)) {
        return false;
    }
    const double short_side = ase::math::min(window_x, window_y);
    out.width = frame_width * window_x / short_side;  // one unit is the short side / hud_frame_width
    out.height = frame_width * window_y / short_side;
    out.hand = out.height - frame_height;
    out.squeeze = ase::math::min(0.0, out.hand);
    out.touch = touch ? 1.0 : 0.0;
    return true;
}

/**
 * THE FRAME WIDTH OF THE DRAWN SURFACE (PLAN_ASE_VIVARIUM_LANDSCAPE decisions 7 and 8): the short side spans
 * hud_frame_width units, the frame width is the surface width / unit = s.width. place_hud_tokens writes it under this
 * token, the band row of the activity bars reads it (godot_hud_activity_bars_bind.cpp); hud_frame_width itself stays
 * the 360 units of the short side.
 */
inline constexpr const char* GODOT_HUD_SURFACE_WIDTH = "hud_surface_width";

/** The place q of a token of value p and row c on the surface s. */
inline double hud_place_value(double p, const double (&c)[GODOT_HUD_PLACE_TERMS], const HudPlaceSurface& s,
                              double frame_width, double frame_height) {
    return p + c[0] + c[1] * (s.width - frame_width) + c[2] * (s.height - frame_height) + c[3] * s.hand +
           c[4] * s.squeeze + c[5] * s.touch + c[6] * s.squeeze * s.touch;
}

/**
 * THE BAND ROW (PLAN_ASE_VIVARIUM_LANDSCAPE E29, operator 2026-12-09 14:15 and 14:25-14:27): bars of width w stand
 * from x to surface_w - x, the first at the left edge x. gap_ceiling is the ceiling of the gap: the row takes the
 * fewest places whose gap stays at most that ceiling, count = ceil((surface_w - 2 x + gap_ceiling) / (w + gap_ceiling)),
 * and the gap closes to the one that fills the row exactly, gap = (surface_w - 2 x - count w) / (count - 1). false
 * where no bar fits.
 */
inline bool activity_bars_row(double surface_w, double x, double w, double gap_ceiling, uint32_t& count, double& gap) {
    const double pitch = w + gap_ceiling;
    const double span = surface_w - 2.0 * x;
    if (!(pitch > 0.0) || span < w) {
        return false;
    }
    count = static_cast<uint32_t>(ase::math::ceil(static_cast<float>((span + gap_ceiling) / pitch)));
    gap = count > 1u ? (span - static_cast<double>(count) * w) / static_cast<double>(count - 1u) : gap_ceiling;
    return true;
}

}  // namespace ase::adp::godot
