#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI BOX
 *
 * @file        godot_hud_ui_box.hpp
 * @brief       UiPoint, UiBox: a place and a rectangle as plain numbers, and the hexagon every button stands on
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.A. The building blocks of the interface lay their
 *              parts as plain numbers, without a Godot type, so the place of each is judged without a window.
 *              ui_hex_corner is the one rule of a hexagon: hud_hex_points and hud_hex_contains of
 *              godot_hud_ui_hex_chip.hpp draw and hit by it.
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

#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

constexpr uint32_t GODOT_UI_HEX_CORNERS = 6u;  // corners of a hexagon

/** A place on a surface. */
struct UiPoint {
    float x = 0.0f;
    float y = 0.0f;
};

/** A rectangle on a surface. */
struct UiBox {
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

/** The corner `corner` of the hexagon around `centre`: the first at 0 degrees, a sixth of a turn apart. */
[[nodiscard]] inline UiPoint ui_hex_corner(const UiPoint& centre, float radius, uint32_t corner) {
    const float angle = ase::math::TWO_PI * static_cast<float>(corner % GODOT_UI_HEX_CORNERS) /
                        static_cast<float>(GODOT_UI_HEX_CORNERS);
    return UiPoint{centre.x + ase::math::cos(angle) * radius, centre.y + ase::math::sin(angle) * radius};
}

/** True when `at` lies inside the hexagon around `centre`, its edges included. */
[[nodiscard]] inline bool ui_hex_holds(const UiPoint& centre, float radius, const UiPoint& at) {
    // the corners run clockwise on the surface: inside is the inner side of every edge
    for (uint32_t corner = 0u; corner < GODOT_UI_HEX_CORNERS; ++corner) {
        const UiPoint from = ui_hex_corner(centre, radius, corner);
        const UiPoint to = ui_hex_corner(centre, radius, corner + 1u);
        if ((to.x - from.x) * (at.y - from.y) - (to.y - from.y) * (at.x - from.x) < 0.0f) {
            return false;
        }
    }
    return true;
}

}  // namespace ase::adp::godot
