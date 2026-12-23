#pragma once

/**
 * ASE GODOT ADAPTER - HOW FAR THE GROUND SKIN IS LAID
 *
 * @file        godot_grnd_rst_laid.hpp
 * @brief       ground_laid_share - the share of the ground around the figure whose tiles the window store holds
 * @description The start screen holds until the whole ground around the figure is laid, so its ground step asks for
 *              every chunk of every window of the store (GodotGrndRstResourceManager), never for the first tile. The
 *              unit carries no Godot type, so the tests hold it without an engine.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

namespace ase::adp::godot {

/**
 * The share of the ground laid around the centre of the windows, 0..1: the layers of every window whose tile the
 * store holds and draws, over all of them. 1 only once each chunk of each window carries its tile; 0 before the
 * first window and before a centre is set (GodotGrndRstResourceManager::set_centre).
 */
double ground_laid_share(const GodotGrndRstResourceManager& store);

}  // namespace ase::adp::godot
