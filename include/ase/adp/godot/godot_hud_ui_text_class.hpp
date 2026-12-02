#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI TEXT CLASS
 *
 * @file        godot_hud_ui_text_class.hpp
 * @brief       Collector of the HUD text line class's sub-headers: the line, its glyph records and its icons
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, primitive UiTextBlock. More than a hundred own units of
 *              avt-client-android include this header (header ratchet, WRFL_ASE_TIER_WIPE rule 1), so it holds no
 *              line of its own: each purpose stands in a sub-header of its own and a reader includes the one of its
 *              purpose. godot_hud_ui_text_line.hpp holds the line UiTextBlock, godot_hud_ui_text_glyph.hpp the
 *              records of its shaped glyphs and of its readying (UiTextGlyph, UiTextWarm, P0777),
 *              godot_hud_ui_text_icon.hpp the icons of its ICON_* runs (UiTextIcon).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-23
 * @modified    2026-12-01
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_text_glyph.hpp>
#include <ase/adp/godot/godot_hud_ui_text_icon.hpp>
#include <ase/adp/godot/godot_hud_ui_text_line.hpp>
