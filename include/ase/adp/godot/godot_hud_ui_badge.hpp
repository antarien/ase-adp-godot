#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI BADGE
 *
 * @file        godot_hud_ui_badge.hpp
 * @brief       UiBadge: a word in capitals on a dark ground of its own colour, framed in that colour
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.A and line 13.2. The one drawing of a badge: the
 *              maturity on a unit tile, on a version line and wherever else a state is named. Its measures come
 *              from the caller (UiBadgeLook, a layout file of SHA) and its colour too (a token of
 *              colors.json); this block knows neither the words nor the colours. The ground is computed from the
 *              colour: every channel a quarter of it, rounded down.
 *
 *              The header carries no Godot type that needs its definition: the places, the ground and the word are
 *              judged without a window (AC-AVT-ADP-GODOT-0031).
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

#include <cstdint>
#include <string>

namespace godot {
class Font;
template <typename T>
class Ref;
}  // namespace godot

namespace ase::adp::godot {

class UiPen;

constexpr uint32_t GODOT_UI_BADGE_DIVISOR = 4u;  // the ground of a badge is its colour divided by this, per channel

/** The measures of a badge, in pixels of the surface it stands on. */
struct UiBadgeLook {
    uint32_t weight = 0u;   // weight of the face
    float    size = 0.0f;   // size of the word
    float    height = 0.0f;  // height of the badge, its frame included
    float    pad = 0.0f;    // free pixels left and right of the word, the frame included
    float    radius = 0.0f;  // radius of the corners
    float    edge = 0.0f;   // width of the frame
};

/** `look` at `scale` times its size. */
[[nodiscard]] inline UiBadgeLook ui_badge_scaled(const UiBadgeLook& look, float scale) {
    UiBadgeLook out = look;
    out.size *= scale;
    out.height *= scale;
    out.pad *= scale;
    out.radius *= scale;
    out.edge *= scale;
    return out;
}

/** The ground of a badge of `colour`, both 0xRRGGBBAA: every colour channel divided, the alpha as it is. */
[[nodiscard]] inline uint32_t ui_badge_ground(uint32_t colour) {
    const uint32_t red = ((colour >> 24u) & 0xFFu) / GODOT_UI_BADGE_DIVISOR;
    const uint32_t green = ((colour >> 16u) & 0xFFu) / GODOT_UI_BADGE_DIVISOR;
    const uint32_t blue = ((colour >> 8u) & 0xFFu) / GODOT_UI_BADGE_DIVISOR;
    return (red << 24u) | (green << 16u) | (blue << 8u) | (colour & 0xFFu);
}

/** The word of a badge: `word` in capitals. */
[[nodiscard]] inline std::string ui_badge_word(const std::string& word) {
    std::string out = word;
    for (char& letter : out) {
        letter = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
    }
    return out;
}

/** The badge whose word is `word_width` wide, its right edge at `right` and its middle at `middle`. */
[[nodiscard]] inline UiBox ui_badge_place(const UiBadgeLook& look, float word_width, float right, float middle) {
    UiBox box;
    box.width = word_width + 2.0f * look.pad;
    box.height = look.height;
    box.left = right - box.width;
    box.top = middle - look.height * 0.5f;
    return box;
}

/** A badge: one word in one colour. */
class UiBadge {
public:
    /** Makes this the badge of `word` in `colour`, 0xRRGGBBAA, with the measures `look`. */
    void set(const std::string& word, uint32_t colour, const UiBadgeLook& look);

    /** How wide the badge stands in `face`; 0 without a word or a colour. */
    [[nodiscard]] float width(const ::godot::Ref<::godot::Font>& face) const;

    /**
     * Draws the badge in `face` with its right edge at `right` and its middle at `middle`, in the units of the
     * transform the pen stands on; the width it took, 0 without a word or a colour.
     */
    float draw(UiPen& pen, const ::godot::Ref<::godot::Font>& face, float right, float middle) const;

private:
    std::string word_;          // in capitals
    uint32_t    colour_ = 0u;   // of the word and the frame, 0xRRGGBBAA
    UiBadgeLook look_;
};

}  // namespace ase::adp::godot
