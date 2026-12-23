#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI LINK
 *
 * @file        godot_hud_ui_link.hpp
 * @brief       UiLink: the line between two places, straight, bent or through any number of them
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.A and line 13.5. A bent line is a quadratic Bezier
 *              curve; its control place is the middle of both ends moved by the bend. A line through places is the
 *              polyline over them. ui_link_wave lays a sine arc by its figures. Colour, alpha and width come from
 *              the caller. Without a Godot type that needs its definition: the places are judged without a window
 *              (AC-AVT-ADP-GODOT-0034).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_box.hpp>
#include <ase/math/math.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

class UiPen;

/** The place at `along` (0 the start, 1 the end) of the line from `from` to `to`, bent by `bend` at its middle. */
[[nodiscard]] inline UiPoint ui_link_at(const UiPoint& from, const UiPoint& to, const UiPoint& bend, float along) {
    const UiPoint control{(from.x + to.x) * 0.5f + bend.x, (from.y + to.y) * 0.5f + bend.y};
    const float rest = 1.0f - along;
    return UiPoint{rest * rest * from.x + 2.0f * rest * along * control.x + along * along * to.x,
                   rest * rest * from.y + 2.0f * rest * along * control.y + along * along * to.y};
}

/** The line from `from` to `to`, bent by `bend`, in `pieces` pieces; a straight one is a single piece. */
[[nodiscard]] inline std::vector<UiPoint> ui_link_curve(const UiPoint& from, const UiPoint& to, const UiPoint& bend,
                                                        uint32_t pieces) {
    if (pieces == 0u || (bend.x == 0.0f && bend.y == 0.0f)) {
        return {from, to};
    }
    std::vector<UiPoint> points;
    points.reserve(pieces + 1u);
    for (uint32_t piece = 0u; piece <= pieces; ++piece) {
        points.push_back(ui_link_at(from, to, bend, static_cast<float>(piece) / static_cast<float>(pieces)));
    }
    return points;
}

/** The arc y = base - rise * sin(pi * (x - from) / span) over x = from to from + span, in `pieces` pieces. */
[[nodiscard]] inline std::vector<UiPoint> ui_link_wave(float from, float span, float base, float rise,
                                                       uint32_t pieces) {
    std::vector<UiPoint> points;
    points.reserve(pieces + 1u);
    for (uint32_t piece = 0u; piece <= pieces && pieces > 0u; ++piece) {
        const float along = static_cast<float>(piece) / static_cast<float>(pieces);
        points.push_back(UiPoint{from + span * along, base - rise * ase::math::sin(ase::math::PI * along)});
    }
    return points;
}

/** A line of the interface: its places, its colour and its width. */
class UiLink {
public:
    /** Makes this the line over `points` in `colour` (0xRRGGBBAA), `width` wide. */
    void set(const std::vector<UiPoint>& points, uint32_t colour, float width);

    /** Draws it, in the units of the transform the pen stands on. */
    void draw(UiPen& pen) const;

    /** Draws a band `height` high under the line in `colour` (0xRRGGBBAA), the line its upper edge. */
    void draw_band(UiPen& pen, float height, uint32_t colour) const;

private:
    std::vector<UiPoint> points_;
    uint32_t             colour_ = 0u;
    float                width_ = 0.0f;
};

}  // namespace ase::adp::godot
