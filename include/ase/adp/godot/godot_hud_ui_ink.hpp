#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI INK
 *
 * @file        godot_hud_ui_ink.hpp
 * @brief       hud_text_ink - the rectangle the glyphs of one line of text cover, never the face's line box
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0, test case T02, register D2725: the debug view's mode all
 *              judges whether a drawn element cuts another by the marks the pen gathers. The mark of a text was the
 *              face's line box (ascent above the baseline, descent below, the advance across), which stands about
 *              a third of the size above and below the ink; two lines of the plant card with free sky between
 *              their ink read as crossing. The ink is the union of the glyphs' bitmaps the text server shapes, each
 *              glyph's offset and size at the raster size. Its own header of one purpose: the pen's line and the
 *              icon read it, and no other unit sees it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    D2725
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>

namespace ase::adp::godot {

/**
 * The ink of `text` laid from `start` on its baseline at `font_size`, in the units `font_size` is given in: the union
 * of every glyph's bitmap (the text server's glyph offset and size at that size, at the glyph's shaped position).
 * `advance` takes the shaped line's advance, so an aligned caller can move the ink inside its box. False when no glyph
 * draws ink (an empty line, a line of spaces): such a line lays no mark.
 */
bool hud_text_ink(const ::godot::Ref<::godot::Font>& font, const ::godot::String& text, int32_t font_size,
                  const ::godot::Vector2& start, ::godot::Rect2& ink, float& advance);

}  // namespace ase::adp::godot
