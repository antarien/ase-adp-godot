#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI TEXT ICON
 *
 * @file        godot_hud_ui_text_icon.hpp
 * @brief       One icon of a HUD text line, placed at the centre of its advance on the line's baseline
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, primitive UiTextBlock. Cut from
 *              godot_hud_ui_text_class.hpp by purpose (header ratchet, WRFL_ASE_TIER_WIPE rule 1): only the line's
 *              class and its source read it, as the icons of a line's ICON_* runs; the icon itself stands in
 *              godot_hud_ui_icon_class.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_icon_class.hpp>

namespace ase::adp::godot {

/** One icon of a line, in raster pixels from the line's start. */
struct UiTextIcon {
    UiIcon icon;      // the bound icon
    double x = 0.0;   // the centre of its advance, in raster pixels
};

}  // namespace ase::adp::godot
