#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI TEXT GLYPH
 *
 * @file        godot_hud_ui_text_glyph.hpp
 * @brief       The glyph records of one HUD text line: a shaped glyph, and a readying pass sliced over frames
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, primitive UiTextBlock, and register entry P0777. Cut from
 *              godot_hud_ui_text_class.hpp by purpose (header ratchet, WRFL_ASE_TIER_WIPE rule 1): only the line's
 *              class and its source read these records, as members of the line, so a change to how a line keeps
 *              its glyphs names this header and the line's own.
 *
 *              UiTextGlyph is one glyph the text server's shaper named for a run, with its origin on the baseline
 *              in raster pixels. UiTextWarm is one readying pass at one raster size: the characters it shapes a
 *              slice a frame and the glyphs it rasters for the fill and the outline a budget a frame, so no frame
 *              shapes a whole sample (VM100 2026-12-01: 37526 usec in one frame for the hand's sample shaped whole).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0777
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One shaped glyph of a line, in raster pixels from the line's start. */
struct UiTextGlyph {
    ::godot::RID font;      // the font the shaper took the glyph from
    int64_t index = 0;      // the glyph index in that font
    int64_t raster = 0;     // the raster size the glyph was shaped at
    ::godot::Vector2 pos;   // the glyph's origin on the baseline, in raster pixels
};

/**
 * One readying pass of a line at one raster size (UiTextBlock::warm, UiTextBlock::ready, P0777): the characters it
 * shapes a slice a frame, and the glyphs the shaper named for them, rastered for the fill and the outline a budget a
 * frame. Each character stands in `sample` once.
 */
struct UiTextWarm {
    int64_t raster = 0;               // the raster size the pass runs at; 0 = none begun
    int64_t stroke = 0;               // the outline radius at that raster (UiTextBlock::outline)
    int64_t done = 0;                 // the raster size the pass finished at; 0 = none
    ::godot::String sample;           // the characters to shape, each once
    int64_t shaped = 0;               // the characters of sample shaped so far
    size_t next = 0;                  // the first glyph of glyphs not yet rastered
    bool opened = false;              // the pass shaped a slice: the face stands open at its raster
    bool stroked = false;             // the pass rastered an outline: the face stands open at its outline
    std::vector<UiTextGlyph> glyphs;  // the glyphs the shaper named for the characters shaped so far
};

}  // namespace ase::adp::godot
