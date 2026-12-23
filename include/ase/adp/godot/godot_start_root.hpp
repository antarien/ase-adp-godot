#pragma once

/**
 * ASE GODOT ADAPTER - THE START CONFIGURATION AS ONE DOCUMENT
 *
 * @file        godot_start_root.hpp
 * @brief       read_start_root: res://config/vivarium_start.json parsed into its root dictionary
 * @description VivariumView::load_config reads every section of the start configuration from this root once at the
 *              start. The HUD reads it a second time when the window changes its aspect: every place of the HUD is a
 *              formula of the surface (PLAN_ASE_VIVARIUM_LANDSCAPE decision 8, step 4, godot_hud_place_table.hpp),
 *              so a window the operator drags to another aspect loads the HUD anew from the same root, placed on
 *              the new surface (VivariumView::draw). One reader serves both, so the file is parsed the same way.
 *
 *              WHY A HEADER OF ITS OWN: godot_vivarium_node.hpp is included by every unit of the view, so a line
 *              there compiles all of them again; this reader has two includers, the configuration and the draw.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/variant/dictionary.hpp>

namespace ase::adp::godot {

/** The start configuration GODOT_CONFIG_PATH as its root dictionary; false for a missing or unparsable file. */
bool read_start_root(::godot::Dictionary& root);

}  // namespace ase::adp::godot
