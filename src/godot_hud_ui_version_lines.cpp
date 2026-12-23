/**
 * ASE GODOT ADAPTER - HUD UI VERSION LINES
 *
 * @file        godot_hud_ui_version_lines.cpp
 * @brief       Draws the version lines with their badges
 * @description Described in godot_hud_ui_version_lines.hpp.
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

#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

void UiVersionLines::set(const std::vector<UiVersionLine>& lines) {
    lines_ = lines;
}

void UiVersionLines::draw(UiPen& pen, const UiBox& surface, const UiVersionLook& look, const UiBadgeLook& badge,
                          const ::godot::Ref<::godot::Font>& text_face,
                          const ::godot::Ref<::godot::Font>& badge_face, uint32_t ink) const {
    if (text_face.is_null()) {
        return;
    }
    const auto size = static_cast<int32_t>(look.size);
    for (uint32_t i = 0u; i < lines_.size(); ++i) {
        if (lines_[i].text.empty()) {
            continue;  // a line with a missing word stands empty, the others keep their places
        }
        const UiBox row = ui_version_row(look, surface, static_cast<uint32_t>(lines_.size()), i);
        const float middle = row.top + row.height * 0.5f;
        UiBadge mark;
        mark.set(lines_[i].status, lines_[i].colour, badge);
        const float wide = mark.draw(pen, badge_face, row.left + row.width, middle);
        const float baseline = middle - text_face->get_height(size) * 0.5f + text_face->get_ascent(size);
        pen.draw_string(text_face, ::godot::Vector2(row.left, baseline),
                        ::godot::String::utf8(lines_[i].text.c_str()), ::godot::HORIZONTAL_ALIGNMENT_RIGHT,
                        ui_version_text_right(look, row, wide) - row.left, size, ::godot::Color::hex(ink));
    }
}

}  // namespace ase::adp::godot
