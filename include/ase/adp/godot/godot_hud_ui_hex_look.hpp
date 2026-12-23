#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI HEX LOOK
 *
 * @file        godot_hud_ui_hex_look.hpp
 * @brief       UiHexPlace, UiHexTones, UiHexLook: where a hexagonal button stands, its colours and its measures
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, line 13.4. What UiHexButton (godot_hud_ui_hex_button.hpp) draws
 *              a button by, as plain numbers without a Godot type, so a layout is read and judged without a window.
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

namespace ase::adp::godot {

/** Where a button stands. */
struct UiHexPlace {
    UiPoint centre;
    float   radius = 0.0f;  // from the centre to a corner
};

/** The colours of a button in its state, 0xRRGGBBAA. */
struct UiHexTones {
    uint32_t face = 0u;   // the hexagon
    uint32_t edge = 0u;   // its frame, the hexagon inside it and the halo
    uint32_t glyph = 0u;
    uint32_t label = 0u;
    bool     halo = false;  // a glow around the frame
};

/** The measures of a button; a share is one of its radius. */
struct UiHexLook {
    float    edge = 0.0f;         // width of the frame, in pixels
    float    inner = 0.0f;        // radius of the hexagon inside, a share
    float    inner_edge = 0.0f;   // width of its line, in pixels
    uint32_t inner_alpha = 0u;    // its alpha, 0 to 255
    uint32_t weight = 0u;         // weight of the face of the word
    float    label_share = 0.0f;  // size of the word, a share
    float    label_drop = 0.0f;   // from the centre down to the middle of the word, a share
    float    glyph_share = 0.0f;  // size of the glyph, a share
    float    glyph_lift = 0.0f;   // from the centre up to the middle of the glyph, a share
    uint32_t halo_steps = 0u;     // rings of the halo
    float    halo_step = 0.0f;    // from one ring to the next, in pixels
    uint32_t halo_alpha = 0u;     // alpha of a ring, 0 to 255
};

/** A colour 0xRRGGBBAA with the alpha `alpha`, 0 to 255. */
[[nodiscard]] inline uint32_t ui_alpha(uint32_t colour, uint32_t alpha) {
    return ((colour >> 8u) << 8u) | (alpha & 0xFFu);
}

}  // namespace ase::adp::godot
