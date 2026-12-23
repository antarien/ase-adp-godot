#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI VERSION LINES
 *
 * @file        godot_hud_ui_version_lines.hpp
 * @brief       UiVersionLines: lines of "name version" at the lower right, a badge at the end of each
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.A and line 13.3. The one drawing of the version
 *              lines, whichever screen shows them. The text stands right aligned left of its badge, never in
 *              brackets; the maturity is the badge. The lines, their measures and their colours come from the
 *              caller. Without a Godot type that needs its definition: the places are judged without a window
 *              (AC-AVT-ADP-GODOT-0032).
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

#include <ase/adp/godot/godot_hud_ui_badge.hpp>
#include <ase/adp/godot/godot_hud_ui_box.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** One version line: its text in letters and its maturity as the word of a badge. */
struct UiVersionLine {
    std::string text;         // "<name> <version>", empty for a line that is not drawn
    std::string status;       // the word of the badge
    uint32_t    colour = 0u;  // the colour of the badge, 0xRRGGBBAA
};

/** The measures of the version lines, in pixels of the surface they stand on. */
struct UiVersionLook {
    uint32_t weight = 0u;   // weight of the face
    float    size = 0.0f;   // size of the letters
    float    gap = 0.0f;    // free pixels between the text and its badge
    float    line = 0.0f;   // from one line to the next
    float    right = 0.0f;  // free pixels right of the badges
    float    bottom = 0.0f;  // free pixels below the last line
};

/** The row of line `index` of `lines` on the surface `surface`: as wide as it, its right edge where the badges end. */
[[nodiscard]] inline UiBox ui_version_row(const UiVersionLook& look, const UiBox& surface, uint32_t lines,
                                          uint32_t index) {
    UiBox row;
    row.left = surface.left;
    row.width = surface.width - look.right;
    row.height = look.line;
    row.top = surface.top + surface.height - look.bottom - look.line * static_cast<float>(lines - index);
    return row;
}

/** Where the text of a row ends whose badge is `badge_width` wide: left of the badge by the gap. */
[[nodiscard]] inline float ui_version_text_right(const UiVersionLook& look, const UiBox& row, float badge_width) {
    return row.left + row.width - (badge_width > 0.0f ? badge_width + look.gap : 0.0f);
}

/** The version lines of a screen. */
class UiVersionLines {
public:
    /** The lines to draw, the first on top. */
    void set(const std::vector<UiVersionLine>& lines);

    /**
     * Draws them at the lower right of `surface`, the text in `text_face` and the colour `ink` (0xRRGGBBAA), every
     * badge in `badge_face`, in the units of the transform the pen stands on.
     */
    void draw(UiPen& pen, const UiBox& surface, const UiVersionLook& look, const UiBadgeLook& badge,
              const ::godot::Ref<::godot::Font>& text_face, const ::godot::Ref<::godot::Font>& badge_face,
              uint32_t ink) const;

private:
    std::vector<UiVersionLine> lines_;
};

}  // namespace ase::adp::godot
