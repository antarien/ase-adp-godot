#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI FACES
 *
 * @file        godot_hud_ui_faces.hpp
 * @brief       UiFaces: the weights of one variable font, each made once
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.B. Fira Code reaches the client from SHA as one file
 *              that holds every weight; a badge takes its bold, a version line its medium weight of it. A weight and
 *              a letter spacing name one face, made at its first use and held, so a screen drawn every frame makes
 *              none.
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

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/font_file.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/ref.hpp>

#include <cstdint>
#include <map>
#include <utility>

namespace ase::adp::godot {

/** The faces of one variable font. */
class UiFaces {
public:
    /** Makes `font` the one the faces are weights of; a null reference leaves no face. */
    void bind(const ::godot::Ref<::godot::FontFile>& font);

    /** The face of `weight` with `spacing` free pixels between two letters; null without a font. */
    [[nodiscard]] ::godot::Ref<::godot::Font> face(uint32_t weight, int32_t spacing = 0);

private:
    ::godot::Ref<::godot::FontFile> font_;
    std::map<std::pair<uint32_t, int32_t>, ::godot::Ref<::godot::FontVariation>> made_;  // by weight and spacing
};

}  // namespace ase::adp::godot
