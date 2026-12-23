#pragma once

/**
 * ASE GODOT ADAPTER - BINDING THE COLOURS OF THE VIEW
 *
 * @file        godot_view_colours_bind.hpp
 * @brief       Fills the colours of the view from the palette of SHA the theme of the HUD holds
 * @description The theme reads colors.json once (UiTheme::load); bind_view_colours takes each colour of
 *              godot_view_colours.hpp from it by its token, and the badge colour of every status of a VERSION file.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_view_colours.hpp>

#include <cstdint>
#include <map>
#include <string>

namespace ase::adp::godot {

class UiTheme;

/**
 * Every colour of the view into `colours` and the badge colour of every status into `badges`; false, the missing token
 * named in `failed` and `colours` as they were, when colors.json lacks one.
 */
[[nodiscard]] bool bind_view_colours(const UiTheme& theme, VivariumColours& colours,
                                     std::map<std::string, uint32_t>& badges, std::string& failed);

}  // namespace ase::adp::godot
