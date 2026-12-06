#pragma once

/**
 * ASE GODOT ADAPTER - HOST START CONFIGURATION
 *
 * @file        godot_host_start_config.hpp
 * @brief       Collector of the start configuration of the embedded host, one sub-header per purpose
 * @description Dissolved by the header ratchet (WRFL_ASE_TIER_WIPE): every purpose stands in a sub-header of its own,
 *              and every reader includes the sub-header of its purpose directly. godot_host_start_record.hpp holds
 *              VivariumStartConfig, godot_host_start_ops.hpp the submit operation names it points to,
 *              godot_host_start_stage_read.hpp the reader of the staged bundle, and one sub-header each the patch,
 *              the animal, the ground square, the brook, the stock piece and the camp part. This header holds
 *              nothing of its own and grows only by the include of a child collector.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-21
 * @modified    2026-12-05
 * @version     00.00.08.00038 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_start_animal.hpp>
#include <ase/adp/godot/godot_host_start_brook.hpp>
#include <ase/adp/godot/godot_host_start_camp_part.hpp>
#include <ase/adp/godot/godot_host_start_ground.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>
#include <ase/adp/godot/godot_host_start_patch.hpp>
#include <ase/adp/godot/godot_host_start_record.hpp>
#include <ase/adp/godot/godot_host_start_stage_read.hpp>
#include <ase/adp/godot/godot_host_start_stock.hpp>
